#pragma once
#include <shard/Definitions.hpp>

#include <shard/ReferenceContract.hpp>

#include <shard/parsing/nodes/lists/ArgumentsListSyntax.hpp>

#include <shard/pragmatic/PlacementVerdict.hpp>
#include <shard/pragmatic/PragmaticModel.hpp>
#include <shard/pragmatic/SinkSummary.hpp>

#include <shard/semantic/SemanticModel.hpp>
#include <shard/semantic/SemanticVisitor.hpp>
#include <shard/semantic/symbols/ParameterSymbol.hpp>

#include <gmt/Containers.hpp>

#include <cstddef>
#include <cstdint>
#include <span>

namespace shard
{
	/// <summary>
	/// Placement on a monotone lattice, computed inside one body:
	/// UNKNOWN (0) &lt; LOCAL_STACK (1) &lt; NRVO_BUFFER (2) &lt; HEAP (3).
	/// <para>A local or an allocation site only ever moves up, so one push onto a work list per step
	/// reaches the fixed point. The lattice is driven by sink analysis: SinkAnalyzer infers how far
	/// a callee retains each receiver, parameter and result, and a call site substitutes the actual
	/// values and raises the ones that reach a sink. Native registrations supply the same shape as
	/// metadata, since they have no body to analyze.</para>
	/// </summary>
	class SHARD_API PlacementAnalyzer final : public SemanticVisitor
	{
	public:
		enum class State : std::uint8_t
		{
			UNKNOWN = 0,
			LOCAL_STACK = 1,
			NRVO_BUFFER = 2,
			HEAP = 3
		};

	private:
		/// <summary>
		/// One node of the lattice. Locals and allocation sites share the storage so an alias group
		/// can hold either end.
		/// </summary>
		struct Node
		{
			State state = State::UNKNOWN;
			StructSymbol* type = nullptr;
			std::int32_t group = -1;
		};

		/// <summary>
		/// One capture of a closure box.
		/// </summary>
		struct CaptureEdge
		{
			const ExpressionSyntax* closureSite = nullptr;
			SyntaxSymbol* captured = nullptr;
		};

		/// <summary>
		/// One analyzed body: its locals, its allocation sites, and the union-find groups and work
		/// lists the fixed point runs on.
		/// </summary>
		struct Frame
		{
			MethodSymbol* method = nullptr;
			const ExpressionSyntax* closureSite = nullptr;

			/// <summary>
			/// Declaration order, which is what the frame layout follows.
			/// </summary>
			gmt::vector<SyntaxSymbol*> orderedLocals;
			gmt::unordered_map<SyntaxSymbol*, Node> locals;
			gmt::unordered_map<const ExpressionSyntax*, Node> sites;

			/// <summary>Union-find over the groups of this frame.</summary>
			gmt::vector<std::int32_t> parents;

			/// <summary>
			/// The captures a closure box holds; the edge raises them when the box itself is raised.
			/// </summary>
			gmt::vector<CaptureEdge> captures;

			gmt::vector<SyntaxSymbol*> localWork;
			gmt::vector<const ExpressionSyntax*> siteWork;
		};

		/// <summary>
		/// The geometry of one call site as the sink rules read it: the receiver is evaluated apart
		/// from the argument list, and only an extension call consumes it as parameter zero.
		/// </summary>
		struct CallSite
		{
			MethodSymbol* callee = nullptr;
			const ArgumentsListSyntax* arguments = nullptr;
			const gmt::vector<ParameterSymbol*>* parameters = nullptr;
			SinkSummary summary;
			std::size_t explicitArguments = 0;
			std::size_t offset = 0;
			bool managed = false;
			bool summarised = false;
			bool receiverIsFrameResident = false;
		};

		PragmaticModel& m_pragmatic;

		gmt::vector<Frame> m_frames;

		void enter_frame(MethodSymbol* method, const ExpressionSyntax* closureSite);
		void leave_frame();
		Frame* current_frame();
		bool in_frame() const;

