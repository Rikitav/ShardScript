#include "AstScanner.hpp"

#include "clang/AST/Attr.h"
#include "clang/AST/DeclTemplate.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Basic/SourceManager.h"
#include "clang/Lex/Lexer.h"

#include <sstream>
#include <utility>

namespace symscan
{
	namespace
	{
		void append_utf8_codepoint(std::string& out, std::uint32_t cp)
		{
			if (cp <= 0x7F)
			{
				out.push_back(static_cast<char>(cp));
			}
			else if (cp <= 0x7FF)
			{
				out.push_back(static_cast<char>(0xC0 | ((cp >> 6) & 0x1F)));
				out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
			}
			else if (cp <= 0xFFFF)
			{
				out.push_back(static_cast<char>(0xE0 | ((cp >> 12) & 0x0F)));
				out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
				out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
			}
			else
			{
				out.push_back(static_cast<char>(0xF0 | ((cp >> 18) & 0x07)));
				out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
				out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
				out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
			}
		}

		std::string decode_clang_string_literal(const clang::StringLiteral* sl)
		{
			if (!sl)
				return {};
			const unsigned width = sl->getCharByteWidth();
			const unsigned len = sl->getLength();
			std::string out;
			out.reserve(len);

			if (width == 1)
			{
				return sl->getBytes().str();
			}
			if (width == 2)
			{
				for (unsigned i = 0; i < len; ++i)
				{
					std::uint32_t cu = sl->getCodeUnit(i);
					if (cu >= 0xD800 && cu <= 0xDBFF && i + 1 < len)
					{
						std::uint32_t lo = sl->getCodeUnit(i + 1);
						if (lo >= 0xDC00 && lo <= 0xDFFF)
						{
							cu = 0x10000 + (((cu - 0xD800) << 10) | (lo - 0xDC00));
							++i;
						}
					}
					append_utf8_codepoint(out, cu);
				}
				return out;
			}
			if (width == 4)
			{
				for (unsigned i = 0; i < len; ++i)
					append_utf8_codepoint(out, sl->getCodeUnit(i));
				return out;
			}
			return sl->getBytes().str();
		}

		std::string normalize_path(std::string p)
		{
			for (char& c : p)
			{
				if (c == '\\')
					c = '/';
			}
			return p;
		}

		std::string ascii_lower(std::string s)
		{
			for (char& c : s)
			{
				if (c >= 'A' && c <= 'Z')
					c = static_cast<char>(c - 'A' + 'a');
			}
			return s;
		}

		std::optional<SymbolKind> symbol_kind_from_cxx_name(llvm::StringRef name)
		{
			if (name == "NamespaceSymbol") return SymbolKind::Namespace;
			if (name == "StructSymbol") return SymbolKind::Struct;
			if (name == "InterfaceSymbol") return SymbolKind::Interface;
			if (name == "DelegateTypeSymbol") return SymbolKind::Delegate;
			if (name == "EnumSymbol") return SymbolKind::Enum;
			if (name == "FieldSymbol") return SymbolKind::Field;
			if (name == "MethodSymbol") return SymbolKind::Method;
			if (name == "ConstructorSymbol") return SymbolKind::Constructor;
			if (name == "OperatorSymbol") return SymbolKind::Operator;
			if (name == "PropertySymbol") return SymbolKind::Property;
			if (name == "IndexatorSymbol") return SymbolKind::Indexator;
			if (name == "AccessorSymbol") return SymbolKind::Accessor;
			if (name == "TypeParameterSymbol") return SymbolKind::TypeParameter;
			return std::nullopt;
		}

		bool is_shard_symbol_class_name(llvm::StringRef name)
		{
			return name == "SyntaxSymbol"
				|| name == "ArrayTypeSymbol"
				|| name == "GenericTypeSymbol"
				|| name == "NullableTypeSymbol"
				|| name == "GenericMethodSymbol"
				|| symbol_kind_from_cxx_name(name).has_value();
		}

		std::string operator_method_name_from_token(const std::string& tokenName)
		{
			if (tokenName == "Delimeter")
				return "op_DotOperator";
			if (tokenName.empty())
				return "op_Unknown";
			return "op_" + tokenName;
		}

		std::optional<std::string> primitive_name_from_getter(llvm::StringRef methodName)
		{
			if (methodName == "get_void_primitive") return "void";
			if (methodName == "get_boolean_primitive") return "bool";
			if (methodName == "get_integer_primitive") return "int";
			if (methodName == "get_float_primitive") return "float";
			if (methodName == "get_char_primitive") return "char";
			if (methodName == "get_string_primitive") return "string";
			if (methodName == "get_array_primitive") return "Array";
			if (methodName == "get_nint_primitive") return "nint";
			if (methodName == "get_byte_primitive") return "byte";
			if (methodName == "get_null_primitive") return "null";
			return std::nullopt;
		}
	}

	TuScanner::TuScanner(
		clang::ASTContext& ctx,
		SymbolDatabase& db,
		std::set<std::string>& visitedNonHelperFuncs,
		const std::vector<std::string>& sourcePrefixes)
		: m_ctx(ctx)
		, m_sm(ctx.getSourceManager())
		, m_db(db)
		, m_visitedNonHelperFuncs(visitedNonHelperFuncs)
		, m_sourcePrefixes(sourcePrefixes)
	{
	}

	bool TuScanner::is_in_system_header(clang::SourceLocation loc) const
	{
		if (loc.isInvalid())
			return true;
		clang::SourceLocation expLoc = m_sm.getExpansionLoc(loc);
		if (expLoc.isInvalid())
			return true;
		return m_sm.isInSystemHeader(expLoc) || m_sm.isInSystemMacro(loc);
	}

	bool TuScanner::matches_source_prefix(const std::string& path) const
	{
		if (m_sourcePrefixes.empty())
			return true;
		std::string normPath = ascii_lower(normalize_path(path));
		for (const auto& pref : m_sourcePrefixes)
		{
			std::string normPref = ascii_lower(normalize_path(pref));
			if (normPath.rfind(normPref, 0) == 0)
				return true;
		}
		return false;
	}

	SourceLocInfo TuScanner::make_loc(clang::SourceLocation loc) const
	{
		SourceLocInfo info;
		if (loc.isInvalid())
			return info;
		clang::SourceLocation expLoc = m_sm.getExpansionLoc(loc);
		if (expLoc.isInvalid())
			return info;
		clang::PresumedLoc pl = m_sm.getPresumedLoc(expLoc);
		if (pl.isInvalid())
			return info;
		info.file = normalize_path(pl.getFilename());
		info.line = pl.getLine();
		info.column = pl.getColumn();
		return info;
	}

	std::string TuScanner::get_source_text(const clang::Stmt* stmt) const
	{
		if (!stmt)
			return {};
		clang::CharSourceRange range = clang::CharSourceRange::getTokenRange(stmt->getSourceRange());
		bool invalid = false;
		llvm::StringRef text = clang::Lexer::getSourceText(range, m_sm, m_ctx.getLangOpts(), &invalid);
		if (invalid)
			return {};
		return text.str();
	}

	std::string TuScanner::get_canonical_decl_key(const clang::NamedDecl* decl) const
	{
		if (!decl)
			return {};
		if (const auto* canon = llvm::dyn_cast<clang::NamedDecl>(decl->getCanonicalDecl()))
			decl = canon;
		return decl->getQualifiedNameAsString();
	}

	std::string TuScanner::get_helper_key(const clang::FunctionDecl* fn) const
	{
		if (!fn)
			return {};
		const auto* canon = fn->getCanonicalDecl();
		std::string key = canon->getQualifiedNameAsString();
		key += "(";
		clang::PrintingPolicy policy(m_ctx.getLangOpts());
		for (unsigned i = 0; i < canon->getNumParams(); ++i)
		{
			if (i != 0)
				key += ", ";
			key += canon->getParamDecl(i)->getType().getCanonicalType().getAsString(policy);
		}
		key += ")";
		return key;
	}

	std::optional<SymbolKind> TuScanner::get_symbol_builder_kind(clang::QualType qt) const
	{
		if (qt.isNull())
			return std::nullopt;
		qt = qt.getNonReferenceType();
		if (qt->isPointerType())
			qt = qt->getPointeeType();
		const clang::CXXRecordDecl* rec = qt->getAsCXXRecordDecl();
		if (!rec)
			return std::nullopt;

		const auto* spec = llvm::dyn_cast<clang::ClassTemplateSpecializationDecl>(rec);
		if (!spec)
			return std::nullopt;
		if (spec->getQualifiedNameAsString() != "shard::SymbolBuilder")
			return std::nullopt;
		const clang::TemplateArgumentList& args = spec->getTemplateArgs();
		if (args.size() < 1 || args[0].getKind() != clang::TemplateArgument::Type)
			return std::nullopt;
		const clang::CXXRecordDecl* innerRec = args[0].getAsType()->getAsCXXRecordDecl();
		if (!innerRec)
			return std::nullopt;
		return symbol_kind_from_cxx_name(innerRec->getName());
	}

	bool TuScanner::is_syntax_symbol_ptr(clang::QualType qt) const
	{
		if (qt.isNull())
			return false;
		qt = qt.getNonReferenceType();
		if (!qt->isPointerType())
			return false;
		const clang::CXXRecordDecl* rec = qt->getPointeeType()->getAsCXXRecordDecl();
		if (!rec)
			return false;
		if (!is_shard_symbol_class_name(rec->getName()))
			return false;
		std::string qname = rec->getQualifiedNameAsString();
		return qname.rfind("shard::", 0) == 0;
	}

	bool TuScanner::is_type_symbol_param_type(clang::QualType qt) const
	{
		return get_symbol_builder_kind(qt).has_value() || is_syntax_symbol_ptr(qt);
	}

	bool TuScanner::is_helper_candidate(const clang::FunctionDecl* fn) const
	{
		if (!fn)
			return false;
		// Check if any parameter is a SymbolBuilder<...> or a SyntaxSymbol-derived pointer.
		for (const clang::ParmVarDecl* param : fn->parameters())
		{
			if (is_type_symbol_param_type(param->getType()))
				return true;
		}
		return false;
	}

	void TuScanner::scan_translation_unit()
	{
		const clang::FileID mainFid = m_sm.getMainFileID();
		if (const auto fe = m_sm.getFileEntryRefForID(mainFid))
			m_db.record_scanned_file(normalize_path(fe->getName().str()));

		visit_decl(m_ctx.getTranslationUnitDecl());
	}

