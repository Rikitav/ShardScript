#include <shard/pragmatic/PlacementAnalyzer.hpp>

#include "LocalType.hpp"

#include <shard/parsing/SyntaxKind.hpp>
#include <shard/parsing/SyntaxTree.hpp>
#include <shard/parsing/SyntaxVisitor.hpp>
#include <shard/parsing/TokenType.hpp>

#include <shard/parsing/nodes/lists/ArgumentsListSyntax.hpp>
#include <shard/parsing/nodes/lists/ParametersListSyntax.hpp>

#include <shard/parsing/nodes/expressions/BinaryExpressionSyntax.hpp>
#include <shard/parsing/nodes/expressions/CollectionExpressionSyntax.hpp>
#include <shard/parsing/nodes/expressions/IndexatorExpressionSyntax.hpp>
#include <shard/parsing/nodes/expressions/InvokationExpressionSyntax.hpp>
#include <shard/parsing/nodes/expressions/LambdaExpressionSyntax.hpp>
#include <shard/parsing/nodes/expressions/MemberAccessExpressionSyntax.hpp>
#include <shard/parsing/nodes/expressions/ObjectExpressionSyntax.hpp>

#include <shard/parsing/nodes/members/AccessorDeclarationSyntax.hpp>
#include <shard/parsing/nodes/members/ConstructorDeclarationSyntax.hpp>
#include <shard/parsing/nodes/members/FunctionDeclarationSyntax.hpp>
#include <shard/parsing/nodes/members/OperatorDeclarationSyntax.hpp>

#include <shard/parsing/nodes/loops/ForInStatementSyntax.hpp>
#include <shard/parsing/nodes/statements/CatchClauseSyntax.hpp>
#include <shard/parsing/nodes/statements/ReturnStatementSyntax.hpp>
#include <shard/parsing/nodes/statements/ThrowStatementSyntax.hpp>
#include <shard/parsing/nodes/statements/VariableStatementSyntax.hpp>

#include <shard/parsing/nodes/types/IdentifierNameTypeSyntax.hpp>

#include <shard/semantic/SymbolTable.hpp>
#include <shard/semantic/symbols/FieldSymbol.hpp>
#include <shard/semantic/symbols/MethodSymbol.hpp>
#include <shard/semantic/symbols/ParameterSymbol.hpp>
#include <shard/semantic/symbols/StructSymbol.hpp>
#include <shard/semantic/symbols/VariableSymbol.hpp>

#include <gmt/Containers.hpp>
#include <gmt/Ref.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>

using namespace shard;

namespace
{
	// A managed method has no bytecode convention yet when the analysis runs: the
	// emitter stamps CallingConvention::Managed later, so the reliable predicate is
	// "not a native callee". Anything else would treat every managed call as an
	// unknown native one and heap-place every argument it receives.
	bool is_managed(const MethodSymbol* method)
	{
		if (method == nullptr)
			return false;

		const CallingConvention convention = method->get_calling_convention();
		return convention != CallingConvention::NativeSync && convention != CallingConvention::NativeAsync;
	}

	// a scalar is copied by value wherever it goes, so its storage never has to
	// move; only references can be retained by someone else
	bool is_tracked_type(const SemanticModel& model, const StructSymbol* type)
	{
		return type != nullptr && model.is_reference_shaped(type);
	}

	// storage typed as an interface (or a delegate) holds any of its implementations
	// by reference; a value built in place would stamp the declared type into the
	// object's header and lose the concrete one, which is what interface dispatch
	// and native adapters read
	bool is_open_storage(const StructSymbol* type)
	{
		if (type == nullptr)
			return false;

		if (type->get_kind() == SyntaxKind::NullableType)
			type = static_cast<const NullableTypeSymbol*>(type)->get_underlaying_type();

		if (type != nullptr && type->get_kind() == SyntaxKind::GenericType)
			type = static_cast<const GenericTypeSymbol*>(type)->get_underlaying_type();

		if (type == nullptr)
			return false;

		const SyntaxKind kind = type->get_kind();
		return kind == SyntaxKind::InterfaceDeclaration || kind == SyntaxKind::DelegateType;
	}

	// the same comparison over a resolved type, for nodes whose expression is gone
	bool same_shape_of_type(SemanticModel& model, PragmaticModel& pragmatic, const StructSymbol* declared, const StructSymbol* valueType)
	{
		if (declared == nullptr || valueType == nullptr)
			return true;

		if (declared == valueType)
			return true;

		const TypeShape* declaredShape = pragmatic.find_type_shape(model, const_cast<StructSymbol*>(declared));
		const TypeShape* valueShape = pragmatic.find_type_shape(model, const_cast<StructSymbol*>(valueType));
		return declaredShape != nullptr && declaredShape == valueShape;
	}

	// True when the slot and the value it receives resolve to the same shape, so an
	// in-place copy would keep the object's header identical to the value's
	bool same_shape(SemanticModel& model, PragmaticModel& pragmatic, const StructSymbol* declared, const ExpressionSyntax* value)
	{
		if (declared == nullptr || value == nullptr)
			return true;

		StructSymbol* valueType = model.get_expression_type(value);
		if (valueType == nullptr)
			return true;

		if (declared == valueType)
			return true;

		// a generic construction and its open declaration resolve to one shape
		const TypeShape* declaredShape = pragmatic.find_type_shape(model, const_cast<StructSymbol*>(declared));
		const TypeShape* valueShape = pragmatic.find_type_shape(model, valueType);
		return declaredShape != nullptr && declaredShape == valueShape;
	}

