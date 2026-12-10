#pragma once

#include "SymbolModel.hpp"

#include "clang/AST/ASTConsumer.h"
#include "clang/AST/ASTContext.h"
#include "clang/AST/DeclCXX.h"
#include "clang/AST/Expr.h"
#include "clang/AST/ExprCXX.h"
#include "clang/AST/Stmt.h"

#include <memory>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace symscan
{
	struct EvalValue
	{
		PortableValue portable;
		const clang::LambdaExpr* lambda_expr = nullptr;
		std::unordered_map<const clang::ValueDecl*, PortableValue> lambda_captures;

		static EvalValue unknown() { return EvalValue{}; }
		static EvalValue from_portable(PortableValue pv)
		{
			EvalValue ev;
			ev.portable = std::move(pv);
			return ev;
		}
		static EvalValue from_symbol(SymbolId id)
		{
			return from_portable(PortableValue::make_symbol(id));
		}
		static EvalValue from_type(TypeRef tr)
		{
			return from_portable(PortableValue::make_type(std::move(tr)));
		}
		static EvalValue from_slot(std::string slotKey)
		{
			return from_portable(PortableValue::make_slot(std::move(slotKey)));
		}
		static EvalValue from_string(std::string s)
		{
			return from_portable(PortableValue::make_string(std::move(s)));
		}
		static EvalValue from_int(std::int64_t i)
		{
			return from_portable(PortableValue::make_int(i));
		}
		static EvalValue from_bool(bool b)
		{
			return from_portable(PortableValue::make_bool(b));
		}
		static EvalValue from_callback(CallbackInfo cb)
		{
			return from_portable(PortableValue::make_callback(std::move(cb)));
		}

		SymbolId as_symbol_id() const
		{
			if (portable.kind == PortableValue::Kind::SymbolRef)
				return portable.symbol_id;
			if (portable.kind == PortableValue::Kind::TypeRefVal && portable.type_ref.kind == TypeRef::Kind::Symbol)
				return portable.type_ref.symbol_id;
			return 0;
		}
	};

	struct EvalEnv
	{
		std::unordered_map<const clang::ValueDecl*, EvalValue> locals;
		std::unordered_map<const clang::ValueDecl*, PortableValue> captures;
		int branch_depth = 0;
		int call_depth = 0;
		bool helper_mode = false;
	};

	class TuScanner
	{
	public:
		TuScanner(
			clang::ASTContext& ctx,
			SymbolDatabase& db,
			std::set<std::string>& visitedNonHelperFuncs,
			const std::vector<std::string>& sourcePrefixes);

		void scan_translation_unit();

	private:
		clang::ASTContext& m_ctx;
		clang::SourceManager& m_sm;
		SymbolDatabase& m_db;
		std::set<std::string>& m_visitedNonHelperFuncs;
		const std::vector<std::string>& m_sourcePrefixes;
		std::set<const clang::FunctionDecl*> m_activeStack;

		// Filtering & source location utilities
		bool is_in_system_header(clang::SourceLocation loc) const;
		bool matches_source_prefix(const std::string& path) const;
		SourceLocInfo make_loc(clang::SourceLocation loc) const;
		std::string get_source_text(const clang::Stmt* stmt) const;
		std::string get_canonical_decl_key(const clang::NamedDecl* decl) const;
		std::string get_helper_key(const clang::FunctionDecl* fn) const;

		// Type/decl classification
		std::optional<SymbolKind> get_symbol_builder_kind(clang::QualType qt) const;
		bool is_syntax_symbol_ptr(clang::QualType qt) const;
		bool is_helper_candidate(const clang::FunctionDecl* fn) const;
		bool is_type_symbol_param_type(clang::QualType qt) const;

		// Function visiting & trivial getter/setter detection
		void visit_decl(const clang::Decl* d);
		void scan_function_decl(const clang::FunctionDecl* fn);
		void detect_trivial_accessor(const clang::FunctionDecl* fn);

		// Statement & expression evaluation
		void eval_stmt(const clang::Stmt* stmt, EvalEnv& env);
		EvalValue eval_expr(const clang::Expr* expr, EvalEnv& env);
		EvalValue eval_lvalue_or_assign(const clang::Expr* lhs, const clang::Expr* rhs, EvalEnv& env);

		// Specialized evaluators
		const clang::Expr* unwrap_expr(const clang::Expr* expr) const;
		std::optional<std::string> eval_string(const clang::Expr* expr, EvalEnv& env);
		std::optional<std::int64_t> eval_int(const clang::Expr* expr, EvalEnv& env);
		std::optional<bool> eval_bool(const clang::Expr* expr, EvalEnv& env);
		std::string eval_enum_name(const clang::Expr* expr, EvalEnv& env);
		std::string eval_accessibility(const clang::Expr* expr, EvalEnv& env);
		std::string eval_linking(const clang::Expr* expr, EvalEnv& env);
		std::string eval_escape_contract(const clang::Expr* expr, EvalEnv& env);
		std::string eval_token_name(const clang::Expr* expr, EvalEnv& env);
		TypeRef eval_type_ref(const clang::Expr* expr, EvalEnv& env);
		CallbackInfo eval_callback(const clang::Expr* expr, EvalEnv& env, bool isAsync = false);

		// SymbolBuilder / SymbolTable / SyntaxSymbol handlers
		EvalValue handle_builder_construct(const clang::CXXConstructExpr* ctorExpr, EvalEnv& env);
		EvalValue handle_builder_method(const clang::CXXMemberCallExpr* call, EvalEnv& env);
		EvalValue handle_symbol_ptr_method(const clang::CXXMemberCallExpr* call, EvalEnv& env);
		EvalValue handle_symbol_table_method(const clang::CXXMemberCallExpr* call, EvalEnv& env);
		EvalValue handle_pragmatic_method(const clang::CXXMemberCallExpr* call, EvalEnv& env);
		EvalValue handle_user_call(
			const clang::FunctionDecl* callee,
			const clang::Expr* implicitObj,
			const std::vector<const clang::Expr*>& argExprs,
			const EvalValue* lambdaObjVal,
			clang::SourceLocation callLoc,
			EvalEnv& env);

		SymbolId create_member_under(
			SymbolId parentId,
			SymbolKind kind,
			std::string name,
			clang::SourceLocation loc,
			const EvalEnv& env);

		void apply_effects_method(
			SymbolNode& target,
			const std::string& methodName,
			const std::vector<const clang::Expr*>& args,
			EvalEnv& env);
	};

	std::unique_ptr<clang::ASTConsumer> make_symscan_consumer(
		SymbolDatabase& db,
		std::set<std::string>& visitedNonHelperFuncs,
		const std::vector<std::string>& sourcePrefixes);
}
