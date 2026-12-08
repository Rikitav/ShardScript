//===-- main.cpp ----------------------------------------------------------===//
//
// capigen - the C API generator for ShardScript, built on Clang libTooling.
//
// It replaces the Python/libclang pair (out/spec.py + out/gen_capi.py): the
// same AST walk decides what the flat surface should wrap, and a type it cannot
// express is a hard error instead of a silent `int`.
//
// Usage:
//   capigen <api-header> -- <compile flags>
//   capigen --emit=spec <api-header> -- <compile flags>
//
// Phases, in the order they are implemented:
//   1. scan      - walk the header, collect the public surface and classify
//                  every parameter and return by QualType (this file).
//   2. emit      - print the flat header and its implementation from the same
//                  model; a type that does not classify stops the run here.
//
//===----------------------------------------------------------------------===//

#include "clang/AST/ASTConsumer.h"
#include "clang/AST/ASTContext.h"
#include "clang/AST/DeclCXX.h"
#include "clang/AST/DeclTemplate.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/AST/Type.h"
#include "clang/Basic/Diagnostic.h"
#include "clang/Basic/SourceManager.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendAction.h"
#include "clang/Parse/ParseAST.h"
#include "clang/Tooling/CommonOptionsParser.h"
#include "clang/Tooling/Tooling.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/InitLLVM.h"
#include "llvm/Support/Signals.h"
#include "llvm/Support/raw_ostream.h"

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

using namespace clang;

// ---------------------------------------------------------------------------
// Options
// ---------------------------------------------------------------------------

static llvm::cl::OptionCategory ToolCategory("capigen options");

static llvm::cl::opt<std::string> EmitMode(
	"emit",
	llvm::cl::desc("What to print: inventory (default) or spec (JSON model)"),
	llvm::cl::init("inventory"),
	llvm::cl::cat(ToolCategory));

static llvm::cl::list<std::string> ApiHeaderPrefixes(
	"api-header-prefix",
	llvm::cl::desc("Header path prefix treated as target API, comma separated"),
	llvm::cl::CommaSeparated,
	llvm::cl::cat(ToolCategory));

// ---------------------------------------------------------------------------
// Type model
// ---------------------------------------------------------------------------

/// What the flat C surface can express. Anything else stops the run: the Python
/// pipeline silently typed unknown types `int`, which is how a stale mapping
/// turned into twenty compile errors and one permanently dead entry point.
enum class Shape
{
	Void,
	Boolean,
	Integer,
	Unsigned,
	Floating,
	Character,
	WideString,
	WideStringView,
	NarrowString,
	NarrowStringView,
	Path,
	Enum,
	Handle,          // a record from the API, passed as its handle typedef
	Pointer,         // void* or a pointer to an element the surface already knows
	OwningRecord,    // a unique_ptr<Record>: released on the way out, moved on the way in
	Span,            // std::span<T>: (ptr, count) in, buffer-fill or boxed span out
	InitializerList, // std::initializer_list<T>: (ptr, count) in
	Vector,          // std::vector / gmt::vector: (ptr, count) in, buffer-fill out
	FlatMap,         // gmt::FlatMap<K, V>: buffer-fill out
	Set,             // std::unordered_set / gmt::unordered_set: buffer-fill out
	Map,             // std::unordered_map / gmt::unordered_map: buffer-fill out
	Optional,        // std::optional<T>: boxed on the way out
	Function,        // std::function<...>: C callback typedef
	Iterator,
	Unknown,
};

/// How a classified parameter or return lowers across the C ABI boundary.
enum class Lowering
{
	Void,
	Direct,       // passed/returned directly as C value
	Pointer,      // void* or T* passed/returned as pointer
	Handle,       // opaque shard_T_t handle
	CString,      // const char* / const wchar_t* input string or path
	PointerCount, // (const Elem* ptr, size_t count) input array-like
	OpaqueHandle, // non-const lvalue ref to container/string passed as opaque pointer
	BufferFill,   // (Elem* buffer, size_t buffer_len, size_t* out_len) -> shard_status_t
	Callback,     // C function pointer typedef
	OwnedRelease, // unique_ptr<T> return: releases raw T* via out_handle
	OwnedTake,    // unique_ptr<T> param: takes ownership from caller
	OutBox,       // std::optional<T> or std::span<ValueRecord>: boxed void** out_value
	OutHandle,    // value-returned API record: allocated/boxed out_value + status
	Unsupported,
};