	// the three syntax forms that materialize a fresh object
	bool is_allocation_kind(SyntaxKind kind)
	{
		switch (kind)
		{
			case SyntaxKind::ObjectExpression:
			case SyntaxKind::CollectionExpression:
			case SyntaxKind::LambdaExpression:
				return true;

			default:
				return false;
		}
	}

	bool is_array_type(const StructSymbol* type)
	{
		return type != nullptr && type->get_kind() == SyntaxKind::ArrayType;
	}

	AllocationSiteVerdict to_verdict(PlacementAnalyzer::State state, bool isArray)
	{
		AllocationSiteVerdict verdict{};

		switch (state)
		{
			case PlacementAnalyzer::State::HEAP:
				verdict.level = EscapeLevel::GlobalEscape;
				verdict.verdict = PlacementVerdict::Heap;
				break;

			case PlacementAnalyzer::State::NRVO_BUFFER:
				// the value is built where the caller will read it
				verdict.level = EscapeLevel::ArgEscape;
				verdict.verdict = PlacementVerdict::ReturnSlot;
				break;

			default:
				verdict.level = EscapeLevel::NoEscape;
				verdict.verdict = PlacementVerdict::Stack;
				break;
		}

		// arrays are always materialized by the collector, whatever the verdict
		if (isArray && is_frame_storage(verdict.verdict))
			verdict.verdict = PlacementVerdict::Heap;

		return verdict;
	}

	// Collects the locals and allocation sites one expression names, without
	// descending into nested allocations (their own flows are bound to them) or
	// into lambda bodies (their uses are captures of the closure).
	class ExpressionNodes final : public SyntaxVisitor
	{
		SymbolTable& m_table;
		bool m_includeReceivers;

		gmt::vector<SyntaxSymbol*>& m_locals;
		gmt::vector<const ExpressionSyntax*>& m_sites;

	public:
		ExpressionNodes(SymbolTable& table, bool includeReceivers,
			gmt::vector<SyntaxSymbol*>& locals, gmt::vector<const ExpressionSyntax*>& sites)
			: m_table(table)
			, m_includeReceivers(includeReceivers)
			, m_locals(locals)
			, m_sites(sites)
		{ }

		void visit_identifier_name_type(const IdentifierNameTypeSyntax* node) override
		{
			if (node == nullptr)
				return;

			SyntaxSymbol* symbol = m_table.lookup_symbol(node);
			if (symbol == nullptr)
				return;

			const SyntaxKind kind = symbol->get_kind();
			if (kind == SyntaxKind::VariableStatement || kind == SyntaxKind::Parameter)
				m_locals.push_back(symbol);
		}

		void visit_member_access_expression(const MemberAccessExpressionSyntax* node) override
		{
			if (node == nullptr || !m_includeReceivers)
				return;

			if (node->get_previous() != nullptr)
				node->get_previous()->accept(*this);
		}

		void visit_indexator_expression(const IndexatorExpressionSyntax* node) override
		{
			if (node == nullptr)
				return;

			if (m_includeReceivers && node->get_previous() != nullptr)
				node->get_previous()->accept(*this);

			if (node->get_arguments() != nullptr)
				node->get_arguments()->accept(*this);
		}

		void visit_object_creation_expression(const ObjectExpressionSyntax* node) override
		{
			if (node == nullptr)
				return;

			m_sites.push_back(node);
		}

		void visit_collection_expression(const CollectionExpressionSyntax* node) override
		{
			if (node == nullptr)
				return;

			m_sites.push_back(node);
		}

		void visit_lambda_expression(const LambdaExpressionSyntax* node) override
		{
			if (node == nullptr)
				return;

			m_sites.push_back(node);
		}
	};
}

PlacementAnalyzer::PlacementAnalyzer(SemanticModel& model, PragmaticModel& pragmatic, DiagnosticsContext& diagnostics)
	: SemanticVisitor(model, diagnostics)
	, m_pragmatic(pragmatic)
{ }

void PlacementAnalyzer::analyze(SyntaxTree& tree)
{
	visit_syntax_tree(tree);
}

PlacementAnalyzer::Frame* PlacementAnalyzer::current_frame()
{
	return m_frames.empty() ? nullptr : &m_frames.back();
}

bool PlacementAnalyzer::in_frame() const
{
	return !m_frames.empty();
}

std::int32_t PlacementAnalyzer::make_group(Frame& frame)
{
	frame.parents.push_back(static_cast<std::int32_t>(frame.parents.size()));
	return static_cast<std::int32_t>(frame.parents.size()) - 1;
}

std::int32_t PlacementAnalyzer::find_group(Frame& frame, std::int32_t group)
{
	std::int32_t root = group;
	while (frame.parents[static_cast<std::size_t>(root)] != root)
		root = frame.parents[static_cast<std::size_t>(root)];

	// path compression keeps repeated lookups over long alias chains flat
	while (frame.parents[static_cast<std::size_t>(group)] != root)
	{
		const std::int32_t next = frame.parents[static_cast<std::size_t>(group)];
		frame.parents[static_cast<std::size_t>(group)] = root;
		group = next;
	}

	return root;
}

void PlacementAnalyzer::join_groups(Frame& frame, std::int32_t left, std::int32_t right)
{
	if (left < 0 || right < 0)
		return;

	const std::int32_t leftRoot = find_group(frame, left);
	const std::int32_t rightRoot = find_group(frame, right);

	if (leftRoot == rightRoot)
		return;

	frame.parents[static_cast<std::size_t>(rightRoot)] = leftRoot;
}

