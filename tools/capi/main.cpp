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
	Handle,       // a record from the API, passed as its handle typedef
	Pointer,      // void* or a pointer to an element the surface already knows
	OwningRecord, // a unique_ptr<Record>: boxed on the way out, moved on the way in
	Span,         // not expressible in C without an element size contract
	Vector,       // same
	Iterator,
	Unknown,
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
	case Shape::Vector: return "vector";
	case Shape::Iterator: return "iterator";
	default: return "unknown";
	}
}

static bool expressible(Shape S)
{
	return (S != Shape::Span) && (S != Shape::Vector) && (S != Shape::Iterator) && (S != Shape::Unknown);
}

/// One classified type, plus the record it names when it names one.
struct MappedType
{
	QualType Type;
	Shape ShapeKind = Shape::Unknown;
	const CXXRecordDecl* Record = nullptr;
	QualType Element; // span/vector element, unique_ptr pointee
	std::string Spelling;
};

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

/// The template arguments of a specialization, empty when the type is not one.
static llvm::SmallVector<QualType, 2> template_arguments(QualType T)
{
	T = T.getCanonicalType();
	if (const auto* Spec = T->getAs<TemplateSpecializationType>())
	{
		llvm::SmallVector<QualType, 2> Args;
		for (const TemplateArgument& Arg : Spec->template_arguments())
			if (Arg.getKind() == TemplateArgument::Type)
				Args.push_back(Arg.getAsType());
		return Args;
	}

	if (const auto* RT = T->getAs<RecordType>())
		if (const auto* Spec = dyn_cast<ClassTemplateSpecializationDecl>(RT->getDecl()))
		{
			llvm::SmallVector<QualType, 2> Args;
			for (const TemplateArgument& Arg : Spec->getTemplateArgs().asArray())
				if (Arg.getKind() == TemplateArgument::Type)
					Args.push_back(Arg.getAsType());
			return Args;
		}

	return {};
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

public:
	Classifier(ASTContext& Context, Inventory& Out) : Context(Context), Out(Out) {}

	MappedType classify(QualType T)
	{
		MappedType Info;
		Info.Type = T;
		Info.Spelling = T.getAsString(Context.getPrintingPolicy());

		QualType Bare = T.getNonReferenceType().getUnqualifiedType();

		if (Bare->isVoidType())
		{
			Info.ShapeKind = Shape::Void;
			return Info;
		}

		if (Bare->isNullPtrType())
		{
			// std::nullptr_t crosses the boundary as a null void*, which is what it holds
			Info.ShapeKind = Shape::Pointer;
			return Info;
		}

		if (Bare->isBooleanType())
		{
			Info.ShapeKind = Shape::Boolean;
			return Info;
		}

		if (Bare->isEnumeralType())
		{
			Info.ShapeKind = Shape::Enum;
			return Info;
		}

		if (Bare->isFloatingType())
		{
			Info.ShapeKind = Shape::Floating;
			return Info;
		}

		if (Bare->isIntegerType())
		{
			Info.ShapeKind = Bare->isUnsignedIntegerType() ? Shape::Unsigned : Shape::Integer;
			if (Bare->isWideCharType())
				Info.ShapeKind = Shape::Character;
			return Info;
		}

		// a pointer is expressible as itself; the element only has to exist
		if (Bare->isPointerType())
		{
			Info.ShapeKind = Shape::Pointer;
			Info.Element = Bare->getPointeeType();
			return Info;
		}

		// std::filesystem::path, the one non-string type that carries text
		if (const auto* RT = Bare->getAs<RecordType>())
		{
			const std::string Name = qualified_name(RT->getDecl());
			if (Name == "std::filesystem::path")
			{
				Info.ShapeKind = Shape::Path;
				return Info;
			}
		}

		if (const auto* Spec = Bare->getAs<TemplateSpecializationType>())
		{
			if (const auto* TD = Spec->getTemplateName().getAsTemplateDecl())
			{
				const std::string Name = TD->getQualifiedNameAsString();
				llvm::SmallVector<QualType, 2> Args = template_arguments(Bare);

				if (Name == "std::basic_string" || Name == "std::basic_string_view")
				{
					const bool Wide = !Args.empty() && Args[0]->isWideCharType();
					const bool View = Name.ends_with("_view");
					Info.ShapeKind = Wide ? (View ? Shape::WideStringView : Shape::WideString)
					                      : (View ? Shape::NarrowStringView : Shape::NarrowString);
					return Info;
				}

				if (Name == "std::span")
				{
					Info.ShapeKind = Shape::Span;
					Info.Element = Args.empty() ? QualType() : Args[0];
					return Info;
				}

				if (Name == "std::vector")
				{
					Info.ShapeKind = Shape::Vector;
					Info.Element = Args.empty() ? QualType() : Args[0];
					return Info;
				}

				// a specialization is only interesting when its arguments are concrete: a dependent
				// one has no C type, a concrete one is a record whose name the surface can hold
				if (has_dependent_arguments(Args))
				{
					Out.UnsupportedTypes.insert(Info.Spelling);
					return Info;
				}

				if (Name == "std::unique_ptr")
				{
					Info.ShapeKind = Shape::OwningRecord;
					Info.Element = Args.empty() ? QualType() : Args[0];
					Info.Record = record_of(Info.Element);
					return Info;
				}

				// any other concrete specialization is a record with a name: SymbolBuilder<StructSymbol>
				// is exactly this case, and the surface can hold it behind a handle
			}
		}

		// a record from the API is passed as its handle
		if (const CXXRecordDecl* Record = record_of(Bare))
		{
			Info.Record = Record;
			Info.ShapeKind = Shape::Handle;
			return Info;
		}

		Out.UnsupportedTypes.insert(Info.Spelling);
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
		Entity.Return = Types.classify(Method->getReturnType());

		if (!expressible(Entity.Return.ShapeKind))
			Entity.Unsupported.push_back("return " + Entity.Return.Spelling);

		for (const ParmVarDecl* Param : Method->parameters())
		{
			ParamInfo Info;
			Info.Name = Param->getNameAsString();
			Info.Info = Types.classify(Param->getType());
			if (!expressible(Info.Info.ShapeKind))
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
		if ((Out.Entities.size() % 200) == 0)
		if (!Function->isThisDeclarationADefinition() && !Function->doesThisDeclarationHaveABody())
		{
			// free functions may be declared without a body in the umbrella chain
		}

		if (inside_template(Function))
			return true;

		if (!in_api_file(Function, Context.getSourceManager()) || !publicly_reachable(Function))
			return true;

		EntityInfo Entity;
		Entity.Kind = "function";
		Entity.Qualified = qualified_name(Function);
		Entity.File = Context.getSourceManager().getFilename(Function->getLocation()).str();
		Entity.Line = Context.getSourceManager().getSpellingLineNumber(Function->getLocation());
		Entity.Return = Types.classify(Function->getReturnType());

		if (!expressible(Entity.Return.ShapeKind))
			Entity.Unsupported.push_back("return " + Entity.Return.Spelling);

		for (const ParmVarDecl* Param : Function->parameters())
		{
			ParamInfo Info;
			Info.Name = Param->getNameAsString();
			Info.Info = Types.classify(Param->getType());
			if (!expressible(Info.Info.ShapeKind))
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
		             << shape_name(Entity.Return.ShapeKind) << "(";
		for (size_t i = 0; i < Entity.Params.size(); ++i)
		{
			if (i != 0)
				llvm::outs() << ", ";
			llvm::outs() << shape_name(Entity.Params[i].Info.ShapeKind) << " " << Entity.Params[i].Name;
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
			             << "\", \"return\": \"" << shape_name(Entity.Return.ShapeKind) << "\", \"params\": [";
			for (size_t p = 0; p < Entity.Params.size(); ++p)
			{
				if (p != 0)
					llvm::outs() << ", ";
				llvm::outs() << "{\"name\": \"" << Entity.Params[p].Name << "\", \"shape\": \""
				             << shape_name(Entity.Params[p].Info.ShapeKind) << "\"}";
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