static llvm::StringRef shape_name(Shape S)
{
	switch (S)
	{
	case Shape::Void: return "void";
	case Shape::Boolean: return "bool";
	case Shape::Integer: return "int";
	case Shape::Unsigned: return "uint";
	case Shape::Floating: return "float";
	case Shape::Character: return "char";
	case Shape::WideString: return "wstring";
	case Shape::WideStringView: return "wstring_view";
	case Shape::NarrowString: return "string";
	case Shape::NarrowStringView: return "string_view";
	case Shape::Path: return "path";
	case Shape::Enum: return "enum";
	case Shape::Handle: return "handle";
	case Shape::Pointer: return "pointer";
	case Shape::OwningRecord: return "unique_ptr";
	case Shape::Span: return "span";
	case Shape::InitializerList: return "initializer_list";
	case Shape::Vector: return "vector";
	case Shape::FlatMap: return "flat_map";
	case Shape::Set: return "set";
	case Shape::Map: return "map";
	case Shape::Optional: return "optional";
	case Shape::Function: return "function";
	case Shape::Iterator: return "iterator";
	default: return "unknown";
	}
}

static llvm::StringRef lowering_name(Lowering L)
{
	switch (L)
	{
	case Lowering::Void: return "void";
	case Lowering::Direct: return "direct";
	case Lowering::Pointer: return "pointer";
	case Lowering::Handle: return "handle";
	case Lowering::CString: return "cstring";
	case Lowering::PointerCount: return "pointer_count";
	case Lowering::OpaqueHandle: return "opaque_handle";
	case Lowering::BufferFill: return "buffer_fill";
	case Lowering::Callback: return "callback";
	case Lowering::OwnedRelease: return "owned_release";
	case Lowering::OwnedTake: return "owned_take";
	case Lowering::OutBox: return "out_box";
	case Lowering::OutHandle: return "out_handle";
	default: return "unsupported";
	}
}

/// One classified type, plus the record it names and its ABI lowering.
struct MappedType
{
	QualType Type;
	Shape ShapeKind = Shape::Unknown;
	Lowering Abi = Lowering::Unsupported;
	const CXXRecordDecl* Record = nullptr;
	QualType Key;     // map key
	QualType Element; // span/vector/set/map/optional/function/unique_ptr pointee
	bool IndirectContainer = false;
	std::string Spelling;
};