bool PlacementAnalyzer::needs_raise(Frame& frame, const Node& node, std::int32_t group, State state)
{
	if (node.group < 0)
		return false;

	if (find_group(frame, node.group) != group)
		return false;

	return node.state < state;
}

PlacementAnalyzer::Node* PlacementAnalyzer::node_of(SyntaxSymbol* symbol)
{
	Frame* frame = current_frame();
	if (frame == nullptr || symbol == nullptr)
		return nullptr;

	const auto existing = frame->locals.find(symbol);
	return existing == frame->locals.end() ? nullptr : &existing->second;
}

PlacementAnalyzer::Node* PlacementAnalyzer::site_node(const ExpressionSyntax* site)
{
	Frame* frame = current_frame();
	if (frame == nullptr || site == nullptr)
		return nullptr;

	const auto existing = frame->sites.find(site);
	return existing == frame->sites.end() ? nullptr : &existing->second;
}

void PlacementAnalyzer::declare_local(SyntaxSymbol* symbol)
{
	Frame* frame = current_frame();
	if (frame == nullptr || symbol == nullptr)
		return;

	if (frame->locals.find(symbol) != frame->locals.end())
		return;

	Node node{};
	node.type = local_type(symbol);
	node.group = make_group(*frame);

	frame->locals.emplace(symbol, node);
	frame->orderedLocals.push_back(symbol);
}

void PlacementAnalyzer::register_site(const ExpressionSyntax* site)
{
	Frame* frame = current_frame();
	if (frame == nullptr || site == nullptr)
		return;

	if (frame->sites.find(site) != frame->sites.end())
		return;

	Node node{};
	node.type = get_model().get_expression_type(site);
	node.group = make_group(*frame);
	node.state = State::LOCAL_STACK;

	frame->sites.emplace(site, node);
	frame->siteWork.push_back(site);
}

void PlacementAnalyzer::raise_group(Frame& frame, std::int32_t group, State state)
{
	if (group < 0)
		return;

	for (auto& [symbol, node] : frame.locals)
	{
		if (!needs_raise(frame, node, group, state))
			continue;

		node.state = state;
		frame.localWork.push_back(symbol);
	}

	for (auto& [site, node] : frame.sites)
	{
		if (!needs_raise(frame, node, group, state))
			continue;

		node.state = state;
		frame.siteWork.push_back(site);
	}
}

void PlacementAnalyzer::raise_local(SyntaxSymbol* symbol, State state)
{
	Node* node = node_of(symbol);
	if (node == nullptr || node->state >= state)
		return;

	// a scalar's storage never has to move: it is copied, not retained
	if (!is_tracked_type(get_model(), node->type))
		return;

	node->state = state;
	current_frame()->localWork.push_back(symbol);
}

void PlacementAnalyzer::raise_site(const ExpressionSyntax* site, State state)
{
	Node* node = site_node(site);
	if (node == nullptr || node->state >= state)
		return;

	if (!is_tracked_type(get_model(), node->type))
		return;

	node->state = state;
	current_frame()->siteWork.push_back(site);
}

void PlacementAnalyzer::collect_expression_nodes(const ExpressionSyntax* expression, bool includeReceivers,
	gmt::vector<SyntaxSymbol*>& locals, gmt::vector<const ExpressionSyntax*>& sites)
{
	if (expression == nullptr)
		return;

	ExpressionNodes collector(get_symbol_table(), includeReceivers, locals, sites);
	expression->accept(collector);
}

void PlacementAnalyzer::raise_expression(const ExpressionSyntax* expression, State state, bool includeReceivers)
{
	Frame* frame = current_frame();
	if (frame == nullptr || expression == nullptr)
		return;

	gmt::vector<SyntaxSymbol*> locals;
	gmt::vector<const ExpressionSyntax*> sites;
	collect_expression_nodes(expression, includeReceivers, locals, sites);

	for (SyntaxSymbol* local : locals)
		raise_local(local, state);

	for (const ExpressionSyntax* site : sites)
		raise_site(site, state);
}

void PlacementAnalyzer::raise_arguments(const ArgumentsListSyntax* arguments, State state)
{
	if (arguments == nullptr)
		return;

	for (ArgumentSyntax* argument : arguments->get_arguments())
	{
		if (argument != nullptr)
			raise_expression(argument->get_expression(), state, false);
	}
}

void PlacementAnalyzer::join(SyntaxSymbol* target, SyntaxSymbol* source)
{
	Frame* frame = current_frame();
	if (frame == nullptr || target == nullptr)
		return;

	Node* targetNode = node_of(target);
	Node* sourceNode = node_of(source);
	if (targetNode == nullptr)
		return;

	if (sourceNode == nullptr)
	{
		// the source is a parameter or an outer local: the local holds storage it
		// does not own, so its object has to live in the heap
		raise_local(target, State::HEAP);
		return;
	}

	join_groups(*frame, targetNode->group, sourceNode->group);
}

void PlacementAnalyzer::join_site_local(const ExpressionSyntax* site, SyntaxSymbol* local)
{
	Frame* frame = current_frame();
	if (frame == nullptr || site == nullptr || local == nullptr)
		return;

	Node* siteNode = site_node(site);
	Node* localNode = node_of(local);
	if (siteNode == nullptr || localNode == nullptr)
		return;

	join_groups(*frame, siteNode->group, localNode->group);
}

