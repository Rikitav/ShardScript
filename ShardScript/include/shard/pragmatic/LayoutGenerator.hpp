#pragma once
#include <shard/Definitions.hpp>

#include <shard/semantic/SemanticVisitor.hpp>

#include <shard/parsing/SyntaxTree.hpp>
#include <shard/parsing/nodes/expressions/LambdaExpressionSyntax.hpp>
#include <shard/parsing/nodes/members/AccessorDeclarationSyntax.hpp>
#include <shard/parsing/nodes/members/ConstructorDeclarationSyntax.hpp>
#include <shard/parsing/nodes/members/FunctionDeclarationSyntax.hpp>
#include <shard/parsing/nodes/members/OperatorDeclarationSyntax.hpp>
#include <shard/parsing/nodes/members/StructDeclarationSyntax.hpp>

#include <shard/pragmatic/PragmaticModel.hpp>

#include <shard/semantic/SemanticModel.hpp>
#include <shard/semantic/symbols/MethodSymbol.hpp>

#include <memory_resource>

namespace shard
{
	/// <summary>
	/// The frame layout pass: consumes the placement verdicts and produces one FrameLayout per
	/// analyzed body. It is the first real consumer of type shapes, and so triggers their lazy
	/// size evaluation.
	/// </summary>
	class SHARD_API LayoutGenerator final : public SemanticVisitor
	{
		// ---- fields ------------------------------------------------------------

		PragmaticModel& m_pragmatic;

		// ---- methods -----------------------------------------------------------

		void build_frame(MethodSymbol* method);

	public:
		// ---- ctors -------------------------------------------------------------

		LayoutGenerator(SemanticModel& model, PragmaticModel& pragmatic, DiagnosticsContext& diagnostics);

		LayoutGenerator(const LayoutGenerator& other) = delete;
		LayoutGenerator& operator=(const LayoutGenerator& other) = delete;

		// ---- methods -----------------------------------------------------------

		void analyze(SyntaxTree& tree);

	protected:
		// ---- methods -----------------------------------------------------------

		void visit_function_declaration(const FunctionDeclarationSyntax* node) override;
		void visit_operator_declaration(const OperatorDeclarationSyntax* node) override;
		void visit_constructor_declaration(const ConstructorDeclarationSyntax* node) override;
		void visit_lambda_expression(const LambdaExpressionSyntax* node) override;
		void visit_accessor_declaration(const AccessorDeclarationSyntax* node) override;
		void visit_struct_declaration(const StructDeclarationSyntax* node) override;
	};
}