static Lowering compute_lowering(const MappedType& M, bool IsReturn)
{
	const QualType T = M.Type;
	const bool IsNonConstLValRef = T->isLValueReferenceType() && !T->getPointeeType().isConstQualified();

	switch (M.ShapeKind)
	{
	case Shape::Void:
		return Lowering::Void;

	case Shape::Boolean:
	case Shape::Integer:
	case Shape::Unsigned:
	case Shape::Floating:
	case Shape::Character:
	case Shape::Enum:
		if (!IsReturn && IsNonConstLValRef)
			return Lowering::Pointer;
		return Lowering::Direct;

	case Shape::Pointer:
		return Lowering::Pointer;

	case Shape::WideString:
	case Shape::WideStringView:
	case Shape::NarrowString:
	case Shape::NarrowStringView:
	case Shape::Path:
		if (IsReturn)
			return Lowering::BufferFill;
		if (IsNonConstLValRef &&
			(M.ShapeKind == Shape::WideString || M.ShapeKind == Shape::NarrowString || M.ShapeKind == Shape::Path))
			return Lowering::OpaqueHandle;
		return Lowering::CString;

	case Shape::InitializerList:
		return IsReturn ? Lowering::Unsupported : Lowering::PointerCount;

	case Shape::Span:
		if (!IsReturn)
			return Lowering::PointerCount;
		// Spans of value records keep the box because a C caller cannot size or build elements;
		// spans of pointers/handles/scalars fill a caller buffer.
		if (!M.Element.isNull() && !M.Element->isPointerType() && !M.Element->isBuiltinType() && !M.Element->isEnumeralType())
			return Lowering::OutBox;
		return Lowering::BufferFill;

	case Shape::Vector:
	case Shape::FlatMap:
	case Shape::Set:
	case Shape::Map:
		if (IsReturn)
			return Lowering::BufferFill;
		if (IsNonConstLValRef)
			return Lowering::OpaqueHandle;
		return Lowering::PointerCount;

	case Shape::OwningRecord:
		return IsReturn ? Lowering::OwnedRelease : Lowering::OwnedTake;

	case Shape::Optional:
		return IsReturn ? Lowering::OutBox : Lowering::Unsupported;

	case Shape::Function:
		return Lowering::Callback;

	case Shape::Handle:
		if (IsReturn)
			return (T->isPointerType() || T->isReferenceType()) ? Lowering::Handle : Lowering::OutHandle;
		return Lowering::Handle;

	case Shape::Iterator:
	case Shape::Unknown:
	default:
		return Lowering::Unsupported;
	}
}

static bool expressible(const MappedType& M)
{
	return M.ShapeKind != Shape::Unknown && M.Abi != Lowering::Unsupported;
}

/// One parameter or return of a scanned declaration.
struct ParamInfo
{
	std::string Name;
	MappedType Info;
};

struct EntityInfo
{
	std::string Kind; // "class", "method", "ctor", "function", "enum"
	std::string Qualified;
	std::string Owner;
	std::string File;
	unsigned Line = 0;
	bool Static = false;
	bool Deleted = false;
	MappedType Return;
	std::vector<ParamInfo> Params;
	std::vector<std::string> Values;      // enum constants
	std::vector<std::string> Unsupported; // human readable reasons
};

struct Inventory
{
	std::vector<EntityInfo> Entities;
	std::set<std::string> UnsupportedTypes;
};

// ---------------------------------------------------------------------------
// Classification
// ---------------------------------------------------------------------------

static std::string qualified_name(const Decl* D)
{
	if (const auto* ND = dyn_cast<NamedDecl>(D))
		return ND->getQualifiedNameAsString();
	return "";
}

/// The record a type names directly, through a reference or through a pointer.
static const CXXRecordDecl* record_of(QualType T)
{
	if (T->isReferenceType())
		T = T->getPointeeType();
	if (T->isPointerType())
		T = T->getPointeeType();
	T = T.getCanonicalType();

	if (const auto* RT = T->getAs<RecordType>())
		return dyn_cast<CXXRecordDecl>(RT->getDecl());

	if (const auto* Spec = T->getAs<TemplateSpecializationType>())
	{
		TemplateName Name = Spec->getTemplateName();
		if (const auto* TD = Name.getAsTemplateDecl())
			if (const auto* AsRecord = dyn_cast<CXXRecordDecl>(TD->getTemplatedDecl()))
				return AsRecord;
	}

	if (const auto* IC = T->getAs<InjectedClassNameType>())
		return IC->getDecl();

	return nullptr;
}

/// Extracts the canonical template name and type arguments when T is a template
/// specialization (handling typedefs and alias templates like gmt::wstring and
/// gmt::vector by inspecting the canonical RecordType when concrete).
static bool decompose_template(QualType T, std::string& OutName, llvm::SmallVectorImpl<QualType>& OutArgs)
{
	OutArgs.clear();
	QualType Canon = T.getCanonicalType();

	if (const auto* RT = Canon->getAs<RecordType>())
	{
		if (const auto* Spec = dyn_cast<ClassTemplateSpecializationDecl>(RT->getDecl()))
		{
			if (const auto* TD = Spec->getSpecializedTemplate())
			{
				OutName = TD->getQualifiedNameAsString();
				for (const TemplateArgument& Arg : Spec->getTemplateArgs().asArray())
				{
					if (Arg.getKind() == TemplateArgument::Type)
						OutArgs.push_back(Arg.getAsType());
				}
				return true;
			}
		}
	}

	if (const auto* Spec = T->getAs<TemplateSpecializationType>())
	{
		if (const auto* TD = Spec->getTemplateName().getAsTemplateDecl())
		{
			OutName = TD->getQualifiedNameAsString();
			for (const TemplateArgument& Arg : Spec->template_arguments())
			{
				if (Arg.getKind() == TemplateArgument::Type)
					OutArgs.push_back(Arg.getAsType());
			}
			return true;
		}
	}

	return false;
}