void PlacementAnalyzer::record_return(const ExpressionSyntax* expression)
{
	if (expression == nullptr)
		return;

	SemanticModel& model = get_model();

	Frame* frame = current_frame();
	MethodSymbol* method = frame != nullptr ? frame->method : nullptr;
	const StructSymbol* returnType = method != nullptr ? method->get_return_type() : nullptr;

	// the value lands in the caller's buffer, whose header carries the declared return
	// type, so a value of a wider type has to travel as a reference
	bool travelAsReference = is_open_storage(returnType);
	if (!travelAsReference)
		travelAsReference = !same_shape(model, m_pragmatic, returnType, expression);

	// a nullable result is a pointer to the value, and a pointer slot cannot hold the
	// object itself
	if (!travelAsReference && returnType != nullptr && returnType->get_kind() == SyntaxKind::NullableType)
		travelAsReference = true;

	// the returned value itself may be built in the caller's buffer; a local or a
	// literal the expression merely *names* owns storage of its own and cannot
	const State placed = travelAsReference ? State::HEAP : State::NRVO_BUFFER;

	switch (expression->get_kind())
	{
		case SyntaxKind::IdentifierNameType:
		{
			SyntaxSymbol* symbol = get_symbol_table().lookup_symbol(expression);

			// returning a parameter hands the caller back its own object
			if (symbol != nullptr && symbol->get_kind() != SyntaxKind::Parameter)
				raise_local(symbol, placed);

			return;
		}

		case SyntaxKind::ObjectExpression:
		case SyntaxKind::CollectionExpression:
		case SyntaxKind::LambdaExpression:
		{
			raise_site(expression, placed);
			return;
		}

		default:
			break;
	}

	// anything else the expression builds has to reach the caller on its own: a
	// frame address would outlive this frame
	gmt::vector<SyntaxSymbol*> locals;
	gmt::vector<const ExpressionSyntax*> sites;
	collect_expression_nodes(expression, false, locals, sites);

	for (SyntaxSymbol* local : locals)
	{
		if (local == nullptr || local->get_kind() == SyntaxKind::Parameter)
			continue;

		const Node* node = node_of(local);
		if (node != nullptr && same_shape_of_type(model, m_pragmatic, returnType, node->type))
			raise_local(local, State::HEAP);
	}

	for (const ExpressionSyntax* site : sites)
	{
		const Node* node = site_node(site);
		if (node != nullptr && same_shape_of_type(model, m_pragmatic, returnType, node->type))
			raise_site(site, State::HEAP);
	}
}

bool PlacementAnalyzer::receiver_is_parameter_zero(const MethodSymbol* callee, const ExpressionSyntax* receiver,
	const gmt::vector<ParameterSymbol*>& parameters, std::size_t explicitArguments) const
{
	if (callee->get_linking() == LINK_INSTANCE || receiver == nullptr)
		return false;

	return parameters.size() == explicitArguments + 1;
}

PlacementAnalyzer::CallSite PlacementAnalyzer::call_site_of(const InvokationExpressionSyntax* node, MethodSymbol* callee)
{
	const ExpressionSyntax* receiver = node->get_previous();

	// a call through an interface member is answered by the concrete implementation when
	// the receiver's static type is concrete: prefer the body that actually runs
	if (receiver != nullptr && callee->get_is_virtual())
	{
		SemanticModel& model = get_model();
		StructSymbol* receiverType = model.get_expression_type(receiver);
		if (receiverType != nullptr && receiverType->get_kind() != SyntaxKind::InterfaceDeclaration)
		{
			MethodSymbol* implementation = model.find_interface_implementation(receiverType, callee);
			if (implementation != nullptr)
				callee = implementation;
		}
	}

	CallSite site;
	site.callee = callee;
	site.arguments = node->get_arguments();
	site.parameters = &callee->get_parameters();
	site.summary = m_pragmatic.get_sink_summary(callee);
	site.managed = is_managed(callee);
	site.summarised = site.summary.computed;

	if (site.arguments == nullptr)
		return site;

	site.explicitArguments = site.arguments->get_arguments().size();

	const gmt::vector<ParameterSymbol*>& parameters = *site.parameters;
	if (receiver_is_parameter_zero(callee, receiver, parameters, site.explicitArguments))
		site.offset = 1;

	if (receiver != nullptr)
		site.receiverIsFrameResident = is_frame_resident(receiver);

	return site;
}