	void TuScanner::visit_decl(const clang::Decl* d)
	{
		if (!d)
			return;

		if (const auto* fn = llvm::dyn_cast<clang::FunctionDecl>(d))
		{
			scan_function_decl(fn);
			return;
		}

		if (const auto* rec = llvm::dyn_cast<clang::CXXRecordDecl>(d))
		{
			if (rec->isDependentContext() || rec->isLambda())
				return;
		}

		if (const auto* dc = llvm::dyn_cast<clang::DeclContext>(d))
		{
			for (const clang::Decl* child : dc->decls())
				visit_decl(child);
		}
	}

	void TuScanner::detect_trivial_accessor(const clang::FunctionDecl* fn)
	{
		if (!fn || !fn->doesThisDeclarationHaveABody())
			return;
		const auto* body = llvm::dyn_cast_or_null<clang::CompoundStmt>(fn->getBody());
		if (!body || body->size() != 1)
			return;

		const clang::Stmt* onlyStmt = *body->body_begin();

		// Trivial getter: return m_field;
		if (const auto* ret = llvm::dyn_cast<clang::ReturnStmt>(onlyStmt))
		{
			const clang::Expr* val = unwrap_expr(ret->getRetValue());
			if (const auto* me = llvm::dyn_cast_or_null<clang::MemberExpr>(val))
			{
				if (const auto* fd = llvm::dyn_cast<clang::FieldDecl>(me->getMemberDecl()))
				{
					if (is_syntax_symbol_ptr(fd->getType()) || is_syntax_symbol_ptr(fn->getReturnType()))
						m_db.record_getter_alias(get_helper_key(fn), get_canonical_decl_key(fd));
				}
			}
			else if (const auto* dre = llvm::dyn_cast_or_null<clang::DeclRefExpr>(val))
			{
				if (const auto* vd = llvm::dyn_cast<clang::VarDecl>(dre->getDecl()))
				{
					if (vd->hasGlobalStorage() && is_syntax_symbol_ptr(vd->getType()))
						m_db.record_getter_alias(get_helper_key(fn), get_canonical_decl_key(vd));
				}
			}
		}

		// Trivial setter: m_field = param;
		if (const auto* bin = llvm::dyn_cast<clang::BinaryOperator>(onlyStmt))
		{
			if (bin->getOpcode() == clang::BO_Assign && fn->getNumParams() == 1)
			{
				const clang::Expr* lhs = unwrap_expr(bin->getLHS());
				const clang::Expr* rhs = unwrap_expr(bin->getRHS());
				if (const auto* dreRhs = llvm::dyn_cast_or_null<clang::DeclRefExpr>(rhs))
				{
					if (dreRhs->getDecl() == fn->getParamDecl(0))
					{
						if (const auto* me = llvm::dyn_cast_or_null<clang::MemberExpr>(lhs))
						{
							if (const auto* fd = llvm::dyn_cast<clang::FieldDecl>(me->getMemberDecl()))
								m_db.record_setter_alias(get_helper_key(fn), get_canonical_decl_key(fd));
						}
						else if (const auto* dreLhs = llvm::dyn_cast_or_null<clang::DeclRefExpr>(lhs))
						{
							if (const auto* vd = llvm::dyn_cast<clang::VarDecl>(dreLhs->getDecl()))
							{
								if (vd->hasGlobalStorage())
									m_db.record_setter_alias(get_helper_key(fn), get_canonical_decl_key(vd));
							}
						}
					}
				}
			}
		}
	}

	void TuScanner::scan_function_decl(const clang::FunctionDecl* fn)
	{
		if (!fn || !fn->doesThisDeclarationHaveABody())
			return;
		if (fn->isDeleted() || fn->isDefaulted() || fn->isImplicit())
			return;
		if (fn->isTemplated() || fn->isDependentContext())
			return;
		if (is_in_system_header(fn->getLocation()))
			return;

		SourceLocInfo defLoc = make_loc(fn->getLocation());
		if (!defLoc.valid() || !matches_source_prefix(defLoc.file))
			return;

		// Skip SymbolBuilder implementation itself if scanning ShardScript library sources.
		std::string qname = fn->getQualifiedNameAsString();
		if (qname.rfind("shard::SymbolBuilder", 0) == 0 || qname.rfind("shard::SymbolBuilderBase", 0) == 0)
			return;

		detect_trivial_accessor(fn);

		// Skip SymbolBuilder methods / setters already covered, or record helper summary.
		if (is_helper_candidate(fn))
		{
			const std::string key = get_helper_key(fn);
			if (m_db.has_helper_summary(key))
				return;

			EvalEnv env;
			env.helper_mode = true;

			HelperSummary summary;
			summary.key = key;
			summary.qualified_name = qname;
			summary.param_count = fn->getNumParams();
			summary.definition_location = defLoc;
			summary.param_placeholders.resize(fn->getNumParams(), 0);
			summary.param_type_names.resize(fn->getNumParams());

			clang::PrintingPolicy policy(m_ctx.getLangOpts());
			for (unsigned i = 0; i < fn->getNumParams(); ++i)
			{
				const clang::ParmVarDecl* param = fn->getParamDecl(i);
				summary.param_type_names[i] = param->getType().getAsString(policy);

				if (auto builderKind = get_symbol_builder_kind(param->getType()))
				{
					SymbolId phId = m_db.allocate_symbol(*builderKind, "<helper_param_" + std::to_string(i) + ">", 0);
					if (auto* ph = m_db.get_symbol(phId))
						ph->is_helper_placeholder = true;
					summary.param_placeholders[i] = phId;
					env.locals[param] = EvalValue::from_symbol(phId);
				}
				else if (is_syntax_symbol_ptr(param->getType()))
				{
					SymbolId phId = m_db.allocate_symbol(SymbolKind::Struct, "<helper_param_" + std::to_string(i) + ">", 0);
					if (auto* ph = m_db.get_symbol(phId))
						ph->is_helper_placeholder = true;
					summary.param_placeholders[i] = phId;
					EvalValue ev;
					ev.portable.kind = PortableValue::Kind::SymbolRef;
					ev.portable.symbol_id = phId;
					ev.portable.type_ref = TypeRef::make_param_ref(i);
					ev.portable.param_index = i;
					env.locals[param] = std::move(ev);
				}
				else
				{
					EvalValue ev;
					ev.portable.param_index = i;
					ev.portable.type_ref = TypeRef::make_param_ref(i);
					if (param->getName().contains_insensitive("callback") || param->getName().contains_insensitive("handler"))
					{
						CallbackInfo cb;
						cb.kind = "param_ref";
						cb.param_index = i;
						ev.portable.kind = PortableValue::Kind::CallbackVal;
						ev.portable.callback = cb;
					}
					env.locals[param] = std::move(ev);
				}
			}

			m_activeStack.insert(fn);
			eval_stmt(fn->getBody(), env);
			m_activeStack.erase(fn);

			m_db.register_helper_summary(std::move(summary));
			return;
		}

		// Non-helper function: deduplicate inline header functions by key + def location.
		std::string visitKey = get_helper_key(fn) + "@" + defLoc.file + ":" + std::to_string(defLoc.line);
		if (!m_visitedNonHelperFuncs.insert(visitKey).second)
			return;

		EvalEnv env;
		m_activeStack.insert(fn);
		eval_stmt(fn->getBody(), env);
		m_activeStack.erase(fn);
	}

	const clang::Expr* TuScanner::unwrap_expr(const clang::Expr* expr) const
	{
		while (expr)
		{
			expr = expr->IgnoreParens();
			if (const auto* ewc = llvm::dyn_cast<clang::ExprWithCleanups>(expr))
			{
				expr = ewc->getSubExpr();
				continue;
			}
			if (const auto* mte = llvm::dyn_cast<clang::MaterializeTemporaryExpr>(expr))
			{
				expr = mte->getSubExpr();
				continue;
			}
			if (const auto* bte = llvm::dyn_cast<clang::CXXBindTemporaryExpr>(expr))
			{
				expr = bte->getSubExpr();
				continue;
			}
			if (const auto* ce = llvm::dyn_cast<clang::ConstantExpr>(expr))
			{
				expr = ce->getSubExpr();
				continue;
			}
			if (const auto* dae = llvm::dyn_cast<clang::CXXDefaultArgExpr>(expr))
			{
				expr = dae->getExpr();
				continue;
			}
			if (const auto* snttp = llvm::dyn_cast<clang::SubstNonTypeTemplateParmExpr>(expr))
			{
				expr = snttp->getReplacement();
				continue;
			}
			if (const auto* ice = llvm::dyn_cast<clang::ImplicitCastExpr>(expr))
			{
				expr = ice->getSubExpr();
				continue;
			}
			if (const auto* fce = llvm::dyn_cast<clang::CXXFunctionalCastExpr>(expr))
			{
				expr = fce->getSubExpr();
				continue;
			}
			break;
		}
		return expr;
	}

	std::optional<std::string> TuScanner::eval_string(const clang::Expr* expr, EvalEnv& env)
	{
		if (!expr)
			return std::nullopt;
		expr = unwrap_expr(expr);
		if (!expr)
			return std::nullopt;

		if (const auto* sl = llvm::dyn_cast<clang::StringLiteral>(expr))
			return decode_clang_string_literal(sl);

		if (const auto* ctor = llvm::dyn_cast<clang::CXXConstructExpr>(expr))
		{
			if (ctor->getNumArgs() >= 1)
			{
				if (auto inner = eval_string(ctor->getArg(0), env))
					return inner;
			}
		}

		EvalValue ev = eval_expr(expr, env);
		if (ev.portable.kind == PortableValue::Kind::StringVal)
			return ev.portable.str_val;

		return std::nullopt;
	}

	std::optional<std::int64_t> TuScanner::eval_int(const clang::Expr* expr, EvalEnv& env)
	{
		if (!expr)
			return std::nullopt;
		expr = unwrap_expr(expr);
		if (!expr)
			return std::nullopt;

		if (!expr->isTypeDependent() && !expr->isValueDependent())
		{
			clang::Expr::EvalResult res;
			if (expr->EvaluateAsInt(res, m_ctx))
				return res.Val.getInt().getExtValue();
		}

		EvalValue ev = eval_expr(expr, env);
		if (ev.portable.kind == PortableValue::Kind::IntVal)
			return ev.portable.int_val;

		return std::nullopt;
	}