static bool has_dependent_arguments(llvm::SmallVectorImpl<QualType>& Args)
{
	for (QualType Arg : Args)
	{
		if (Arg.isNull() || Arg->isDependentType() || Arg->isUndeducedType())
			return true;
	}

	return false;
}

class Classifier
{
	ASTContext& Context;
	Inventory& Out;

	bool classify_bare(QualType Bare, MappedType& Info)
	{
		if (Bare->isVoidType())
		{
			Info.ShapeKind = Shape::Void;
			return true;
		}

		if (Bare->isNullPtrType())
		{
			// std::nullptr_t crosses the boundary as a null void*, which is what it holds
			Info.ShapeKind = Shape::Pointer;
			return true;
		}

		if (Bare->isBooleanType())
		{
			Info.ShapeKind = Shape::Boolean;
			return true;
		}

		if (Bare->isEnumeralType())
		{
			Info.ShapeKind = Shape::Enum;
			return true;
		}

		if (Bare->isFloatingType())
		{
			Info.ShapeKind = Shape::Floating;
			return true;
		}

		if (Bare->isIntegerType())
		{
			Info.ShapeKind = Bare->isUnsignedIntegerType() ? Shape::Unsigned : Shape::Integer;
			if (Bare->isWideCharType())
				Info.ShapeKind = Shape::Character;
			return true;
		}

		// std::filesystem::path, the one non-string type that carries text
		if (const auto* RT = Bare.getCanonicalType()->getAs<RecordType>())
		{
			const std::string Name = qualified_name(RT->getDecl());
			if (Name == "std::filesystem::path" || Name == "std::filesystem::__cxx11::path")
			{
				Info.ShapeKind = Shape::Path;
				return true;
			}
		}

		std::string TplName;
		llvm::SmallVector<QualType, 4> Args;
		if (decompose_template(Bare, TplName, Args))
		{
			if (TplName == "std::basic_string" || TplName == "std::basic_string_view")
			{
				const bool Wide = !Args.empty() && Args[0]->isWideCharType();
				const bool View = TplName.ends_with("_view");
				Info.ShapeKind = Wide ? (View ? Shape::WideStringView : Shape::WideString)
				                      : (View ? Shape::NarrowStringView : Shape::NarrowString);
				return true;
			}

			if (TplName == "std::span")
			{
				Info.ShapeKind = Shape::Span;
				Info.Element = Args.empty() ? QualType() : Args[0];
				return true;
			}

			if (TplName == "std::initializer_list")
			{
				Info.ShapeKind = Shape::InitializerList;
				Info.Element = Args.empty() ? QualType() : Args[0];
				return true;
			}

			if (TplName == "std::vector")
			{
				Info.ShapeKind = Shape::Vector;
				Info.Element = Args.empty() ? QualType() : Args[0];
				return true;
			}

			if (TplName == "gmt::FlatMap")
			{
				Info.ShapeKind = Shape::FlatMap;
				Info.Key = Args.size() > 0 ? Args[0] : QualType();
				Info.Element = Args.size() > 1 ? Args[1] : QualType();
				return true;
			}

			if (TplName == "std::unordered_set" || TplName == "std::set")
			{
				Info.ShapeKind = Shape::Set;
				Info.Element = Args.empty() ? QualType() : Args[0];
				return true;
			}

			if (TplName == "std::unordered_map" || TplName == "std::map")
			{
				Info.ShapeKind = Shape::Map;
				Info.Key = Args.size() > 0 ? Args[0] : QualType();
				Info.Element = Args.size() > 1 ? Args[1] : QualType();
				return true;
			}

			if (TplName == "std::optional")
			{
				Info.ShapeKind = Shape::Optional;
				Info.Element = Args.empty() ? QualType() : Args[0];
				return true;
			}

			if (TplName == "std::function")
			{
				Info.ShapeKind = Shape::Function;
				Info.Element = Args.empty() ? QualType() : Args[0];
				return true;
			}

			if (has_dependent_arguments(Args))
			{
				return false;
			}

			if (TplName == "std::unique_ptr")
			{
				Info.ShapeKind = Shape::OwningRecord;
				Info.Element = Args.empty() ? QualType() : Args[0];
				Info.Record = record_of(Info.Element);
				return true;
			}
		}

		// A pointer to a known container (such as PragmaticModel::get_local_order returning
		// const gmt::vector<SyntaxSymbol*>*) keeps the container's shape so returns lower
		// to buffer-filling instead of leaking a raw container pointer.
		if (Bare->isPointerType())
		{
			QualType Pointee = Bare->getPointeeType().getUnqualifiedType();
			MappedType PointeeInfo;
			if (classify_bare(Pointee, PointeeInfo) &&
				(PointeeInfo.ShapeKind == Shape::Vector || PointeeInfo.ShapeKind == Shape::FlatMap ||
				 PointeeInfo.ShapeKind == Shape::Set || PointeeInfo.ShapeKind == Shape::Map))
			{
				Info.ShapeKind = PointeeInfo.ShapeKind;
				Info.Key = PointeeInfo.Key;
				Info.Element = PointeeInfo.Element;
				Info.IndirectContainer = true;
				return true;
			}

			Info.ShapeKind = Shape::Pointer;
			Info.Element = Bare->getPointeeType();
			return true;
		}

		// A record from the API is passed as its handle
		if (const CXXRecordDecl* Record = record_of(Bare))
		{
			Info.Record = Record;
			Info.ShapeKind = Shape::Handle;
			return true;
		}

		return false;
	}

public:
	Classifier(ASTContext& Context, Inventory& Out) : Context(Context), Out(Out) {}