void PlacementAnalyzer::analyze_calls(const InvokationExpressionSyntax* node)
{
	if (node == nullptr || !in_frame())
		return;

	SyntaxSymbol* bound = get_symbol_table().lookup_symbol(node);
	MethodSymbol* callee = bound != nullptr && bound->is_method() ? static_cast<MethodSymbol*>(bound) : nullptr;

	const ExpressionSyntax* receiver = node->get_previous();

	if (callee == nullptr)
	{
		// a delegate or an unresolved call: nothing is declared, so nothing can be
		// assumed about what the callee keeps
		raise_expression(receiver, State::HEAP, true);
		raise_arguments(node->get_arguments(), State::HEAP);
		return;
	}

	const CallSite site = call_site_of(node, callee);

	// A native receiver is mutated in place, and what it stores there is its own
	// business: a native that keeps its arguments in the receiver (or in storage the
	// receiver owns) may hand them a lifetime this frame does not have. Until that
	// transitive case is proved, a receiver of such a native stays on the heap; a
	// native that only reads its arguments keeps its receiver where it is.
	const bool opaqueNativeReceiver = receiver != nullptr && !site.managed && !site.summarised;
	if (opaqueNativeReceiver && stores_into_receiver(callee))
		raise_expression(receiver, State::HEAP, true);

	if (site.arguments == nullptr)
		return;

	// A managed callee that leaks its receiver makes the receiver escape; an opaque
	// native receiver keeps the conservative rule at the top of this function.
	const bool receiverPlaceable = receiver != nullptr && (site.managed || site.summarised);
	if (receiverPlaceable && receiver_escapes(site))
		raise_expression(receiver, State::HEAP, true);

	SemanticModel& model = get_model();
	const std::span<ArgumentSyntax* const> arguments = site.arguments->get_arguments();

	for (std::size_t index = 0; index < site.explicitArguments; ++index)
	{
		ArgumentSyntax* argument = arguments[index];
		if (argument == nullptr || argument->get_expression() == nullptr)
			continue;

		bool kept = parameter_escapes(site, index);

		// an async frame outlives the call that started it, and its task can outlive
		// this frame as well, so its arguments are kept regardless of the summary
		if (!kept && site.callee->get_is_async())
			kept = is_tracked_type(model, model.get_expression_type(argument->get_expression()));

		if (kept)
			raise_expression(argument->get_expression(), State::HEAP, false);
	}
}

void PlacementAnalyzer::analyze_construction(const ObjectExpressionSyntax* node, MethodSymbol* constructor)
{
	const ArgumentsListSyntax* argumentList = node->get_arguments();
	if (argumentList == nullptr)
		return;

	const std::span<ArgumentSyntax* const> arguments = argumentList->get_arguments();

	CallSite site;
	site.callee = constructor;
	site.arguments = argumentList;
	site.parameters = &constructor->get_parameters();
	site.summary = m_pragmatic.get_sink_summary(constructor);
	site.explicitArguments = arguments.size();
	site.managed = is_managed(constructor);
	site.summarised = site.summary.computed;

	if (!site.managed && !site.summarised)
	{
		// One vocabulary for both sides of the boundary: a native parameter keeps the
		// value unless its registration narrowed it to reads. A native container's
		// storage is opaque, so INSTANCE_BOUNDED is as strong as GLOBAL here.
		for (std::size_t index = 0; index < arguments.size(); ++index)
		{
			ArgumentSyntax* argument = arguments[index];
			if (argument == nullptr || argument->get_expression() == nullptr)
				continue;

			if (native_parameter_contract(site, index) != EscapeContract::BORROWED_REFERENCE)
				raise_expression(argument->get_expression(), State::HEAP, false);
		}

		if (constructor->get_instance_escape_contract() != EscapeContract::BORROWED_REFERENCE)
			raise_expression(node, State::HEAP, false);

		return;
	}

	const bool keepsReceiver = !site.summarised || site.summary.receiver.has_top();

	for (std::size_t index = 0; index < arguments.size(); ++index)
	{
		ArgumentSyntax* argument = arguments[index];
		if (argument == nullptr || argument->get_expression() == nullptr)
			continue;

		if (construction_argument_escapes(site, index))
			raise_expression(argument->get_expression(), State::HEAP, false);
	}

	if (keepsReceiver)
		raise_expression(node, State::HEAP, false);
}

EscapeContract PlacementAnalyzer::native_parameter_contract(const CallSite& site, std::size_t parameterIndex) const
{
	if (parameterIndex < site.parameters->size())
		return (*site.parameters)[parameterIndex]->get_escape_contract();

	return EscapeContract::GLOBAL;
}

bool PlacementAnalyzer::stores_into_receiver(const MethodSymbol* callee) const
{
	if (callee->get_instance_escape_contract() != EscapeContract::BORROWED_REFERENCE)
		return true;

	for (ParameterSymbol* parameter : callee->get_parameters())
	{
		if (parameter == nullptr)
			continue;

		if (parameter->get_escape_contract() != EscapeContract::BORROWED_REFERENCE)
			return true;
	}

	return false;
}

bool PlacementAnalyzer::receiver_escapes(const CallSite& site)
{
	// a callee without an inferred summary (an interface or a bodyless managed
	// method) may keep anything it is handed
	if (!site.summarised)
		return true;

	const SinkSet receiverSinks = site.offset == 1 && !site.summary.parameters.empty()
		? site.summary.parameters.front()
		: site.summary.receiver;

	if (receiverSinks.has_top())
		return true;

	const std::span<ArgumentSyntax* const> arguments = site.arguments->get_arguments();

	for (std::uint32_t index = 0; index < SinkSet::MAX_PARAMETERS; ++index)
	{
		if (!receiverSinks.has_parameter(index))
			continue;

		if (index < site.offset)	// the extension receiver itself
			continue;

		if (argument_leaves_frame(arguments, index - site.offset))
			return true;
	}

	return false;
}