	std::optional<bool> TuScanner::eval_bool(const clang::Expr* expr, EvalEnv& env)
	{
		if (!expr)
			return std::nullopt;
		expr = unwrap_expr(expr);
		if (!expr)
			return std::nullopt;

		if (const auto* bl = llvm::dyn_cast<clang::CXXBoolLiteralExpr>(expr))
			return bl->getValue();

		if (!expr->isTypeDependent() && !expr->isValueDependent())
		{
			bool bval = false;
			if (expr->EvaluateAsBooleanCondition(bval, m_ctx))
				return bval;
		}

		EvalValue ev = eval_expr(expr, env);
		if (ev.portable.kind == PortableValue::Kind::BoolVal)
			return ev.portable.bool_val;

		return std::nullopt;
	}

	std::string TuScanner::eval_enum_name(const clang::Expr* expr, EvalEnv& env)
	{
		if (!expr)
			return {};
		const clang::Expr* un = unwrap_expr(expr);
		if (!un)
			return {};

		if (const auto* dre = llvm::dyn_cast<clang::DeclRefExpr>(un))
		{
			if (const auto* ecd = llvm::dyn_cast<clang::EnumConstantDecl>(dre->getDecl()))
				return ecd->getNameAsString();
		}

		// Evaluate enum integer value and match enumerator on its EnumDecl.
		if (auto val = eval_int(expr, env))
		{
			clang::QualType qt = un->getType();
			if (const auto* et = qt->getAs<clang::EnumType>())
			{
				const clang::EnumDecl* ed = et->getDecl();
				for (const clang::EnumConstantDecl* ecd : ed->enumerators())
				{
					if (ecd->getInitVal().getExtValue() == *val)
						return ecd->getNameAsString();
				}
			}
		}

		return get_source_text(un);
	}

	std::string TuScanner::eval_accessibility(const clang::Expr* expr, EvalEnv& env)
	{
		std::string name = eval_enum_name(expr, env);
		if (name == "Public" || name == "ACS_PUBLIC")
			return "public";
		if (name == "Private" || name == "ACS_PRIVATE")
			return "private";
		return ascii_lower(name);
	}

	std::string TuScanner::eval_linking(const clang::Expr* expr, EvalEnv& env)
	{
		std::string name = eval_enum_name(expr, env);
		if (name == "Instance" || name == "LINK_INSTANCE")
			return "instance";
		if (name == "Static" || name == "LINK_STATIC")
			return "static";
		return ascii_lower(name);
	}

	std::string TuScanner::eval_escape_contract(const clang::Expr* expr, EvalEnv& env)
	{
		std::string name = eval_enum_name(expr, env);
		if (name == "BORROW" || name == "ESC_BORROW") return "BORROW";
		if (name == "BOUNDED" || name == "ESC_BOUNDED") return "BOUNDED";
		if (name == "GLOBAL" || name == "ESC_GLOBAL") return "GLOBAL";
		return name;
	}

	std::string TuScanner::eval_token_name(const clang::Expr* expr, EvalEnv& env)
	{
		return eval_enum_name(expr, env);
	}

	TypeRef TuScanner::eval_type_ref(const clang::Expr* expr, EvalEnv& env)
	{
		if (!expr)
			return TypeRef::make_empty();
		EvalValue ev = eval_expr(expr, env);
		TypeRef tr = ev.portable.as_type_ref();
		if (!tr.is_empty())
			return tr;

		std::string raw = get_source_text(unwrap_expr(expr));
		if (!raw.empty())
			return TypeRef::make_unresolved(std::move(raw));
		return TypeRef::make_empty();
	}

	CallbackInfo TuScanner::eval_callback(const clang::Expr* expr, EvalEnv& env, bool isAsync)
	{
		CallbackInfo cb;
		cb.is_async = isAsync;
		if (!expr)
			return cb;

		const clang::Expr* cur = expr;
		while (cur)
		{
			cur = cur->IgnoreParens();
			if (const auto* ewc = llvm::dyn_cast<clang::ExprWithCleanups>(cur)) { cur = ewc->getSubExpr(); continue; }
			if (const auto* mte = llvm::dyn_cast<clang::MaterializeTemporaryExpr>(cur)) { cur = mte->getSubExpr(); continue; }
			if (const auto* bte = llvm::dyn_cast<clang::CXXBindTemporaryExpr>(cur)) { cur = bte->getSubExpr(); continue; }
			if (const auto* ice = llvm::dyn_cast<clang::ImplicitCastExpr>(cur))
			{
				// Conversion from lambda -> FuncHandler function pointer often goes through CXXMemberCallExpr(operator FuncHandler())
				cur = ice->getSubExpr();
				continue;
			}
			if (const auto* mcall = llvm::dyn_cast<clang::CXXMemberCallExpr>(cur))
			{
				if (llvm::isa_and_nonnull<clang::CXXConversionDecl>(mcall->getMethodDecl()))
				{
					cur = mcall->getImplicitObjectArgument();
					continue;
				}
			}
			if (const auto* uo = llvm::dyn_cast<clang::UnaryOperator>(cur))
			{
				if (uo->getOpcode() == clang::UO_AddrOf)
				{
					cur = uo->getSubExpr();
					continue;
				}
			}
			if (const auto* snttp = llvm::dyn_cast<clang::SubstNonTypeTemplateParmExpr>(cur))
			{
				cur = snttp->getReplacement();
				continue;
			}
			break;
		}

		if (const auto* le = llvm::dyn_cast_or_null<clang::LambdaExpr>(cur))
		{
			cb.kind = "lambda";
			cb.location = make_loc(le->getBeginLoc());
			return cb;
		}

		if (const auto* dre = llvm::dyn_cast_or_null<clang::DeclRefExpr>(cur))
		{
			if (const auto* fd = llvm::dyn_cast<clang::FunctionDecl>(dre->getDecl()))
			{
				cb.kind = llvm::isa<clang::CXXMethodDecl>(fd) ? "member_function" : "function";
				cb.name = fd->getQualifiedNameAsString();
				cb.location = make_loc(dre->getLocation());
				return cb;
			}
			if (const auto* vd = llvm::dyn_cast<clang::ValueDecl>(dre->getDecl()))
			{
				auto it = env.locals.find(vd);
				if (it != env.locals.end() && it->second.portable.kind == PortableValue::Kind::CallbackVal)
					return it->second.portable.callback;
				if (it != env.locals.end() && it->second.portable.param_index.has_value())
				{
					cb.kind = "param_ref";
					cb.param_index = it->second.portable.param_index;
					return cb;
				}
			}
		}

		cb.kind = "expr";
		cb.signature = get_source_text(cur);
		cb.location = make_loc(expr->getBeginLoc());
		return cb;
	}

	SymbolId TuScanner::create_member_under(
		SymbolId parentId,
		SymbolKind kind,
		std::string name,
		clang::SourceLocation loc,
		const EvalEnv& env)
	{
		const SymbolId id = m_db.allocate_symbol(kind, std::move(name), parentId);
		if (auto* node = m_db.get_symbol(id))
		{
			node->conditional = (env.branch_depth > 0);
			node->is_helper_placeholder = env.helper_mode;
			node->add_location(make_loc(loc));
		}
		return id;
	}

	void TuScanner::apply_effects_method(
		SymbolNode& target,
		const std::string& methodName,
		const std::vector<const clang::Expr*>& args,
		EvalEnv& env)
	{
		if (methodName == "set_may_throw")
		{
			target.effects.may_throw = args.empty() ? true : eval_bool(args[0], env).value_or(true);
		}
		else if (methodName == "set_throws_type" && !args.empty())
		{
			TypeRef tr = eval_type_ref(args[0], env);
			if (!tr.is_empty())
			{
				target.effects.may_throw = true;
				target.effects.throws_types.push_back(std::move(tr));
			}
		}
		else if (methodName == "set_mutates_instance")
		{
			target.effects.mutates_instance = args.empty() ? true : eval_bool(args[0], env).value_or(true);
		}
		else if (methodName == "set_mutates_static")
		{
			target.effects.mutates_static = args.empty() ? true : eval_bool(args[0], env).value_or(true);
		}
		else if (methodName == "set_mutates_arguments")
		{
			target.effects.mutates_arguments = args.empty() ? true : eval_bool(args[0], env).value_or(true);
		}
		else if (methodName == "set_has_unknown_side_effects")
		{
			target.effects.has_unknown_side_effects = args.empty() ? true : eval_bool(args[0], env).value_or(true);
		}
		else if (methodName == "set_instance_escape" && !args.empty())
		{
			target.effects.instance_escape = eval_escape_contract(args[0], env);
		}
		else if (methodName == "promise_pure_function")
		{
			const bool val = args.empty() ? true : eval_bool(args[0], env).value_or(true);
			target.effects.pure = val;
			target.effects.may_throw = !val;
			target.effects.mutates_instance = !val;
			target.effects.mutates_static = !val;
			target.effects.mutates_arguments = !val;
			target.effects.has_unknown_side_effects = !val;
		}
	}