	MappedType classify(QualType T, bool IsReturn)
	{
		MappedType Info;
		Info.Type = T;
		Info.Spelling = T.getAsString(Context.getPrintingPolicy());

		QualType Bare = T.getNonReferenceType().getUnqualifiedType();
		if (!classify_bare(Bare, Info))
		{
			Out.UnsupportedTypes.insert(Info.Spelling);
			return Info;
		}

		Info.Abi = compute_lowering(Info, IsReturn);
		return Info;
	}
};

// ---------------------------------------------------------------------------
// Scanning
// ---------------------------------------------------------------------------

/// True when the declaration lives inside a class template *definition*, which has no single C
/// type: gmt::allocator<T>::allocate is a function only once T is chosen.
static bool inside_template(const Decl* D)
{
	// Walk outward with the DeclContext API. Only a context that is a Decl can be cast to one,
	// and the translation unit ends the walk, so nothing here depends on null checks alone.
	for (const Decl* Current = D; Current != nullptr; )
	{
		if (const auto* Record = dyn_cast<CXXRecordDecl>(Current))
		{
			if (Record->getDescribedClassTemplate() != nullptr)
				return true;
		}

		if (const auto* Function = dyn_cast<FunctionDecl>(Current))
		{
			if (Function->getTemplatedKind() != FunctionDecl::TK_NonTemplate)
				return true;
		}

		const DeclContext* Context = Current->getDeclContext();
		if ((Context == nullptr) || Context->isTranslationUnit())
			return false;

		Current = Decl::castFromDeclContext(Context);
	}

	return false;
}