bool PlacementAnalyzer::parameter_escapes(const CallSite& site, std::size_t index)
{
	const std::size_t parameterIndex = index + site.offset;

	if (!site.managed && !site.summarised)
	{
		switch (native_parameter_contract(site, parameterIndex))
		{
			case EscapeContract::BORROWED_REFERENCE:
				return false;

			case EscapeContract::INSTANCE_BOUNDED:
			{
				// the instance bounds the value: a receiver that stays in this frame keeps it
				// here too. A static factory builds the instance itself, so the caller's
				// verdict for the result decides and the argument stays conservative.
				return !site.receiverIsFrameResident;
			}

			default:
				return true;
		}
	}

	// an interface/bodyless callee has no inferred summary
	if (!site.summarised)
		return true;

	const SinkSet sinks = parameterIndex < site.summary.parameters.size()
		? site.summary.parameters[parameterIndex]
		: SinkSet::top();

	if (sinks.has_top())
		return true;

	if (sinks.has_receiver() && !site.receiverIsFrameResident)
		return true;

	const std::span<ArgumentSyntax* const> arguments = site.arguments->get_arguments();

	for (std::uint32_t other = 0; other < SinkSet::MAX_PARAMETERS; ++other)
	{
		if (!sinks.has_parameter(other) || other == parameterIndex)
			continue;

		// the extension receiver (parameter 0)
		if (other < site.offset)
		{
			if (!site.receiverIsFrameResident)
				return true;

			continue;
		}

		if (argument_leaves_frame(arguments, other - site.offset))
			return true;
	}

	return false;
}

bool PlacementAnalyzer::construction_argument_escapes(const CallSite& site, std::size_t index)
{
	if (!site.summarised || index >= site.summary.parameters.size())
		return true;

	const SinkSet& sinks = site.summary.parameters[index];
	if (sinks.has_top())
		return true;

	// the new object's placement is not final yet, so a receiver-bound argument is
	// treated conservatively
	if (sinks.has_receiver())
		return true;

	const std::span<ArgumentSyntax* const> arguments = site.arguments->get_arguments();

	for (std::uint32_t other = 0; other < SinkSet::MAX_PARAMETERS; ++other)
	{
		if (!sinks.has_parameter(other) || other == index)
			continue;

		if (argument_leaves_frame(arguments, other))
			return true;
	}

	return false;
}

bool PlacementAnalyzer::argument_leaves_frame(std::span<ArgumentSyntax* const> arguments, std::size_t index)
{
	if (index >= arguments.size())
		return true;

	const ArgumentSyntax* argument = arguments[index];
	if (argument == nullptr || argument->get_expression() == nullptr)
		return true;

	return !is_frame_resident(argument->get_expression());
}

bool PlacementAnalyzer::is_frame_resident(const ExpressionSyntax* expression)
{
	if (!in_frame() || expression == nullptr)
		return false;

	// the value a local or a fresh allocation holds is frame storage exactly while
	// its node of the lattice has not been raised to the heap
	gmt::vector<SyntaxSymbol*> locals;
	gmt::vector<const ExpressionSyntax*> sites;
	collect_expression_nodes(expression, false, locals, sites);

	for (SyntaxSymbol* local : locals)
	{
		const Node* node = node_of(local);
		if (node != nullptr && node->state != State::HEAP)
			return true;
	}

	for (const ExpressionSyntax* site : sites)
	{
		const Node* node = site_node(site);
		if (node != nullptr && node->state != State::HEAP)
			return true;
	}

	return false;
}

void PlacementAnalyzer::run_fixpoint(Frame& frame)
{
	while (!frame.localWork.empty() || !frame.siteWork.empty())
	{
		if (!frame.localWork.empty())
		{
			SyntaxSymbol* symbol = frame.localWork.back();
			frame.localWork.pop_back();

			const auto existing = frame.locals.find(symbol);
			if (existing == frame.locals.end())
				continue;

			const std::int32_t group = find_group(frame, existing->second.group);
			raise_group(frame, group, existing->second.state);

			// a local that names a closure site carries the box with it
			for (const auto& [site, node] : frame.sites)
			{
				if (node.group < 0)
					continue;

				if (find_group(frame, node.group) != group)
					continue;

				if (node.state == State::HEAP)
					raise_site(site, State::HEAP);
			}

			continue;
		}

		const ExpressionSyntax* site = frame.siteWork.back();
		frame.siteWork.pop_back();

		const auto existing = frame.sites.find(site);
		if (existing == frame.sites.end())
			continue;

		raise_group(frame, find_group(frame, existing->second.group), existing->second.state);

		// a closure that reached the heap hands its captures the same fate: the box
		// outlives the frame that declared it
		if (existing->second.state != State::HEAP)
			continue;

		for (const CaptureEdge& edge : frame.captures)
		{
			if (edge.closureSite == site)
				raise_local(edge.captured, State::HEAP);
		}
	}
}

void PlacementAnalyzer::publish(Frame& frame)
{
	MethodSymbol* method = frame.method;
	if (method != nullptr)
		m_pragmatic.set_local_order(method, frame.orderedLocals);

	// one return buffer per frame, and only for a value of the returned type; anything
	// else keeps its own storage
	SemanticModel& model = get_model();
	StructSymbol* returnType = method != nullptr ? method->get_return_type() : nullptr;
	std::int32_t returnGroup = -1;

	auto consider_return_group = [&](Node& node)
	{
		if (node.state != State::NRVO_BUFFER || node.group < 0 || is_array_type(node.type))
			return;

		if (!same_shape_of_type(model, m_pragmatic, returnType, node.type))
		{
			node.state = State::LOCAL_STACK;
			return;
		}

		const std::int32_t group = find_group(frame, node.group);
		if (returnGroup < 0)
		{
			returnGroup = group;
			return;
		}

		// a second group would alias the first in the same buffer
		if (group != returnGroup)
			node.state = State::HEAP;
	};

	for (auto& [symbol, node] : frame.locals)
		consider_return_group(node);

	for (auto& [site, node] : frame.sites)
		consider_return_group(node);

	for (auto& [symbol, node] : frame.locals)
	{
		if (method == nullptr || symbol == nullptr)
			continue;

		m_pragmatic.set_local_verdict(method, symbol, to_verdict(node.state, is_array_type(node.type)));
	}

	for (auto& [site, node] : frame.sites)
		m_pragmatic.set_allocation_site_verdict(site, to_verdict(node.state, is_array_type(node.type)));
}