	EvalValue TuScanner::handle_builder_construct(const clang::CXXConstructExpr* ctorExpr, EvalEnv& env)
	{
		if (!ctorExpr)
			return EvalValue::unknown();
		const auto kindOpt = get_symbol_builder_kind(ctorExpr->getType());
		if (!kindOpt.has_value())
			return EvalValue::unknown();

		const SymbolKind kind = *kindOpt;
		const clang::CXXConstructorDecl* ctorDecl = ctorExpr->getConstructor();

		// Move/copy constructor: SymbolBuilder(SymbolBuilder&&)
		if (ctorDecl && (ctorDecl->isCopyConstructor() || ctorDecl->isMoveConstructor()) && ctorExpr->getNumArgs() >= 1)
			return eval_expr(ctorExpr->getArg(0), env);

		const unsigned n = ctorExpr->getNumArgs();
		if (n < 2)
			return EvalValue::unknown();

		// Notice constructors have either:
		// 1) (ctx/table, ExistingSymbolPtr) -> re-attach constructor
		// 2) (ctx/table, name, ...) -> creation constructor
		const clang::Expr* arg1 = ctorExpr->getArg(1);

		// Case 1: Re-attach constructor for StructSymbol, FieldSymbol, MethodSymbol, AccessorSymbol
		if (n == 2 && (kind == SymbolKind::Struct || kind == SymbolKind::Field || kind == SymbolKind::Method || kind == SymbolKind::Accessor)
			&& arg1->getType()->isPointerType())
		{
			EvalValue targetEv = eval_expr(arg1, env);
			if (targetEv.portable.kind == PortableValue::Kind::SymbolRef && targetEv.portable.symbol_id != 0)
			{
				if (auto* node = m_db.get_symbol(targetEv.portable.symbol_id))
					node->add_location(make_loc(ctorExpr->getBeginLoc()));
				return EvalValue::from_symbol(targetEv.portable.symbol_id);
			}

			// Cross-TU slot attachment stub (will merge into canonical symbol in Phase 2)
			std::string slotKey;
			if (targetEv.portable.kind == PortableValue::Kind::SlotRef)
				slotKey = targetEv.portable.str_val;
			else if (targetEv.portable.kind == PortableValue::Kind::TypeRefVal && targetEv.portable.type_ref.kind == TypeRef::Kind::Slot)
				slotKey = targetEv.portable.type_ref.name;

			SymbolId stubId = m_db.allocate_symbol(kind, "<attached:" + slotKey + ">", 0);
			if (auto* stub = m_db.get_symbol(stubId))
			{
				stub->attached_to_slot = slotKey;
				stub->conditional = (env.branch_depth > 0);
				stub->is_helper_placeholder = env.helper_mode;
				stub->add_location(make_loc(ctorExpr->getBeginLoc()));
			}
			return EvalValue::from_symbol(stubId);
		}

		auto get_parent_id = [&](const clang::Expr* parentExpr, SymbolId fallback) -> SymbolId
		{
			if (!parentExpr)
				return fallback;
			const clang::Expr* unwrapped = unwrap_expr(parentExpr);
			if (llvm::isa_and_nonnull<clang::CXXNullPtrLiteralExpr>(unwrapped))
				return fallback;
			if (auto intVal = eval_int(unwrapped, env); intVal.has_value() && *intVal == 0)
				return fallback;
			EvalValue pv = eval_expr(parentExpr, env);
			if (SymbolId pid = pv.as_symbol_id())
				return pid;
			std::string slot;
			if (pv.portable.kind == PortableValue::Kind::SlotRef)
				slot = pv.portable.str_val;
			else if (pv.portable.kind == PortableValue::Kind::TypeRefVal && pv.portable.type_ref.kind == TypeRef::Kind::Slot)
				slot = pv.portable.type_ref.name;
			if (!slot.empty())
			{
				SymbolId stubId = m_db.allocate_symbol(SymbolKind::Namespace, "<parent_slot:" + slot + ">", 0);
				if (auto* stub = m_db.get_symbol(stubId))
				{
					stub->attached_to_slot = slot;
					stub->is_helper_placeholder = env.helper_mode;
				}
				return stubId;
			}
			return fallback;
		};

		switch (kind)
		{
			case SymbolKind::Namespace:
			{
				std::string name = eval_string(ctorExpr->getArg(1), env).value_or("<unnamed>");
				SymbolId parentId = (n >= 3) ? get_parent_id(ctorExpr->getArg(2), m_db.root_namespace_id()) : m_db.root_namespace_id();
				SymbolId id = create_member_under(parentId, SymbolKind::Namespace, std::move(name), ctorExpr->getBeginLoc(), env);
				return EvalValue::from_symbol(id);
			}
			case SymbolKind::Struct:
			{
				std::string name = eval_string(ctorExpr->getArg(1), env).value_or("<unnamed>");
				SymbolId parentId = (n >= 3) ? get_parent_id(ctorExpr->getArg(2), m_db.root_namespace_id()) : m_db.root_namespace_id();
				SymbolId id = create_member_under(parentId, SymbolKind::Struct, std::move(name), ctorExpr->getBeginLoc(), env);
				if (auto* node = m_db.get_symbol(id))
					node->accessibility = "public";
				return EvalValue::from_symbol(id);
			}
			case SymbolKind::Interface:
			{
				std::string name = eval_string(ctorExpr->getArg(1), env).value_or("<unnamed>");
				SymbolId parentId = (n >= 3) ? get_parent_id(ctorExpr->getArg(2), m_db.root_namespace_id()) : m_db.root_namespace_id();
				SymbolId id = create_member_under(parentId, SymbolKind::Interface, std::move(name), ctorExpr->getBeginLoc(), env);
				if (auto* node = m_db.get_symbol(id))
					node->accessibility = "public";
				return EvalValue::from_symbol(id);
			}
			case SymbolKind::Delegate:
			{
				if (n < 4) break;
				std::string name = eval_string(ctorExpr->getArg(1), env).value_or("<unnamed>");
				TypeRef ret = eval_type_ref(ctorExpr->getArg(2), env);
				SymbolId parentId = get_parent_id(ctorExpr->getArg(3), m_db.root_namespace_id());
				SymbolId id = create_member_under(parentId, SymbolKind::Delegate, std::move(name), ctorExpr->getBeginLoc(), env);
				if (auto* node = m_db.get_symbol(id))
				{
					node->return_type = std::move(ret);
					node->accessibility = "public";
				}
				return EvalValue::from_symbol(id);
			}
			case SymbolKind::Enum:
			{
				if (n < 4) break;
				std::string name = eval_string(ctorExpr->getArg(1), env).value_or("<unnamed>");
				bool isFlags = eval_bool(ctorExpr->getArg(2), env).value_or(false);
				SymbolId parentId = get_parent_id(ctorExpr->getArg(3), m_db.root_namespace_id());
				SymbolId id = create_member_under(parentId, SymbolKind::Enum, std::move(name), ctorExpr->getBeginLoc(), env);
				if (auto* node = m_db.get_symbol(id))
				{
					node->is_flags = isFlags;
					node->accessibility = "public";
				}
				return EvalValue::from_symbol(id);
			}
			case SymbolKind::Field:
			{
				if (n < 6) break;
				std::string name = eval_string(ctorExpr->getArg(1), env).value_or("<unnamed>");
				TypeRef type = eval_type_ref(ctorExpr->getArg(2), env);
				std::string linking = eval_linking(ctorExpr->getArg(3), env);
				std::string access = eval_accessibility(ctorExpr->getArg(4), env);
				SymbolId parentId = get_parent_id(ctorExpr->getArg(5), 0);
				SymbolId id = create_member_under(parentId, SymbolKind::Field, std::move(name), ctorExpr->getBeginLoc(), env);
				if (auto* node = m_db.get_symbol(id))
				{
					node->type = std::move(type);
					node->linking = std::move(linking);
					node->accessibility = std::move(access);
				}
				return EvalValue::from_symbol(id);
			}
			case SymbolKind::Method:
			{
				if (n < 6) break;
				std::string name = eval_string(ctorExpr->getArg(1), env).value_or("<unnamed>");
				TypeRef ret = eval_type_ref(ctorExpr->getArg(2), env);
				std::string linking = eval_linking(ctorExpr->getArg(3), env);
				std::string access = eval_accessibility(ctorExpr->getArg(4), env);
				SymbolId parentId = get_parent_id(ctorExpr->getArg(5), 0);
				SymbolId id = create_member_under(parentId, SymbolKind::Method, std::move(name), ctorExpr->getBeginLoc(), env);
				if (auto* node = m_db.get_symbol(id))
				{
					node->return_type = std::move(ret);
					node->linking = std::move(linking);
					node->accessibility = std::move(access);
				}
				return EvalValue::from_symbol(id);
			}
			case SymbolKind::Constructor:
			{
				if (n < 3) break;
				std::string access = eval_accessibility(ctorExpr->getArg(1), env);
				SymbolId parentId = get_parent_id(ctorExpr->getArg(2), 0);
				SymbolId id = create_member_under(parentId, SymbolKind::Constructor, "ctor", ctorExpr->getBeginLoc(), env);
				if (auto* node = m_db.get_symbol(id))
				{
					node->return_type = TypeRef::make_primitive("void");
					node->linking = "instance";
					node->accessibility = std::move(access);
				}
				return EvalValue::from_symbol(id);
			}
			case SymbolKind::Operator:
			{
				if (n < 6) break;
				std::string tok = eval_token_name(ctorExpr->getArg(1), env);
				TypeRef ret = eval_type_ref(ctorExpr->getArg(2), env);
				std::string linking = eval_linking(ctorExpr->getArg(3), env);
				std::string access = eval_accessibility(ctorExpr->getArg(4), env);
				SymbolId parentId = get_parent_id(ctorExpr->getArg(5), 0);
				SymbolId id = create_member_under(parentId, SymbolKind::Operator, operator_method_name_from_token(tok), ctorExpr->getBeginLoc(), env);
				if (auto* node = m_db.get_symbol(id))
				{
					node->operator_token = std::move(tok);
					node->return_type = std::move(ret);
					node->linking = std::move(linking);
					node->accessibility = std::move(access);
				}
				return EvalValue::from_symbol(id);
			}
			case SymbolKind::Property:
			{
				if (n < 6) break;
				std::string name = eval_string(ctorExpr->getArg(1), env).value_or("<unnamed>");
				TypeRef type = eval_type_ref(ctorExpr->getArg(2), env);
				std::string linking = eval_linking(ctorExpr->getArg(3), env);
				std::string access = eval_accessibility(ctorExpr->getArg(4), env);
				SymbolId parentId = get_parent_id(ctorExpr->getArg(5), 0);
				SymbolId id = create_member_under(parentId, SymbolKind::Property, std::move(name), ctorExpr->getBeginLoc(), env);
				if (auto* node = m_db.get_symbol(id))
				{
					node->type = std::move(type);
					node->linking = std::move(linking);
					node->accessibility = std::move(access);
				}
				return EvalValue::from_symbol(id);
			}
			case SymbolKind::Indexator:
			{
				if (n < 6) break;
				std::string name = eval_string(ctorExpr->getArg(1), env).value_or("index");
				TypeRef type = eval_type_ref(ctorExpr->getArg(2), env);
				std::string linking = eval_linking(ctorExpr->getArg(3), env);
				std::string access = eval_accessibility(ctorExpr->getArg(4), env);
				SymbolId parentId = get_parent_id(ctorExpr->getArg(5), 0);
				SymbolId id = create_member_under(parentId, SymbolKind::Indexator, std::move(name), ctorExpr->getBeginLoc(), env);
				if (auto* node = m_db.get_symbol(id))
				{
					node->type = std::move(type);
					node->linking = std::move(linking);
					node->accessibility = std::move(access);
				}
				return EvalValue::from_symbol(id);
			}
			case SymbolKind::Accessor:
			{
				if (n < 4) break;
				bool isGetter = eval_bool(ctorExpr->getArg(1), env).value_or(true);
				std::string access = eval_accessibility(ctorExpr->getArg(2), env);
				SymbolId parentId = get_parent_id(ctorExpr->getArg(3), 0);
				std::string accName = isGetter ? "get" : "set";
				TypeRef retType = TypeRef::make_primitive("void");
				std::string linking;
				if (const auto* prop = m_db.get_symbol(parentId))
				{
					accName = (isGetter ? "get_" : "set_") + prop->name;
					linking = prop->linking;
					if (isGetter && prop->type.has_value())
						retType = *prop->type;
				}
				SymbolId id = create_member_under(parentId, SymbolKind::Accessor, std::move(accName), ctorExpr->getBeginLoc(), env);
				if (auto* node = m_db.get_symbol(id))
				{
					node->is_getter = isGetter;
					node->return_type = std::move(retType);
					node->linking = std::move(linking);
					node->accessibility = std::move(access);
					if (!isGetter)
					{
						if (const auto* prop = m_db.get_symbol(parentId); prop && prop->type.has_value())
							node->parameters.push_back(ParamInfo{ "value", *prop->type, "GLOBAL" });
					}
				}
				return EvalValue::from_symbol(id);
			}
			case SymbolKind::TypeParameter:
			{
				if (n < 3) break;
				std::string name = eval_string(ctorExpr->getArg(1), env).value_or("T");
				SymbolId parentId = get_parent_id(ctorExpr->getArg(2), 0);
				SymbolId id = create_member_under(parentId, SymbolKind::TypeParameter, std::move(name), ctorExpr->getBeginLoc(), env);
				return EvalValue::from_symbol(id);
			}
		}

		return EvalValue::unknown();
	}