static bool in_api_file(const Decl* D, const SourceManager& SM)
{
	if (D->isImplicit())
		return false;

	SourceLocation Loc = D->getLocation();
	if (Loc.isInvalid())
		return false;

	const std::string Path = SM.getFilename(SM.getFileLoc(Loc)).str();
	if (Path.empty())
		return false;

	if (ApiHeaderPrefixes.empty())
		return true;

	for (const std::string& Prefix : ApiHeaderPrefixes)
	{
		std::string Normal = Path;
		std::string P = Prefix;
		for (char& C : Normal) if (C == '\\') C = '/';
		for (char& C : P) if (C == '\\') C = '/';
		if (Normal.rfind(P, 0) == 0)
			return true;
	}

	return false;
}

static bool publicly_reachable(const Decl* D)
{
	// A nested type's own getAccess() reports its default member access, so what encloses it
	// decides: walk the parent chain and take the last access specifier before each declaration.
	const Decl* Current = D;

	for (const DeclContext* Parent = D->getDeclContext(); (Parent != nullptr) && (Current != nullptr); Parent = Parent->getParent())
	{
		if (const auto* Record = dyn_cast<CXXRecordDecl>(Parent))
		{
			AccessSpecifier Access = Current->getAccess();

			if (isa<CXXRecordDecl>(Current) || isa<EnumDecl>(Current))
			{
				Access = AccessSpecifier::AS_none;
				for (const Decl* Sibling : Record->decls())
				{
					if (Sibling == Current)
						break;

					if (const auto* Spec = dyn_cast<AccessSpecDecl>(Sibling))
						Access = Spec->getAccess();
				}

				if (Access == AccessSpecifier::AS_none)
					Access = Record->isClass() ? AccessSpecifier::AS_private : AccessSpecifier::AS_public;
			}

			if (Access != AccessSpecifier::AS_public)
				return false;
		}

		Current = Decl::castFromDeclContext(Parent);
	}

	return true;
}

class ApiScanner : public RecursiveASTVisitor<ApiScanner>
{
	ASTContext& Context;
	Inventory& Out;
	Classifier Types;

	void scan_method(const CXXMethodDecl* Method, const CXXRecordDecl* Owner)
	{
		if (!in_api_file(Method, Context.getSourceManager()) || !publicly_reachable(Method))
			return;

		if (inside_template(Method))
			return;

		if (isa<CXXConstructorDecl>(Method))
		{
			const auto* Ctor = cast<CXXConstructorDecl>(Method);
			if (Ctor->isDeleted() || Ctor->isCopyOrMoveConstructor())
				return;
		}

		EntityInfo Entity;
		Entity.Kind = isa<CXXConstructorDecl>(Method) ? "ctor" : "method";
		Entity.Qualified = qualified_name(Method);
		Entity.Owner = qualified_name(Owner);
		Entity.File = Context.getSourceManager().getFilename(Method->getLocation()).str();
		Entity.Line = Context.getSourceManager().getSpellingLineNumber(Method->getLocation());
		Entity.Static = Method->isStatic();
		Entity.Deleted = Method->isDeleted();
		Entity.Return = Types.classify(Method->getReturnType(), /*IsReturn=*/true);

		if (!expressible(Entity.Return))
			Entity.Unsupported.push_back("return " + Entity.Return.Spelling);

		for (const ParmVarDecl* Param : Method->parameters())
		{
			ParamInfo Info;
			Info.Name = Param->getNameAsString();
			Info.Info = Types.classify(Param->getType(), /*IsReturn=*/false);
			if (!expressible(Info.Info))
				Entity.Unsupported.push_back("param " + Info.Info.Spelling);
			Entity.Params.push_back(Info);
		}

		Out.Entities.push_back(Entity);
	}

public:
	ApiScanner(ASTContext& Context, Inventory& Out) : Context(Context), Out(Out), Types(Context, Out) {}