void PlacementAnalyzer::enter_frame(MethodSymbol* method, const ExpressionSyntax* closureSite)
{
	Frame frame{};
	frame.method = method;
	frame.closureSite = closureSite;

	m_frames.push_back(std::move(frame));
}

void PlacementAnalyzer::leave_frame()
{
	if (m_frames.empty())
		return;

	Frame frame = std::move(m_frames.back());
	m_frames.pop_back();

	// the fixed point and the verdicts are computed when the body is done, so a
	// nested closure cannot publish into the enclosing frame
	run_fixpoint(frame);
	publish(frame);
}

void PlacementAnalyzer::record_capture(const ExpressionSyntax* closureSite, SyntaxSymbol* symbol)
{
	if (closureSite == nullptr || symbol == nullptr || closureSite->get_kind() != SyntaxKind::LambdaExpression)
		return;

	const LambdaExpressionSyntax* lambda = static_cast<const LambdaExpressionSyntax*>(closureSite);
	if (lambda->get_parameters() == nullptr)
		return;

	SyntaxSymbol* bound = get_symbol_table().lookup_symbol(lambda->get_parameters());
	if (bound == nullptr || !bound->is_method())
		return;

	MethodSymbol* anonymousMethod = static_cast<MethodSymbol*>(bound);
	const SyntaxSymbol* parent = anonymousMethod->get_parent();
	if (parent == nullptr || !parent->is_type())
		return;

	StructSymbol* captureBox = gmt::as<StructSymbol>(parent);
	if (captureBox == nullptr)
		return;

	gmt::vector<SyntaxSymbol*>& captures = m_pragmatic.lambda_captures_for(anonymousMethod);
	if (std::find(captures.begin(), captures.end(), symbol) != captures.end())
		return;

	// the box stores primitives inline and composites by reference, which is what a
	// shallow capture means for an object; the emitter reads this list to fill it
	FieldSymbol* field = get_symbol_table().emplace<FieldSymbol>(symbol->get_name(), captureBox);
	field->set_return_type(local_type(symbol));
	captureBox->on_symbol_declared(field);

	captures.push_back(symbol);
}

void PlacementAnalyzer::record_captures(SyntaxSymbol* symbol)
{
	// the innermost frame that owns the symbol is where the closure's box has to be
	// filled; every closure in between captures it too
	for (std::size_t frameIndex = m_frames.size(); frameIndex-- > 0;)
	{
		const Frame& frame = m_frames[frameIndex];
		const bool declaredHere = frame.locals.find(symbol) != frame.locals.end();
		const bool ownedByMethod = frame.method != nullptr && symbol->get_parent() == frame.method;

		if (!declaredHere && !ownedByMethod)
			continue;

		for (std::size_t captureIndex = frameIndex + 1; captureIndex < m_frames.size(); ++captureIndex)
			record_capture(m_frames[captureIndex].closureSite, symbol);

		return;
	}
}

void PlacementAnalyzer::visit_identifier_name_type(const IdentifierNameTypeSyntax* node)
{
	if (node != nullptr && m_frames.size() > 1)
	{
		SyntaxSymbol* symbol = get_symbol_table().lookup_symbol(node);

		if (symbol != nullptr)
		{
			const SyntaxKind kind = symbol->get_kind();
			if (kind == SyntaxKind::VariableStatement || kind == SyntaxKind::Parameter)
				record_captures(symbol);
		}
	}

	SyntaxVisitor::visit_identifier_name_type(node);
}

SyntaxSymbol* PlacementAnalyzer::symbol_of_expression(const ExpressionSyntax* expression)
{
	if (expression == nullptr || expression->get_kind() != SyntaxKind::IdentifierNameType)
		return nullptr;

	return get_symbol_table().lookup_symbol(expression);
}

void PlacementAnalyzer::visit_variable_statement(const VariableStatementSyntax* node)
{
	if (node == nullptr)
		return;

	SyntaxVisitor::visit_variable_statement(node);

	SyntaxSymbol* symbol = get_symbol_table().lookup_symbol(node);
	declare_local(symbol);

	const ExpressionSyntax* initializer = node->get_expression();
	if (initializer == nullptr || symbol == nullptr)
		return;

	const SyntaxKind kind = initializer->get_kind();

	if (is_allocation_kind(kind))
	{
		// the local owns the fresh object, so the two share one fate — unless the slot
		// is typed more widely than the value: in-place storage would stamp the
		// declared type into the object's header
		const bool slotOwnsTheObject = kind != SyntaxKind::LambdaExpression;
		const StructSymbol* slotType = local_type(symbol);

		bool widerSlot = is_open_storage(slotType);
		if (!widerSlot)
			widerSlot = !same_shape(get_model(), m_pragmatic, slotType, initializer);

		if (slotOwnsTheObject && widerSlot)
		{
			raise_local(symbol, State::HEAP);
			raise_site(initializer, State::HEAP);
		}
		else
		{
			join_site_local(initializer, symbol);
		}

		return;
	}

	if (kind == SyntaxKind::IdentifierNameType)
	{
		// an alias of another local keeps naming the same object
		join(symbol, symbol_of_expression(initializer));
		return;
	}

	// a call result, a field read or an element read names storage that already
	// lives elsewhere: the slot only holds the reference
	raise_local(symbol, State::HEAP);
}