	EvalValue TuScanner::handle_builder_method(const clang::CXXMemberCallExpr* call, EvalEnv& env)
	{
		const clang::CXXMethodDecl* method = call->getMethodDecl();
		if (!method)
			return EvalValue::unknown();

		EvalValue recv = eval_expr(call->getImplicitObjectArgument(), env);
		SymbolId recvId = recv.as_symbol_id();

		std::string methodName;
		if (llvm::isa<clang::CXXConversionDecl>(method))
			return EvalValue::from_symbol(recvId);

		methodName = method->getNameAsString();

		if (methodName == "get")
			return EvalValue::from_symbol(recvId);

		if (methodName == "get_factory")
			return EvalValue::unknown();

		if (recvId == 0)
			return EvalValue::unknown();

		std::vector<const clang::Expr*> args(call->getArgs(), call->getArgs() + call->getNumArgs());
		const clang::SourceLocation loc = call->getBeginLoc();

		// Creation methods (return new SymbolBuilder<ChildKind>)
		if (methodName == "add_namespace" && !args.empty())
		{
			std::string name = eval_string(args[0], env).value_or("<unnamed>");
			SymbolId childId = create_member_under(recvId, SymbolKind::Namespace, std::move(name), loc, env);
			return EvalValue::from_symbol(childId);
		}
		if (methodName == "add_struct" && !args.empty())
		{
			std::string name = eval_string(args[0], env).value_or("<unnamed>");
			std::string linking = args.size() >= 2 ? eval_linking(args[1], env) : "instance";
			std::string access = args.size() >= 3 ? eval_accessibility(args[2], env) : "public";
			SymbolId childId = create_member_under(recvId, SymbolKind::Struct, std::move(name), loc, env);
			if (auto* child = m_db.get_symbol(childId))
			{
				child->linking = std::move(linking);
				child->accessibility = std::move(access);
			}
			return EvalValue::from_symbol(childId);
		}
		if (methodName == "add_interface" && !args.empty())
		{
			std::string name = eval_string(args[0], env).value_or("<unnamed>");
			std::string access = args.size() >= 2 ? eval_accessibility(args[1], env) : "public";
			SymbolId childId = create_member_under(recvId, SymbolKind::Interface, std::move(name), loc, env);
			if (auto* child = m_db.get_symbol(childId))
				child->accessibility = std::move(access);
			return EvalValue::from_symbol(childId);
		}
		if (methodName == "add_delegate" && args.size() >= 2)
		{
			std::string name = eval_string(args[0], env).value_or("<unnamed>");
			TypeRef ret = eval_type_ref(args[1], env);
			std::string access = args.size() >= 3 ? eval_accessibility(args[2], env) : "public";
			SymbolId childId = create_member_under(recvId, SymbolKind::Delegate, std::move(name), loc, env);
			if (auto* child = m_db.get_symbol(childId))
			{
				child->return_type = std::move(ret);
				child->accessibility = std::move(access);
			}
			return EvalValue::from_symbol(childId);
		}
		if (methodName == "add_enum" && !args.empty())
		{
			std::string name = eval_string(args[0], env).value_or("<unnamed>");
			bool isFlags = args.size() >= 2 ? eval_bool(args[1], env).value_or(false) : false;
			std::string access = args.size() >= 3 ? eval_accessibility(args[2], env) : "public";
			SymbolId childId = create_member_under(recvId, SymbolKind::Enum, std::move(name), loc, env);
			if (auto* child = m_db.get_symbol(childId))
			{
				child->is_flags = isFlags;
				child->accessibility = std::move(access);
			}
			return EvalValue::from_symbol(childId);
		}
		if (methodName == "add_constructor")
		{
			std::string access = !args.empty() ? eval_accessibility(args[0], env) : "public";
			SymbolId childId = create_member_under(recvId, SymbolKind::Constructor, "ctor", loc, env);
			if (auto* child = m_db.get_symbol(childId))
			{
				child->return_type = TypeRef::make_primitive("void");
				child->linking = "instance";
				child->accessibility = std::move(access);
			}
			return EvalValue::from_symbol(childId);
		}
		if (methodName == "add_method" && args.size() >= 3)
		{
			std::string name = eval_string(args[0], env).value_or("<unnamed>");
			TypeRef ret = eval_type_ref(args[1], env);
			std::string linking = eval_linking(args[2], env);
			std::string access = args.size() >= 4 ? eval_accessibility(args[3], env) : "public";
			SymbolId childId = create_member_under(recvId, SymbolKind::Method, std::move(name), loc, env);
			if (auto* child = m_db.get_symbol(childId))
			{
				child->return_type = std::move(ret);
				child->linking = std::move(linking);
				child->accessibility = std::move(access);
			}
			return EvalValue::from_symbol(childId);
		}
		if (methodName == "add_field" && args.size() >= 3)
		{
			std::string name = eval_string(args[0], env).value_or("<unnamed>");
			TypeRef type = eval_type_ref(args[1], env);
			std::string linking = eval_linking(args[2], env);
			std::string access = args.size() >= 4 ? eval_accessibility(args[3], env) : "public";
			SymbolId childId = create_member_under(recvId, SymbolKind::Field, std::move(name), loc, env);
			if (auto* child = m_db.get_symbol(childId))
			{
				child->type = std::move(type);
				child->linking = std::move(linking);
				child->accessibility = std::move(access);
			}
			return EvalValue::from_symbol(childId);
		}
		if (methodName == "add_property" && args.size() >= 3)
		{
			std::string name = eval_string(args[0], env).value_or("<unnamed>");
			TypeRef type = eval_type_ref(args[1], env);
			std::string linking = eval_linking(args[2], env);
			std::string access = args.size() >= 4 ? eval_accessibility(args[3], env) : "public";
			SymbolId childId = create_member_under(recvId, SymbolKind::Property, std::move(name), loc, env);
			if (auto* child = m_db.get_symbol(childId))
			{
				child->type = std::move(type);
				child->linking = std::move(linking);
				child->accessibility = std::move(access);
			}
			return EvalValue::from_symbol(childId);
		}
		if (methodName == "add_indexator" && args.size() >= 2)
		{
			TypeRef type = eval_type_ref(args[0], env);
			std::string linking = eval_linking(args[1], env);
			std::string access = args.size() >= 3 ? eval_accessibility(args[2], env) : "public";
			SymbolId childId = create_member_under(recvId, SymbolKind::Indexator, "index", loc, env);
			if (auto* child = m_db.get_symbol(childId))
			{
				child->type = std::move(type);
				child->linking = std::move(linking);
				child->accessibility = std::move(access);
			}
			return EvalValue::from_symbol(childId);
		}
		if (methodName == "add_type_parameter" && !args.empty())
		{
			std::string name = eval_string(args[0], env).value_or("T");
			SymbolId childId = create_member_under(recvId, SymbolKind::TypeParameter, std::move(name), loc, env);
			return EvalValue::from_symbol(childId);
		}
		if (methodName == "add_operator" && args.size() >= 3)
		{
			std::string tok = eval_token_name(args[0], env);
			TypeRef ret = eval_type_ref(args[1], env);
			std::string linking = eval_linking(args[2], env);
			std::string access = args.size() >= 4 ? eval_accessibility(args[3], env) : "public";
			SymbolId childId = create_member_under(recvId, SymbolKind::Operator, operator_method_name_from_token(tok), loc, env);
			if (auto* child = m_db.get_symbol(childId))
			{
				child->operator_token = std::move(tok);
				child->return_type = std::move(ret);
				child->linking = std::move(linking);
				child->accessibility = std::move(access);
			}
			return EvalValue::from_symbol(childId);
		}
		if (methodName == "add_cast_operator" && !args.empty())
		{
			TypeRef target = eval_type_ref(args[0], env);
			std::string linking = args.size() >= 2 ? eval_linking(args[1], env) : "static";
			std::string access = args.size() >= 3 ? eval_accessibility(args[2], env) : "public";
			SymbolId childId = create_member_under(recvId, SymbolKind::Operator, "op_AsOperator", loc, env);
			if (auto* child = m_db.get_symbol(childId))
			{
				child->operator_token = "AsOperator";
				child->is_cast_operator = true;
				child->return_type = std::move(target);
				child->linking = std::move(linking);
				child->accessibility = std::move(access);
			}
			return EvalValue::from_symbol(childId);
		}
		if (methodName == "add_backing_field")
		{
			SymbolId ownerParent = 0;
			std::string fieldName = "<backing>k__BackingField";
			std::optional<TypeRef> fieldType;
			std::string linking;
			if (const auto* prop = m_db.get_symbol(recvId))
			{
				ownerParent = prop->parent_id;
				fieldName = "<" + prop->name + ">k__BackingField";
				fieldType = prop->type;
				linking = prop->linking;
			}
			SymbolId fieldId = create_member_under(ownerParent, SymbolKind::Field, std::move(fieldName), loc, env);
			if (auto* f = m_db.get_symbol(fieldId))
			{
				f->type = std::move(fieldType);
				f->linking = std::move(linking);
				f->accessibility = "private";
				f->is_backing_field = true;
			}
			return EvalValue::from_symbol(fieldId);
		}
		if (methodName == "add_getter" || methodName == "add_setter")
		{
			const bool isGetter = (methodName == "add_getter");
			std::string access = !args.empty() ? eval_accessibility(args[0], env) : "public";
			std::string accName = isGetter ? "get" : "set";
			TypeRef retType = TypeRef::make_primitive("void");
			std::string linking;
			std::vector<ParamInfo> copiedParams;
			bool isIndexator = false;
			std::optional<TypeRef> propType;

			if (const auto* prop = m_db.get_symbol(recvId))
			{
				isIndexator = (prop->kind == SymbolKind::Indexator);
				accName = isIndexator ? (isGetter ? "get" : "set") : ((isGetter ? "get_" : "set_") + prop->name);
				linking = prop->linking;
				propType = prop->type;
				if (isGetter && prop->type.has_value())
					retType = *prop->type;
				if (isIndexator)
					copiedParams = prop->parameters;
			}

			SymbolId accId = create_member_under(recvId, SymbolKind::Accessor, std::move(accName), loc, env);
			if (auto* acc = m_db.get_symbol(accId))
			{
				acc->is_getter = isGetter;
				acc->return_type = std::move(retType);
				acc->linking = std::move(linking);
				acc->accessibility = std::move(access);
				for (auto& cp : copiedParams)
					acc->parameters.push_back(std::move(cp));
				if (!isGetter && propType.has_value())
					acc->parameters.push_back(ParamInfo{ "value", *propType, "GLOBAL" });
			}
			return EvalValue::from_symbol(accId);
		}

		// Fluent mutation methods (return *this -> recvId)
		SymbolNode* target = m_db.get_symbol(recvId);
		if (!target)
			return EvalValue::from_symbol(recvId);

		if (methodName == "implements" && !args.empty())
		{
			TypeRef iface = eval_type_ref(args[0], env);
			target->implements.push_back(ImplementsInfo{ std::move(iface), env.branch_depth > 0, make_loc(loc) });
		}
		else if (methodName == "declare_global")
		{
			target->is_global = true;
		}
		else if (methodName == "set_flags")
		{
			target->is_flags = args.empty() ? true : eval_bool(args[0], env).value_or(true);
		}
		else if (methodName == "set_is_async")
		{
			target->is_async = args.empty() ? true : eval_bool(args[0], env).value_or(true);
		}
		else if (methodName == "add_value" && args.size() >= 2)
		{
			EnumValueInfo evInfo;
			EvalValue nameEval = eval_expr(args[0], env);
			if (auto s = eval_string(args[0], env))
				evInfo.name = *s;
			else if (nameEval.portable.param_index.has_value())
			{
				evInfo.name = "<param_" + std::to_string(*nameEval.portable.param_index) + ">";
				evInfo.name_param_index = nameEval.portable.param_index;
			}
			else
			{
				evInfo.name = get_source_text(args[0]);
			}

			EvalValue valEval = eval_expr(args[1], env);
			if (auto iv = eval_int(args[1], env))
			{
				evInfo.value = *iv;
				evInfo.has_value = true;
			}
			else if (valEval.portable.param_index.has_value())
			{
				evInfo.value_param_index = valEval.portable.param_index;
			}
			evInfo.raw_expr = get_source_text(unwrap_expr(args[1]));
			evInfo.conditional = (env.branch_depth > 0);
			evInfo.location = make_loc(loc);
			target->enum_values.push_back(std::move(evInfo));
		}
		else if (methodName == "add_parameter" && args.size() >= 2)
		{
			ParamInfo p;
			EvalValue nameEval = eval_expr(args[0], env);
			if (auto s = eval_string(args[0], env))
				p.name = *s;
			else if (nameEval.portable.param_index.has_value())
			{
				p.name = "<param_" + std::to_string(*nameEval.portable.param_index) + ">";
				p.name_param_index = nameEval.portable.param_index;
			}
			else
			{
				p.name = get_source_text(args[0]);
			}
			p.type = eval_type_ref(args[1], env);
			p.escape_contract = args.size() >= 3 ? eval_escape_contract(args[2], env) : "GLOBAL";
			target->parameters.push_back(std::move(p));
		}
		else if (methodName == "add_constraint" && !args.empty())
		{
			TypeRef c = eval_type_ref(args[0], env);
			if (!c.is_empty())
				target->constraints.push_back(std::move(c));
		}
		else if ((methodName == "set_callback" || methodName == "set_handler" || methodName == "set_async_handler") && !args.empty())
		{
			bool isAsync = (methodName == "set_async_handler");
			if (!isAsync && method->getNumParams() >= 1)
			{
				std::string pt = method->getParamDecl(0)->getType().getAsString();
				if (pt.find("Async") != std::string::npos)
					isAsync = true;
			}
			if (isAsync)
				target->is_async = true;
			target->callback = eval_callback(args[0], env, isAsync);
		}
		else
		{
			apply_effects_method(*target, methodName, args, env);
		}

		return EvalValue::from_symbol(recvId);
	}