	bool VisitCXXRecordDecl(CXXRecordDecl* Record)
	{
		if (!Record->isThisDeclarationADefinition())
			return true;

		if (isa<ClassTemplateSpecializationDecl>(Record))
			return true;

		if (Record->getDescribedClassTemplate() != nullptr)
			return true; // a template family has no single C type

		if (!in_api_file(Record, Context.getSourceManager()) || !publicly_reachable(Record))
			return true;

		EntityInfo Entity;
		Entity.Kind = "class";
		Entity.Qualified = qualified_name(Record);
		Entity.File = Context.getSourceManager().getFilename(Record->getLocation()).str();
		Entity.Line = Context.getSourceManager().getSpellingLineNumber(Record->getLocation());
		Out.Entities.push_back(Entity);

		for (const CXXMethodDecl* Method : Record->methods())
			scan_method(Method, Record);

		return true;
	}

	bool VisitEnumDecl(EnumDecl* Enum)
	{
		if (!in_api_file(Enum, Context.getSourceManager()) || !publicly_reachable(Enum))
			return true;

		EntityInfo Entity;
		Entity.Kind = "enum";
		Entity.Qualified = qualified_name(Enum);
		Entity.File = Context.getSourceManager().getFilename(Enum->getLocation()).str();
		Entity.Line = Context.getSourceManager().getSpellingLineNumber(Enum->getLocation());

		for (const EnumConstantDecl* Constant : Enum->enumerators())
			Entity.Values.push_back(Constant->getNameAsString());

		Out.Entities.push_back(Entity);
		return true;
	}

	bool VisitFunctionDecl(FunctionDecl* Function)
	{
		if (isa<CXXMethodDecl>(Function))
			return true; // methods are scanned under their owning class

		if (inside_template(Function))
			return true;

		if (!in_api_file(Function, Context.getSourceManager()) || !publicly_reachable(Function))
			return true;

		EntityInfo Entity;
		Entity.Kind = "function";
		Entity.Qualified = qualified_name(Function);
		Entity.File = Context.getSourceManager().getFilename(Function->getLocation()).str();
		Entity.Line = Context.getSourceManager().getSpellingLineNumber(Function->getLocation());
		Entity.Return = Types.classify(Function->getReturnType(), /*IsReturn=*/true);

		if (!expressible(Entity.Return))
			Entity.Unsupported.push_back("return " + Entity.Return.Spelling);

		for (const ParmVarDecl* Param : Function->parameters())
		{
			ParamInfo Info;
			Info.Name = Param->getNameAsString();
			Info.Info = Types.classify(Param->getType(), /*IsReturn=*/false);
			if (!expressible(Info.Info))
				Entity.Unsupported.push_back("param " + Info.Info.Spelling);
			Entity.Params.push_back(Info);
		}

		Out.Entities.push_back(Entity);
		return true;
	}
};

// ---------------------------------------------------------------------------
// Frontend boilerplate (Clang >= 22 has no ASTFrontendAction)
// ---------------------------------------------------------------------------

class GenConsumer : public ASTConsumer
{
	Inventory& Out;

public:
	explicit GenConsumer(Inventory& Out) : Out(Out) {}

	void HandleTranslationUnit(ASTContext& Context) override
	{
		ApiScanner Scanner(Context, Out);
		Scanner.TraverseDecl(Context.getTranslationUnitDecl());
	}
};

class GenAction : public FrontendAction
{
	Inventory& Out;

public:
	explicit GenAction(Inventory& Out) : Out(Out) {}

	std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance&, llvm::StringRef) override
	{
		return std::make_unique<GenConsumer>(Out);
	}

	bool usesPreprocessorOnly() const override { return false; }

	void ExecuteAction() override
	{
		CompilerInstance& CI = getCompilerInstance();
		CI.setASTConsumer(CreateASTConsumer(CI, getCurrentFile()));
		if (!CI.hasASTConsumer())
			return;

		CI.createASTContext();
		CI.createSema(TU_Complete, nullptr);
		ParseAST(CI.getSema());
	}
};

class GenActionFactory : public tooling::FrontendActionFactory
{
	Inventory& Out;

public:
	explicit GenActionFactory(Inventory& Out) : Out(Out) {}

	std::unique_ptr<FrontendAction> create() override { return std::make_unique<GenAction>(Out); }
};