		std::int32_t make_group(Frame& frame);
		std::int32_t find_group(Frame& frame, std::int32_t group);
		void join_groups(Frame& frame, std::int32_t left, std::int32_t right);
		bool needs_raise(Frame& frame, const Node& node, std::int32_t group, State state);

		void declare_local(SyntaxSymbol* symbol);
		Node* node_of(SyntaxSymbol* symbol);
		Node* site_node(const ExpressionSyntax* site);

		void register_site(const ExpressionSyntax* site);
		void raise_local(SyntaxSymbol* symbol, State state);
		void raise_site(const ExpressionSyntax* site, State state);
		void raise_group(Frame& frame, std::int32_t group, State state);
		void raise_expression(const ExpressionSyntax* expression, State state, bool includeReceivers);
		void raise_arguments(const ArgumentsListSyntax* arguments, State state);

		void collect_expression_nodes(const ExpressionSyntax* expression, bool includeReceivers,
			gmt::vector<SyntaxSymbol*>& locals, gmt::vector<const ExpressionSyntax*>& sites);

		void join(SyntaxSymbol* target, SyntaxSymbol* source);
		void join_site_local(const ExpressionSyntax* site, SyntaxSymbol* local);
		void record_return(const ExpressionSyntax* expression);

		CallSite call_site_of(const InvokationExpressionSyntax* node, MethodSymbol* callee);
		void analyze_calls(const InvokationExpressionSyntax* node);
		void analyze_construction(const ObjectExpressionSyntax* node, MethodSymbol* constructor);

		EscapeContract native_parameter_contract(const CallSite& site, std::size_t parameterIndex) const;
		bool stores_into_receiver(const MethodSymbol* callee) const;
		bool receiver_is_parameter_zero(const MethodSymbol* callee, const ExpressionSyntax* receiver,
			const gmt::vector<ParameterSymbol*>& parameters, std::size_t explicitArguments) const;
		bool receiver_escapes(const CallSite& site);
		bool parameter_escapes(const CallSite& site, std::size_t index);
		bool construction_argument_escapes(const CallSite& site, std::size_t index);
		bool argument_leaves_frame(std::span<ArgumentSyntax* const> arguments, std::size_t index);
		bool is_frame_resident(const ExpressionSyntax* expression);

		SyntaxSymbol* symbol_of_expression(const ExpressionSyntax* expression);
		void record_capture(const ExpressionSyntax* closureSite, SyntaxSymbol* symbol);
		void record_captures(SyntaxSymbol* symbol);

		void run_fixpoint(Frame& frame);
		void publish(Frame& frame);

	public:
		PlacementAnalyzer(SemanticModel& model, PragmaticModel& pragmatic, DiagnosticsContext& diagnostics);

		void analyze(SyntaxTree& tree);

	protected:
		void visit_function_declaration(const FunctionDeclarationSyntax* node) override;
		void visit_operator_declaration(const OperatorDeclarationSyntax* node) override;
		void visit_constructor_declaration(const ConstructorDeclarationSyntax* node) override;
		void visit_accessor_declaration(const AccessorDeclarationSyntax* node) override;
		void visit_lambda_expression(const LambdaExpressionSyntax* node) override;

		void visit_variable_statement(const VariableStatementSyntax* node) override;
		void visit_for_in_statement(const ForInStatementSyntax* node) override;
		void visit_catch_clause(const CatchClauseSyntax* node) override;

		void visit_return_statement(const ReturnStatementSyntax* node) override;
		void visit_throw_statement(const ThrowStatementSyntax* node) override;

		void visit_binary_expression(const BinaryExpressionSyntax* node) override;
		void visit_invokation_expression(const InvokationExpressionSyntax* node) override;
		void visit_object_creation_expression(const ObjectExpressionSyntax* node) override;
		void visit_collection_expression(const CollectionExpressionSyntax* node) override;
		void visit_identifier_name_type(const IdentifierNameTypeSyntax* node) override;
	};
}