	EvalValue TuScanner::handle_symbol_ptr_method(const clang::CXXMemberCallExpr* call, EvalEnv& env)
	{
		const clang::CXXMethodDecl* method = call->getMethodDecl();
		if (!method)
			return EvalValue::unknown();

		EvalValue recv = eval_expr(call->getImplicitObjectArgument(), env);
		SymbolId recvId = recv.as_symbol_id();
		if (recvId == 0)
			return EvalValue::unknown();

		SymbolNode* target = m_db.get_symbol(recvId);
		if (!target)
			return EvalValue::unknown();

		const std::string name = method->getNameAsString();
		std::vector<const clang::Expr*> args(call->getArgs(), call->getArgs() + call->getNumArgs());

		if (name == "set_return_type" && !args.empty())
		{
			target->return_type = eval_type_ref(args[0], env);
		}
		else if (name == "set_is_async" && !args.empty())
		{
			target->is_async = eval_bool(args[0], env).value_or(true);
		}
		else if (name == "set_accesibility" && !args.empty())
		{
			target->accessibility = eval_accessibility(args[0], env);
		}
		else if (name == "set_linking" && !args.empty())
		{
			target->linking = eval_linking(args[0], env);
		}
		else if (name == "on_symbol_declared" && !args.empty() && target->is_root_namespace)
		{
			EvalValue symEv = eval_expr(args[0], env);
			if (SymbolId symId = symEv.as_symbol_id())
			{
				if (auto* declared = m_db.get_symbol(symId))
					declared->is_global = true;
			}
		}

		return EvalValue::unknown();
	}

	EvalValue TuScanner::handle_symbol_table_method(const clang::CXXMemberCallExpr* call, EvalEnv& env)
	{
		const clang::CXXMethodDecl* method = call->getMethodDecl();
		if (!method)
			return EvalValue::unknown();

		const std::string name = method->getNameAsString();
		std::vector<const clang::Expr*> args(call->getArgs(), call->getArgs() + call->getNumArgs());

		if (auto prim = primitive_name_from_getter(name))
			return EvalValue::from_type(TypeRef::make_primitive(*prim));

		if (name == "get_root_namespace")
			return EvalValue::from_symbol(m_db.root_namespace_id());

		if (name == "get_standard_type" && !args.empty())
		{
			std::string stdName = eval_enum_name(args[0], env);
			if (!stdName.empty())
				return EvalValue::from_type(TypeRef::make_standard(std::move(stdName)));
		}

		if ((name == "find_or_create_array_type" || name == "find_array_type") && !args.empty())
		{
			TypeRef elem = eval_type_ref(args[0], env);
			std::optional<std::uint64_t> sz;
			if (args.size() >= 2)
			{
				if (auto v = eval_int(args[1], env); v.has_value() && *v >= 0)
					sz = static_cast<std::uint64_t>(*v);
			}
			return EvalValue::from_type(TypeRef::make_array(std::move(elem), sz));
		}

		if ((name == "find_or_create_generic_type" || name == "find_generic_type") && args.size() >= 2)
		{
			TypeRef base = eval_type_ref(args[0], env);
			std::vector<TypeRef> targs;
			for (std::size_t i = 1; i < args.size(); ++i)
			{
				// Check if argument is an array / InitList / vector / span or direct StructSymbol*
				const clang::Expr* a = unwrap_expr(args[i]);
				if (const auto* ile = llvm::dyn_cast_or_null<clang::InitListExpr>(a))
				{
					for (const clang::Expr* elem : ile->inits())
						targs.push_back(eval_type_ref(elem, env));
				}
				else
				{
					targs.push_back(eval_type_ref(args[i], env));
				}
			}
			return EvalValue::from_type(TypeRef::make_generic(std::move(base), std::move(targs)));
		}

		if ((name == "find_or_create_nullable_type" || name == "find_nullable_type") && !args.empty())
		{
			return EvalValue::from_type(TypeRef::make_nullable(eval_type_ref(args[0], env)));
		}

		return EvalValue::unknown();
	}

	EvalValue TuScanner::handle_pragmatic_method(const clang::CXXMemberCallExpr* call, EvalEnv& env)
	{
		const clang::CXXMethodDecl* method = call->getMethodDecl();
		if (!method)
			return EvalValue::unknown();
		if (method->getNameAsString() == "declare_native_layout" && call->getNumArgs() >= 2)
		{
			EvalValue symEv = eval_expr(call->getArg(0), env);
			SymbolId symId = symEv.as_symbol_id();
			if (symId != 0)
			{
				if (auto* node = m_db.get_symbol(symId))
				{
					if (auto bytes = eval_int(call->getArg(1), env))
					{
						if (*bytes >= 0)
							node->opaque_bytes = static_cast<std::uint32_t>(*bytes);
					}
					else
					{
						EvalValue sizeEv = eval_expr(call->getArg(1), env);
						if (sizeEv.portable.param_index.has_value())
							node->opaque_bytes_param_index = sizeEv.portable.param_index;
					}
				}
			}
		}
		return EvalValue::unknown();
	}