void PlacementAnalyzer::visit_for_in_statement(const ForInStatementSyntax* node)
{
	if (node == nullptr)
		return;

	declare_local(lookup_symbol<VariableSymbol>(node));
	SyntaxVisitor::visit_for_in_statement(node);
}

void PlacementAnalyzer::visit_catch_clause(const CatchClauseSyntax* node)
{
	if (node == nullptr)
		return;

	declare_local(lookup_symbol<VariableSymbol>(node));
	SyntaxVisitor::visit_catch_clause(node);
}

void PlacementAnalyzer::visit_return_statement(const ReturnStatementSyntax* node)
{
	if (node == nullptr)
		return;

	SyntaxVisitor::visit_return_statement(node);
	record_return(node->get_expression());
}

void PlacementAnalyzer::visit_throw_statement(const ThrowStatementSyntax* node)
{
	if (node == nullptr)
		return;

	SyntaxVisitor::visit_throw_statement(node);

	// an exception crosses the frame that raised it
	raise_expression(node->get_expression(), State::HEAP, false);
}

void PlacementAnalyzer::visit_binary_expression(const BinaryExpressionSyntax* node)
{
	if (node == nullptr)
		return;

	SyntaxVisitor::visit_binary_expression(node);

	if (node->get_operator_token().get_type() != TokenType::AssignOperator)
		return;

	const ExpressionSyntax* target = node->get_left();
	const ExpressionSyntax* value = node->get_right();
	if (target == nullptr || value == nullptr)
		return;

	switch (target->get_kind())
	{
		case SyntaxKind::MemberAccessExpression:
		case SyntaxKind::IndexatorExpression:
		{
			// a field or an element keeps whatever is stored in it
			raise_expression(value, State::HEAP, false);
			break;
		}

		case SyntaxKind::IdentifierNameType:
		{
			SyntaxSymbol* symbol = get_symbol_table().lookup_symbol(target);
			declare_local(symbol);

			if (is_allocation_kind(value->get_kind()))
				join_site_local(value, symbol);
			else
				join(symbol, symbol_of_expression(value));

			break;
		}

		default:
			break;
	}
}

void PlacementAnalyzer::visit_invokation_expression(const InvokationExpressionSyntax* node)
{
	if (node == nullptr)
		return;

	SyntaxVisitor::visit_invokation_expression(node);
	analyze_calls(node);
}

void PlacementAnalyzer::visit_object_creation_expression(const ObjectExpressionSyntax* node)
{
	if (node == nullptr)
		return;

	register_site(node);
	SyntaxVisitor::visit_object_creation_expression(node);

	SyntaxSymbol* bound = lookup_symbol<SyntaxSymbol>(node);
	MethodSymbol* constructor = bound != nullptr && bound->is_method() ? static_cast<MethodSymbol*>(bound) : nullptr;
	if (constructor == nullptr)
		return;

	analyze_construction(node, constructor);
}

void PlacementAnalyzer::visit_collection_expression(const CollectionExpressionSyntax* node)
{
	if (node == nullptr)
		return;

	register_site(node);
	SyntaxVisitor::visit_collection_expression(node);
}

void PlacementAnalyzer::visit_lambda_expression(const LambdaExpressionSyntax* node)
{
	if (node == nullptr)
		return;

	register_site(node);

	MethodSymbol* symbol = nullptr;
	if (node->get_parameters() != nullptr)
	{
		SyntaxSymbol* bound = get_symbol_table().lookup_symbol(node->get_parameters());
		if (bound != nullptr && bound->is_method())
			symbol = static_cast<MethodSymbol*>(bound);
	}

	enter_frame(symbol, node);

	if (node->get_body() != nullptr)
		node->get_body()->accept(*this);

	leave_frame();
}

void PlacementAnalyzer::visit_function_declaration(const FunctionDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	MethodSymbol* symbol = lookup_symbol<MethodSymbol>(node);
	if (symbol == nullptr)
		return;

	enter_frame(symbol, nullptr);

	if (node->get_body() != nullptr)
		node->get_body()->accept(*this);

	leave_frame();
}

void PlacementAnalyzer::visit_operator_declaration(const OperatorDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	MethodSymbol* symbol = lookup_symbol<MethodSymbol>(node);
	if (symbol == nullptr)
		return;

	enter_frame(symbol, nullptr);

	if (node->get_body() != nullptr)
		node->get_body()->accept(*this);

	leave_frame();
}

void PlacementAnalyzer::visit_constructor_declaration(const ConstructorDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	MethodSymbol* symbol = lookup_symbol<MethodSymbol>(node);
	if (symbol == nullptr)
		return;

	enter_frame(symbol, nullptr);

	if (node->get_body() != nullptr)
		node->get_body()->accept(*this);

	leave_frame();
}

void PlacementAnalyzer::visit_accessor_declaration(const AccessorDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	MethodSymbol* symbol = lookup_symbol<MethodSymbol>(node);
	if (symbol == nullptr)
		return;

	enter_frame(symbol, nullptr);

	if (node->get_body() != nullptr)
		node->get_body()->accept(*this);

	leave_frame();
}