// ---------------------------------------------------------------------------
// Reporting
// ---------------------------------------------------------------------------

static void print_inventory(Inventory& Data)
{
	std::map<std::string, unsigned> Counts;
	for (const EntityInfo& Entity : Data.Entities)
		++Counts[Entity.Kind];

	llvm::outs() << "== capigen: API inventory ==\n";
	for (const auto& [Kind, Count] : Counts)
		llvm::outs() << "  " << Kind << ": " << Count << "\n";

	llvm::outs() << "\n== entities and the C shape each parameter gets ==\n";
	for (const EntityInfo& Entity : Data.Entities)
	{
		if (Entity.Kind == "class")
		{
			llvm::outs() << "\n  class " << Entity.Qualified << "\n";
			continue;
		}

		llvm::outs() << "    " << Entity.Kind << " " << Entity.Qualified << " -> "
		             << shape_name(Entity.Return.ShapeKind) << "[" << lowering_name(Entity.Return.Abi) << "](";
		for (size_t i = 0; i < Entity.Params.size(); ++i)
		{
			if (i != 0)
				llvm::outs() << ", ";
			llvm::outs() << shape_name(Entity.Params[i].Info.ShapeKind)
			             << "[" << lowering_name(Entity.Params[i].Info.Abi) << "] "
			             << Entity.Params[i].Name;
		}
		llvm::outs() << ")\n";
	}

	if (Data.UnsupportedTypes.empty())
	{
		llvm::outs() << "\nEvery scanned type classifies.\n";
		return;
	}

	llvm::outs() << "\n== types the flat surface cannot express ==\n";
	for (const std::string& Spelling : Data.UnsupportedTypes)
		llvm::outs() << "  " << Spelling << "\n";
}

int main(int argc, const char** argv)
{
	// installs the fatal-error and signal handlers, so a fault prints a stack trace
	llvm::InitLLVM Init(argc, argv);

	auto Parser = tooling::CommonOptionsParser::create(argc, argv, ToolCategory);
	if (!Parser)
	{
		llvm::errs() << Parser.takeError();
		return 1;
	}

	Inventory Data;
	tooling::ClangTool Tool(Parser->getCompilations(), Parser->getSourcePathList());
	GenActionFactory Factory(Data);

	const int RunResult = Tool.run(&Factory);
	if (RunResult != 0)
		return RunResult;

	if (EmitMode == "spec")
	{
		llvm::outs() << "{\n  \"entities\": [\n";
		for (size_t i = 0; i < Data.Entities.size(); ++i)
		{
			const EntityInfo& Entity = Data.Entities[i];
			llvm::outs() << "    {\"kind\": \"" << Entity.Kind << "\", \"qualified\": \"" << Entity.Qualified
			             << "\", \"return\": {\"shape\": \"" << shape_name(Entity.Return.ShapeKind)
			             << "\", \"lowering\": \"" << lowering_name(Entity.Return.Abi) << "\"}, \"params\": [";
			for (size_t p = 0; p < Entity.Params.size(); ++p)
			{
				if (p != 0)
					llvm::outs() << ", ";
				llvm::outs() << "{\"name\": \"" << Entity.Params[p].Name << "\", \"shape\": \""
				             << shape_name(Entity.Params[p].Info.ShapeKind) << "\", \"lowering\": \""
				             << lowering_name(Entity.Params[p].Info.Abi) << "\"}";
			}
			llvm::outs() << "]}";
			llvm::outs() << (i + 1 == Data.Entities.size() ? "\n" : ",\n");
		}
		llvm::outs() << "  ]\n}\n";
	}
	else
	{
		print_inventory(Data);
	}

	// the whole point of replacing the Python pipeline: a type the surface cannot express stops
	// the run instead of silently becoming an int
	if (!Data.UnsupportedTypes.empty())
	{
		llvm::errs() << "capigen: " << Data.UnsupportedTypes.size()
		             << " type(s) cannot be expressed in C; the mapping table needs them\n";
		return 2;
	}

	return 0;
}