	EvalValue TuScanner::handle_user_call(
		const clang::FunctionDecl* callee,
		const clang::Expr* implicitObj,
		const std::vector<const clang::Expr*>& argExprs,
		const EvalValue* lambdaObjVal,
		clang::SourceLocation callLoc,
		EvalEnv& env)
	{
		if (!callee)
			return EvalValue::unknown();

		// Evaluate arguments in caller environment first.
		std::vector<EvalValue> evaluatedArgs;
		evaluatedArgs.reserve(argExprs.size());
		for (const clang::Expr* argExpr : argExprs)
			evaluatedArgs.push_back(eval_expr(argExpr, env));

		// Check if body is available in current TU for inlining!
		const clang::FunctionDecl* defDecl = nullptr;
		const clang::Stmt* body = callee->getBody(defDecl);
		const clang::FunctionDecl* effectiveCallee = defDecl ? defDecl : callee;

		if (body && !is_in_system_header(effectiveCallee->getLocation()))
		{
			if (env.call_depth < 16 && m_activeStack.find(effectiveCallee) == m_activeStack.end())
			{
				EvalEnv calleeEnv;
				calleeEnv.branch_depth = env.branch_depth;
				calleeEnv.call_depth = env.call_depth + 1;
				calleeEnv.helper_mode = env.helper_mode;

				// Populate lambda captures if this is a lambda operator().
				if (lambdaObjVal)
				{
					calleeEnv.captures = lambdaObjVal->lambda_captures;
					if (lambdaObjVal->lambda_expr)
					{
						for (const clang::LambdaCapture& cap : lambdaObjVal->lambda_expr->captures())
						{
							if (cap.capturesVariable())
							{
								const auto* vd = cap.getCapturedVar();
								if (calleeEnv.captures.find(vd) == calleeEnv.captures.end())
								{
									auto it = env.locals.find(vd);
									if (it != env.locals.end())
										calleeEnv.captures[vd] = it->second.portable;
								}
							}
						}
					}
				}

				const unsigned paramCount = effectiveCallee->getNumParams();
				for (unsigned i = 0; i < paramCount; ++i)
				{
					const clang::ParmVarDecl* p = effectiveCallee->getParamDecl(i);
					if (i < evaluatedArgs.size())
					{
						calleeEnv.locals[p] = evaluatedArgs[i];
					}
					else if (p->hasDefaultArg())
					{
						calleeEnv.locals[p] = eval_expr(p->getDefaultArg(), calleeEnv);
					}
				}

				m_activeStack.insert(effectiveCallee);
				eval_stmt(body, calleeEnv);
				m_activeStack.erase(effectiveCallee);

				// Check if body ended with a return statement whose expression we can evaluate,
				// or if it's a getter/setter or builder helper returning a builder param.
				if (const auto* cs = llvm::dyn_cast<clang::CompoundStmt>(body))
				{
					if (!cs->body_empty())
					{
						if (const auto* ret = llvm::dyn_cast<clang::ReturnStmt>(cs->body_back()))
						{
							if (ret->getRetValue())
								return eval_expr(ret->getRetValue(), calleeEnv);
						}
					}
				}
				return EvalValue::unknown();
			}
		}

		// Callee body NOT in this TU -> check known getter/setter aliases or defer cross-TU helper call!
		const std::string helperKey = get_helper_key(callee);

		// Deferred helper call if any parameter or arg involves a SymbolBuilder or SyntaxSymbol*.
		bool hasSymbolArg = false;
		for (unsigned i = 0; i < callee->getNumParams(); ++i)
		{
			if (is_type_symbol_param_type(callee->getParamDecl(i)->getType()))
			{
				hasSymbolArg = true;
				break;
			}
		}

		if (hasSymbolArg)
		{
			// Check for direct setter alias first (e.g. set_window_flags_enum(e.get()))
			// (Usually set_* is inline in RaylibRegistry.impl.hpp, so handled by inlining above,
			//  but if not inline, still emit DeferredHelperCall.)
			DeferredHelperCall dcall;
			dcall.helper_key = helperKey;
			dcall.conditional = (env.branch_depth > 0);
			dcall.call_location = make_loc(callLoc);
			for (std::size_t i = 0; i < evaluatedArgs.size(); ++i)
			{
				PortableValue pv = evaluatedArgs[i].portable;
				// Also extract callback metadata for function pointer params
				if (i < argExprs.size() && i < callee->getNumParams())
				{
					std::string ptype = callee->getParamDecl(i)->getType().getAsString();
					if (ptype.find("FuncHandler") != std::string::npos)
					{
						bool isAsync = (ptype.find("Async") != std::string::npos);
						pv = PortableValue::make_callback(eval_callback(argExprs[i], env, isAsync));
					}
				}
				dcall.args.push_back(std::move(pv));
			}
			m_db.record_deferred_call(std::move(dcall));
		}

		// If return type is a SymbolPtr or Enum/Struct ptr, return SlotRef keyed by helperKey
		// so Phase 2 can resolve cross-TU getters!
		if (is_syntax_symbol_ptr(callee->getReturnType()))
			return EvalValue::from_slot(helperKey);

		(void)implicitObj;
		return EvalValue::unknown();
	}

	EvalValue TuScanner::eval_lvalue_or_assign(const clang::Expr* lhs, const clang::Expr* rhs, EvalEnv& env)
	{
		EvalValue rhsVal = eval_expr(rhs, env);
		lhs = unwrap_expr(lhs);
		if (!lhs)
			return rhsVal;

		if (const auto* dre = llvm::dyn_cast<clang::DeclRefExpr>(lhs))
		{
			if (const auto* vd = llvm::dyn_cast<clang::VarDecl>(dre->getDecl()))
			{
				if (vd->hasGlobalStorage())
					m_db.record_slot_write(get_canonical_decl_key(vd), rhsVal.portable);
				else
					env.locals[vd] = rhsVal;
			}
		}
		else if (const auto* me = llvm::dyn_cast<clang::MemberExpr>(lhs))
		{
			if (const auto* fd = llvm::dyn_cast<clang::FieldDecl>(me->getMemberDecl()))
				m_db.record_slot_write(get_canonical_decl_key(fd), rhsVal.portable);
			else if (const auto* vd = llvm::dyn_cast<clang::VarDecl>(me->getMemberDecl()))
				m_db.record_slot_write(get_canonical_decl_key(vd), rhsVal.portable);
		}
		return rhsVal;
	}

