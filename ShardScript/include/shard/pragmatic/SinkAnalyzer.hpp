#pragma once
#include <shard/Definitions.hpp>

#include <shard/parsing/nodes/BlockSyntax.hpp>
#include <shard/parsing/nodes/lists/ArgumentsListSyntax.hpp>

#include <shard/pragmatic/PragmaticModel.hpp>
#include <shard/pragmatic/SinkSet.hpp>
#include <shard/pragmatic/SinkSummary.hpp>

#include <shard/ReferenceContract.hpp>
#include <shard/semantic/SemanticModel.hpp>
#include <shard/semantic/SemanticVisitor.hpp>
#include <shard/semantic/symbols/MethodSymbol.hpp>

#include <gmt/Containers.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace shard
{
	// Infers the retention summary of every method body.
	//
	// The state is a sink set per value, not an escape level: a store adds an
	// edge from the value to its container, a call substitutes the callee's
	// summary, and a fixpoint propagates. Anything the pass does not understand
	// is seeded with TOP, so a missed construct loses stack placement but never
	// safety.
	class SHARD_API SinkAnalyzer final : public SemanticVisitor
	{
		struct Graph
		{
			MethodSymbol* method = nullptr;
			const ExpressionSyntax* closureSite = nullptr;
			bool instance = false;
			bool async = false;
			bool bodyless = false;
			std::int32_t receiver = -1;

			gmt::vector<SinkSet> sinks;
			gmt::vector<bool> topSeeds;

			// container -> values that inherit its sinks (a retention edge)
			gmt::vector<gmt::vector<std::int32_t>> baseDependents;
			gmt::vector<gmt::vector<std::int32_t>> dependents;

			gmt::unordered_map<SyntaxSymbol*, std::int32_t> symbols;
			gmt::unordered_map<const ExpressionSyntax*, std::int32_t> sites;
			gmt::unordered_map<SyntaxSymbol*, SinkSet> origins;

			// the values the result may alias: THIS, PARAMETER(j), TOP, or none
			SinkSet returnAliases;
		};

		struct CallSite
		{
			Graph* graph = nullptr;
			MethodSymbol* callee = nullptr;
			std::int32_t receiver = -1;
			std::int32_t result = -1;
			gmt::vector<std::int32_t> arguments;
			bool extension = false;
		};

		// one value of an enclosing frame, reachable by symbol while a closure runs
		struct ValueNode
		{
			Graph* graph = nullptr;
			std::int32_t node = -1;
		};

		PragmaticModel& m_pragmatic;
		gmt::vector<gmt::unique_ptr<Graph>> m_graphs;
		gmt::unordered_map<SyntaxSymbol*, ValueNode> m_valueNodes;
		gmt::vector<Graph*> m_frames;
		gmt::vector<CallSite> m_callSites;

		Graph* current_graph();
		bool in_frame() const;

		void enter_method(MethodSymbol* method, const ExpressionSyntax* closureSite);
		void enter_declaration(MethodSymbol* method, const BlockSyntax* body);
		void leave_method();

		static std::int32_t add_node(Graph& graph);
		static void retain(Graph& graph, std::int32_t value, std::int32_t container);
		static void alias(Graph& graph, std::int32_t left, std::int32_t right);
		static void mark_top(Graph& graph, std::int32_t node);

		std::int32_t declare_symbol(SyntaxSymbol* symbol);
		std::int32_t node_for_symbol(SyntaxSymbol* symbol);
		std::int32_t node_for_site(const ExpressionSyntax* site);
		std::int32_t node_for_expression(const ExpressionSyntax* expression);
		std::int32_t node_for_container(Graph& graph, const ExpressionSyntax* expression);
		std::optional<std::int32_t> root_node(const ExpressionSyntax* expression);

		void set_origin(SyntaxSymbol* symbol, const SinkSet& origin);
		SinkSet origin_of(const ExpressionSyntax* expression);
		std::optional<std::uint32_t> parameter_index(const SyntaxSymbol* symbol) const;

		SyntaxSymbol* symbol_of(const SyntaxNode* node);
		bool is_reference_shaped(const ExpressionSyntax* expression);

		void record_binding(SyntaxSymbol* symbol, const ExpressionSyntax* value);
		void record_store(const ExpressionSyntax* target, const ExpressionSyntax* value);
		void record_call(const InvokationExpressionSyntax* node);
		void record_construction(const ObjectExpressionSyntax* node);
		void record_invocation(MethodSymbol* callee, std::int32_t receiverNode, const ArgumentsListSyntax* arguments,
			bool extension, std::int32_t result);
		void record_native_invocation(const MethodSymbol* callee, std::int32_t receiverNode,
			const gmt::vector<std::int32_t>& argumentNodes, bool extension, std::int32_t result);
		void record_return(const ExpressionSyntax* expression);
		void mark_top_expression(const ExpressionSyntax* expression);

		void apply_call_site(const CallSite& site, const gmt::unordered_map<MethodSymbol*, SinkSummary>& summaries);
		static void propagate(Graph& graph);
		static void reset_graph(Graph& graph);
		static bool same_summary(const SinkSummary& left, const SinkSummary& right);
		void solve();
		SinkSummary derive_summary(const Graph& graph) const;

	public:
		SinkAnalyzer(SemanticModel& model, PragmaticModel& pragmatic, DiagnosticsContext& diagnostics);
		~SinkAnalyzer() override;

		void analyze(SyntaxTree& tree);

	protected:
		void visit_function_declaration(const FunctionDeclarationSyntax* node) override;
		void visit_operator_declaration(const OperatorDeclarationSyntax* node) override;
		void visit_constructor_declaration(const ConstructorDeclarationSyntax* node) override;
		void visit_accessor_declaration(const AccessorDeclarationSyntax* node) override;
		void visit_lambda_expression(const LambdaExpressionSyntax* node) override;

		void visit_variable_statement(const VariableStatementSyntax* node) override;
		void visit_binary_expression(const BinaryExpressionSyntax* node) override;
		void visit_invokation_expression(const InvokationExpressionSyntax* node) override;
		void visit_object_creation_expression(const ObjectExpressionSyntax* node) override;
		void visit_return_statement(const ReturnStatementSyntax* node) override;
		void visit_throw_statement(const ThrowStatementSyntax* node) override;
	};
}