	EvalValue TuScanner::eval_expr(const clang::Expr* expr, EvalEnv& env)
	{
		if (!expr)
			return EvalValue::unknown();

		expr = expr->IgnoreParens();

		if (const auto* ewc = llvm::dyn_cast<clang::ExprWithCleanups>(expr))
			return eval_expr(ewc->getSubExpr(), env);
		if (const auto* mte = llvm::dyn_cast<clang::MaterializeTemporaryExpr>(expr))
			return eval_expr(mte->getSubExpr(), env);
		if (const auto* bte = llvm::dyn_cast<clang::CXXBindTemporaryExpr>(expr))
			return eval_expr(bte->getSubExpr(), env);
		if (const auto* ce = llvm::dyn_cast<clang::ConstantExpr>(expr))
			return eval_expr(ce->getSubExpr(), env);
		if (const auto* dae = llvm::dyn_cast<clang::CXXDefaultArgExpr>(expr))
			return eval_expr(dae->getExpr(), env);
		if (const auto* snttp = llvm::dyn_cast<clang::SubstNonTypeTemplateParmExpr>(expr))
			return eval_expr(snttp->getReplacement(), env);
		if (const auto* fce = llvm::dyn_cast<clang::CXXFunctionalCastExpr>(expr))
			return eval_expr(fce->getSubExpr(), env);
		if (const auto* ice = llvm::dyn_cast<clang::ImplicitCastExpr>(expr))
			return eval_expr(ice->getSubExpr(), env);
		if (const auto* cce = llvm::dyn_cast<clang::CStyleCastExpr>(expr))
			return eval_expr(cce->getSubExpr(), env);
		if (const auto* sce = llvm::dyn_cast<clang::CXXStaticCastExpr>(expr))
			return eval_expr(sce->getSubExpr(), env);

		if (const auto* sl = llvm::dyn_cast<clang::StringLiteral>(expr))
			return EvalValue::from_string(decode_clang_string_literal(sl));

		if (const auto* bl = llvm::dyn_cast<clang::CXXBoolLiteralExpr>(expr))
			return EvalValue::from_bool(bl->getValue());

		if (const auto* il = llvm::dyn_cast<clang::IntegerLiteral>(expr))
			return EvalValue::from_int(il->getValue().getSExtValue());

		if (const auto* uette = llvm::dyn_cast<clang::UnaryExprOrTypeTraitExpr>(expr))
		{
			if (!uette->isTypeDependent() && !uette->isValueDependent())
			{
				clang::Expr::EvalResult res;
				if (uette->EvaluateAsInt(res, m_ctx))
					return EvalValue::from_int(res.Val.getInt().getExtValue());
			}
		}

		if (const auto* le = llvm::dyn_cast<clang::LambdaExpr>(expr))
		{
			EvalValue ev;
			ev.lambda_expr = le;
			for (const clang::LambdaCapture& cap : le->captures())
			{
				if (cap.capturesVariable())
				{
					const auto* vd = cap.getCapturedVar();
					auto it = env.locals.find(vd);
					if (it != env.locals.end())
						ev.lambda_captures[vd] = it->second.portable;
				}
			}
			return ev;
		}

		if (const auto* dre = llvm::dyn_cast<clang::DeclRefExpr>(expr))
		{
			const clang::ValueDecl* vd = dre->getDecl();
			if (auto it = env.locals.find(vd); it != env.locals.end())
				return it->second;
			if (auto it = env.captures.find(vd); it != env.captures.end())
				return EvalValue::from_portable(it->second);
			if (const auto* var = llvm::dyn_cast<clang::VarDecl>(vd))
			{
				if (var->hasGlobalStorage() && is_syntax_symbol_ptr(var->getType()))
					return EvalValue::from_slot(get_canonical_decl_key(var));
			}
			if (const auto* ecd = llvm::dyn_cast<clang::EnumConstantDecl>(vd))
				return EvalValue::from_int(ecd->getInitVal().getExtValue());
			return EvalValue::unknown();
		}

		if (const auto* me = llvm::dyn_cast<clang::MemberExpr>(expr))
		{
			if (const auto* fd = llvm::dyn_cast<clang::FieldDecl>(me->getMemberDecl()))
			{
				if (is_syntax_symbol_ptr(fd->getType()))
					return EvalValue::from_slot(get_canonical_decl_key(fd));
			}
			if (const auto* vd = llvm::dyn_cast<clang::VarDecl>(me->getMemberDecl()))
			{
				if (is_syntax_symbol_ptr(vd->getType()))
					return EvalValue::from_slot(get_canonical_decl_key(vd));
			}
			eval_expr(me->getBase(), env);
			return EvalValue::unknown();
		}

		if (const auto* ctor = llvm::dyn_cast<clang::CXXConstructExpr>(expr))
		{
			if (get_symbol_builder_kind(ctor->getType()).has_value())
				return handle_builder_construct(ctor, env);

			// Single-arg wrapper types like std::wstring_view(L"...") or std::wstring(L"...")
			std::string typeName = ctor->getType().getAsString();
			if (ctor->getNumArgs() >= 1 &&
				(typeName.find("string_view") != std::string::npos || typeName.find("basic_string") != std::string::npos))
			{
				if (auto s = eval_string(ctor->getArg(0), env))
					return EvalValue::from_string(*s);
			}

			for (const clang::Expr* a : ctor->arguments())
				eval_expr(a, env);
			return EvalValue::unknown();
		}

		if (const auto* mcall = llvm::dyn_cast<clang::CXXMemberCallExpr>(expr))
		{
			const clang::CXXMethodDecl* md = mcall->getMethodDecl();
			if (md)
			{
				const clang::CXXRecordDecl* parentRec = md->getParent();
				if (parentRec)
				{
					std::string recName = parentRec->getQualifiedNameAsString();
					if (recName == "shard::SymbolBuilder" || recName == "shard::SymbolBuilderBase")
						return handle_builder_method(mcall, env);

					if (is_shard_symbol_class_name(parentRec->getName()) && recName.rfind("shard::", 0) == 0)
						return handle_symbol_ptr_method(mcall, env);

					if (recName == "shard::SymbolTable")
						return handle_symbol_table_method(mcall, env);

					if (recName == "shard::PragmaticModel")
						return handle_pragmatic_method(mcall, env);

					// Generic lambda operator()<...>() called explicitly via CXXMemberCallExpr
					if (parentRec->isLambda() && md->getOverloadedOperator() == clang::OO_Call)
					{
						EvalValue objVal = eval_expr(mcall->getImplicitObjectArgument(), env);
						std::vector<const clang::Expr*> args(mcall->getArgs(), mcall->getArgs() + mcall->getNumArgs());
						return handle_user_call(md, mcall->getImplicitObjectArgument(), args, &objVal, mcall->getBeginLoc(), env);
					}
				}

				std::vector<const clang::Expr*> args(mcall->getArgs(), mcall->getArgs() + mcall->getNumArgs());
				return handle_user_call(md, mcall->getImplicitObjectArgument(), args, nullptr, mcall->getBeginLoc(), env);
			}
			return EvalValue::unknown();
		}

		if (const auto* ocall = llvm::dyn_cast<clang::CXXOperatorCallExpr>(expr))
		{
			const clang::FunctionDecl* callee = ocall->getDirectCallee();
			// Check operator=
			if (ocall->getOperator() == clang::OO_Equal && ocall->getNumArgs() >= 2)
			{
				// Check if SymbolBuilder move assignment or field assignment
				return eval_lvalue_or_assign(ocall->getArg(0), ocall->getArg(1), env);
			}
			// Lambda invocation operator()
			if (ocall->getOperator() == clang::OO_Call && ocall->getNumArgs() >= 1)
			{
				EvalValue objVal = eval_expr(ocall->getArg(0), env);
				if (callee && objVal.lambda_expr)
				{
					std::vector<const clang::Expr*> args;
					for (unsigned i = 1; i < ocall->getNumArgs(); ++i)
						args.push_back(ocall->getArg(i));
					return handle_user_call(callee, ocall->getArg(0), args, &objVal, ocall->getBeginLoc(), env);
				}
			}
			if (callee)
			{
				std::vector<const clang::Expr*> args(ocall->getArgs(), ocall->getArgs() + ocall->getNumArgs());
				return handle_user_call(callee, nullptr, args, nullptr, ocall->getBeginLoc(), env);
			}
			return EvalValue::unknown();
		}

		if (const auto* call = llvm::dyn_cast<clang::CallExpr>(expr))
		{
			const clang::FunctionDecl* callee = call->getDirectCallee();
			if (callee)
			{
				std::vector<const clang::Expr*> args(call->getArgs(), call->getArgs() + call->getNumArgs());
				return handle_user_call(callee, nullptr, args, nullptr, call->getBeginLoc(), env);
			}
			// Fallback: evaluate callee and arguments so nested builder calls aren't missed.
			eval_expr(call->getCallee(), env);
			for (const clang::Expr* a : call->arguments())
				eval_expr(a, env);
			return EvalValue::unknown();
		}

		if (const auto* bin = llvm::dyn_cast<clang::BinaryOperator>(expr))
		{
			if (bin->getOpcode() == clang::BO_Assign)
				return eval_lvalue_or_assign(bin->getLHS(), bin->getRHS(), env);

			eval_expr(bin->getLHS(), env);
			eval_expr(bin->getRHS(), env);
			return EvalValue::unknown();
		}

		if (const auto* cond = llvm::dyn_cast<clang::ConditionalOperator>(expr))
		{
			if (auto staticCond = eval_bool(cond->getCond(), env))
			{
				return eval_expr(*staticCond ? cond->getTrueExpr() : cond->getFalseExpr(), env);
			}
			++env.branch_depth;
			eval_expr(cond->getTrueExpr(), env);
			eval_expr(cond->getFalseExpr(), env);
			--env.branch_depth;
			return EvalValue::unknown();
		}

		if (const auto* uo = llvm::dyn_cast<clang::UnaryOperator>(expr))
			return eval_expr(uo->getSubExpr(), env);

		// Generic traversal for remaining expressions (e.g. InitListExpr, ArraySubscriptExpr, etc.)
		for (const clang::Stmt* child : expr->children())
		{
			if (const auto* childExpr = llvm::dyn_cast_or_null<clang::Expr>(child))
				eval_expr(childExpr, env);
		}
		return EvalValue::unknown();
	}

	void TuScanner::eval_stmt(const clang::Stmt* stmt, EvalEnv& env)
	{
		if (!stmt)
			return;

		if (const auto* expr = llvm::dyn_cast<clang::Expr>(stmt))
		{
			eval_expr(expr, env);
			return;
		}

		if (const auto* cs = llvm::dyn_cast<clang::CompoundStmt>(stmt))
		{
			for (const clang::Stmt* s : cs->body())
				eval_stmt(s, env);
			return;
		}

		if (const auto* ds = llvm::dyn_cast<clang::DeclStmt>(stmt))
		{
			for (const clang::Decl* d : ds->decls())
			{
				if (const auto* vd = llvm::dyn_cast<clang::VarDecl>(d))
				{
					if (vd->hasInit())
						env.locals[vd] = eval_expr(vd->getInit(), env);
				}
			}
			return;
		}

		if (const auto* ifs = llvm::dyn_cast<clang::IfStmt>(stmt))
		{
			if (ifs->getInit())
				eval_stmt(ifs->getInit(), env);
			if (ifs->getConditionVariableDeclStmt())
				eval_stmt(ifs->getConditionVariableDeclStmt(), env);

			if (ifs->isConstexpr())
			{
				if (auto b = eval_bool(ifs->getCond(), env))
				{
					eval_stmt(*b ? ifs->getThen() : ifs->getElse(), env);
					return;
				}
			}
			else if (auto b = eval_bool(ifs->getCond(), env))
			{
				eval_stmt(*b ? ifs->getThen() : ifs->getElse(), env);
				return;
			}

			++env.branch_depth;
			eval_stmt(ifs->getThen(), env);
			if (ifs->getElse())
				eval_stmt(ifs->getElse(), env);
			--env.branch_depth;
			return;
		}

		if (const auto* sw = llvm::dyn_cast<clang::SwitchStmt>(stmt))
		{
			if (sw->getInit())
				eval_stmt(sw->getInit(), env);
			if (sw->getConditionVariableDeclStmt())
				eval_stmt(sw->getConditionVariableDeclStmt(), env);
			eval_expr(sw->getCond(), env);
			++env.branch_depth;
			eval_stmt(sw->getBody(), env);
			--env.branch_depth;
			return;
		}

		if (const auto* rs = llvm::dyn_cast<clang::ReturnStmt>(stmt))
		{
			if (rs->getRetValue())
				eval_expr(rs->getRetValue(), env);
			return;
		}

		if (const auto* fs = llvm::dyn_cast<clang::ForStmt>(stmt))
		{
			if (fs->getInit())
				eval_stmt(fs->getInit(), env);
			if (fs->getCond())
				eval_expr(fs->getCond(), env);
			++env.branch_depth;
			eval_stmt(fs->getBody(), env);
			--env.branch_depth;
			return;
		}

		if (const auto* frs = llvm::dyn_cast<clang::CXXForRangeStmt>(stmt))
		{
			if (frs->getInit())
				eval_stmt(frs->getInit(), env);
			++env.branch_depth;
			eval_stmt(frs->getBody(), env);
			--env.branch_depth;
			return;
		}

		if (const auto* ws = llvm::dyn_cast<clang::WhileStmt>(stmt))
		{
			if (ws->getCond())
				eval_expr(ws->getCond(), env);
			++env.branch_depth;
			eval_stmt(ws->getBody(), env);
			--env.branch_depth;
			return;
		}

		if (const auto* dws = llvm::dyn_cast<clang::DoStmt>(stmt))
		{
			++env.branch_depth;
			eval_stmt(dws->getBody(), env);
			--env.branch_depth;
			if (dws->getCond())
				eval_expr(dws->getCond(), env);
			return;
		}

		for (const clang::Stmt* child : stmt->children())
			eval_stmt(child, env);
	}

	class SymscanConsumer : public clang::ASTConsumer
	{
	public:
		SymscanConsumer(
			SymbolDatabase& db,
			std::set<std::string>& visitedNonHelperFuncs,
			const std::vector<std::string>& sourcePrefixes)
			: m_db(db)
			, m_visitedNonHelperFuncs(visitedNonHelperFuncs)
			, m_sourcePrefixes(sourcePrefixes)
		{
		}

		void HandleTranslationUnit(clang::ASTContext& ctx) override
		{
			TuScanner scanner(ctx, m_db, m_visitedNonHelperFuncs, m_sourcePrefixes);
			scanner.scan_translation_unit();
		}

	private:
		SymbolDatabase& m_db;
		std::set<std::string>& m_visitedNonHelperFuncs;
		const std::vector<std::string>& m_sourcePrefixes;
	};

	std::unique_ptr<clang::ASTConsumer> make_symscan_consumer(
		SymbolDatabase& db,
		std::set<std::string>& visitedNonHelperFuncs,
		const std::vector<std::string>& sourcePrefixes)
	{
		return std::make_unique<SymscanConsumer>(db, visitedNonHelperFuncs, sourcePrefixes);
	}
}
