#include <shard/pragmatic/SinkAnalyzer.hpp>

#include <shard/parsing/SyntaxKind.hpp>
#include <shard/parsing/SyntaxTree.hpp>
#include <shard/parsing/TokenType.hpp>

#include <shard/parsing/nodes/expressions/BinaryExpressionSyntax.hpp>
#include <shard/parsing/nodes/expressions/CastExpressionSyntax.hpp>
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

#include <shard/parsing/nodes/statements/ReturnStatementSyntax.hpp>
#include <shard/parsing/nodes/statements/ThrowStatementSyntax.hpp>
#include <shard/parsing/nodes/statements/VariableStatementSyntax.hpp>

#include <shard/semantic/symbols/GenericMethodSymbol.hpp>
#include <shard/semantic/symbols/MemberSymbol.hpp>
#include <shard/semantic/symbols/ParameterSymbol.hpp>
#include <shard/semantic/symbols/PropertySymbol.hpp>
#include <shard/semantic/symbols/StructSymbol.hpp>

#include <gmt/Containers.hpp>
#include <gmt/Ref.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

using namespace shard;

namespace
{
	bool is_native(const MethodSymbol* method)
	{
		if (method == nullptr)
			return false;

		const CallingConvention convention = method->get_calling_convention();
		return convention == CallingConvention::NativeSync || convention == CallingConvention::NativeAsync;
	}

	// a generic instantiation shares the body (and so the summary) of its underlying
	// declaration
	MethodSymbol* summary_key(MethodSymbol* method)
	{
		while (method != nullptr && method->get_is_generic_instantiation())
		{
			const auto* generic = static_cast<GenericMethodSymbol*>(method);
			MethodSymbol* underlying = generic->get_underlaying_method();
			if (underlying == nullptr)
				break;

			method = underlying;
		}

		return method;
	}
}

SinkAnalyzer::SinkAnalyzer(SemanticModel& model, PragmaticModel& pragmatic, DiagnosticsContext& diagnostics)
	: SemanticVisitor(model, diagnostics)
	, m_pragmatic(pragmatic)
{ }

SinkAnalyzer::~SinkAnalyzer() = default;

void SinkAnalyzer::analyze(SyntaxTree& tree)
{
	visit_syntax_tree(tree);
	solve();
}

SinkAnalyzer::Graph* SinkAnalyzer::current_graph()
{
	return m_frames.empty() ? nullptr : m_frames.back();
}

bool SinkAnalyzer::in_frame() const
{
	return !m_frames.empty();
}

std::int32_t SinkAnalyzer::add_node(Graph& graph)
{
	const std::int32_t id = static_cast<std::int32_t>(graph.sinks.size());
	graph.sinks.push_back(SinkSet::none());
	graph.topSeeds.push_back(false);
	graph.baseDependents.emplace_back();
	graph.dependents.emplace_back();
	return id;
}

void SinkAnalyzer::retain(Graph& graph, std::int32_t value, std::int32_t container)
{
	if (value < 0 || container < 0)
		return;

	if (value >= static_cast<std::int32_t>(graph.sinks.size()) || container >= static_cast<std::int32_t>(graph.sinks.size()))
		return;

	// the value inherits every sink the container reaches: if the container escapes,
	// everything it holds must escape with it
	graph.baseDependents[static_cast<std::size_t>(container)].push_back(value);
}

void SinkAnalyzer::alias(Graph& graph, std::int32_t left, std::int32_t right)
{
	retain(graph, left, right);
	retain(graph, right, left);
}

void SinkAnalyzer::mark_top(Graph& graph, std::int32_t node)
{
	if (node < 0 || node >= static_cast<std::int32_t>(graph.sinks.size()))
		return;

	graph.topSeeds[static_cast<std::size_t>(node)] = true;
	graph.sinks[static_cast<std::size_t>(node)] |= SinkSet::top();
}

void SinkAnalyzer::enter_method(MethodSymbol* method, const ExpressionSyntax* closureSite)
{
	auto graphPtr = gmt::make_unique<Graph>();
	Graph& graph = *graphPtr;
	graph.method = method;
	graph.closureSite = closureSite;

	if (method != nullptr)
	{
		const bool constructor = method->get_kind() == SyntaxKind::ConstructorDeclaration;
		graph.instance = method->get_linking() == LINK_INSTANCE || constructor;
		graph.async = method->get_is_async();
	}

	m_graphs.push_back(std::move(graphPtr));
	m_frames.push_back(&graph);

	if (graph.instance)
		graph.receiver = add_node(graph);

	if (method == nullptr)
		return;

	const gmt::vector<ParameterSymbol*>& parameters = method->get_parameters();
	for (std::size_t index = 0; index < parameters.size(); ++index)
	{
		ParameterSymbol* parameter = parameters[index];
		declare_symbol(parameter);
		graph.origins[parameter] = SinkSet::parameter(static_cast<std::uint32_t>(index));
	}
}

void SinkAnalyzer::enter_declaration(MethodSymbol* method, const BlockSyntax* body)
{
	enter_method(method, nullptr);

	Graph* graph = current_graph();
	if (graph != nullptr)
		graph->bodyless = body == nullptr;
}

void SinkAnalyzer::leave_method()
{
	if (!m_frames.empty())
		m_frames.pop_back();
}

std::int32_t SinkAnalyzer::declare_symbol(SyntaxSymbol* symbol)
{
	Graph* graph = current_graph();
	if (graph == nullptr || symbol == nullptr)
		return -1;

	const auto existing = graph->symbols.find(symbol);
	if (existing != graph->symbols.end())
		return existing->second;

	const std::int32_t node = add_node(*graph);
	graph->symbols.emplace(symbol, node);
	m_valueNodes[symbol] = ValueNode{ graph, node };
	return node;
}

std::int32_t SinkAnalyzer::node_for_symbol(SyntaxSymbol* symbol)
{
	Graph* graph = current_graph();
	if (graph == nullptr || symbol == nullptr)
		return -1;

	// the receiver is not part of the parameter list; a lambda that captures the
	// enclosing `this` makes that receiver escape
	const bool receiverCapture = symbol->get_kind() == SyntaxKind::Parameter && symbol->get_name() == L"this";
	if (receiverCapture)
	{
		if (graph->receiver >= 0)
			return graph->receiver;

		for (auto frame = m_frames.rbegin(); frame != m_frames.rend(); ++frame)
		{
			Graph& enclosing = **frame;
			if (enclosing.receiver < 0)
				continue;

			mark_top(enclosing, enclosing.receiver);
			break;
		}

		const std::int32_t node = add_node(*graph);
		mark_top(*graph, node);
		return node;
	}

	const auto existing = graph->symbols.find(symbol);
	if (existing != graph->symbols.end())
		return existing->second;

	// a symbol from an enclosing frame is a capture: the value is now reachable from
	// the closure box, so the enclosing value may escape
	const auto outer = m_valueNodes.find(symbol);
	if (outer != m_valueNodes.end())
	{
		mark_top(*outer->second.graph, outer->second.node);

		const std::int32_t node = add_node(*graph);
		mark_top(*graph, node);
		graph->symbols.emplace(symbol, node);
		return node;
	}

	// an undeclared value (for-in target, catch variable, unresolved name) is not
	// proven frame-local
	const std::int32_t node = add_node(*graph);
	mark_top(*graph, node);
	graph->symbols.emplace(symbol, node);
	return node;
}

std::int32_t SinkAnalyzer::node_for_site(const ExpressionSyntax* site)
{
	Graph* graph = current_graph();
	if (graph == nullptr || site == nullptr)
		return -1;

	const auto existing = graph->sites.find(site);
	if (existing != graph->sites.end())
		return existing->second;

	const std::int32_t node = add_node(*graph);
	graph->sites.emplace(site, node);
	return node;
}

SyntaxSymbol* SinkAnalyzer::symbol_of(const SyntaxNode* node)
{
	if (node == nullptr)
		return nullptr;

	return lookup_symbol<SyntaxSymbol>(node);
}

bool SinkAnalyzer::is_reference_shaped(const ExpressionSyntax* expression)
{
	if (expression == nullptr)
		return false;

	SemanticModel& model = get_model();
	const StructSymbol* type = model.get_expression_type(expression);
	return type != nullptr && (model.is_reference_shaped(type) || type->get_kind() == SyntaxKind::TypeParameter);
}

std::optional<std::int32_t> SinkAnalyzer::root_node(const ExpressionSyntax* expression)
{
	if (expression == nullptr)
		return std::nullopt;

	switch (expression->get_kind())
	{
		case SyntaxKind::IdentifierNameType:
		{
			SyntaxSymbol* symbol = symbol_of(expression);
			if (const auto* member = gmt::as<MemberSymbol>(symbol); member != nullptr)
			{
				Graph* graph = current_graph();
				const bool instanceMember = member->get_linking() != LINK_STATIC;
				if (!instanceMember || graph == nullptr || !graph->instance)
					return std::nullopt;

				return graph->receiver;
			}

			return node_for_symbol(symbol);
		}

		case SyntaxKind::MemberAccessExpression:
		{
			const auto* access = static_cast<const MemberAccessExpressionSyntax*>(expression);
			if (access->get_previous() != nullptr)
				return root_node(access->get_previous());

			// an unqualified member is the receiver's storage in an instance method
			const auto* member = gmt::as<MemberSymbol>(symbol_of(expression));
			Graph* graph = current_graph();

			const bool instanceMember = member != nullptr && member->get_linking() != LINK_STATIC;
			if (!instanceMember || graph == nullptr || !graph->instance)
				return std::nullopt;

			return graph->receiver;
		}

		case SyntaxKind::IndexatorExpression:
			return root_node(static_cast<const IndexatorExpressionSyntax*>(expression)->get_previous());

		case SyntaxKind::CastExpression:
			return root_node(static_cast<const CastExpressionSyntax*>(expression)->get_expression());

		case SyntaxKind::ObjectExpression:
		case SyntaxKind::CollectionExpression:
		case SyntaxKind::LambdaExpression:
			return node_for_site(expression);

		default:
			return std::nullopt;
	}
}

std::int32_t SinkAnalyzer::node_for_container(Graph& graph, const ExpressionSyntax* expression)
{
	// reading a member or an element yields a value the container holds: if the read
	// value escapes, the container's storage has to survive as well
	const std::int32_t node = add_node(graph);

	const std::optional<std::int32_t> container = root_node(expression);
	if (container.has_value() && *container >= 0)
		retain(graph, node, *container);
	else
		mark_top(graph, node);

	return node;
}

std::int32_t SinkAnalyzer::node_for_expression(const ExpressionSyntax* expression)
{
	if (expression == nullptr || !is_reference_shaped(expression))
		return -1;

	Graph* graph = current_graph();
	if (graph == nullptr)
		return -1;

	switch (expression->get_kind())
	{
		case SyntaxKind::IdentifierNameType:
		{
			SyntaxSymbol* symbol = symbol_of(expression);
			if (symbol != nullptr && symbol->is_member())
				return node_for_container(*graph, expression);

			return node_for_symbol(symbol);
		}

		case SyntaxKind::MemberAccessExpression:
		{
			SyntaxSymbol* symbol = symbol_of(expression);
			if (symbol != nullptr && symbol->is_method())
			{
				// a method group is not a value the placement pass tracks
				const std::int32_t node = add_node(*graph);
				mark_top(*graph, node);
				return node;
			}

			return node_for_container(*graph, expression);
		}

		case SyntaxKind::IndexatorExpression:
			return node_for_container(*graph, expression);

		case SyntaxKind::CastExpression:
			return node_for_expression(static_cast<const CastExpressionSyntax*>(expression)->get_expression());

		case SyntaxKind::ObjectExpression:
		{
			const std::int32_t site = node_for_site(expression);
			if (static_cast<const ObjectExpressionSyntax*>(expression)->is_array_creation())
				mark_top(*graph, site);

			return site;
		}

		case SyntaxKind::CollectionExpression:
		{
			// collections are materialized by the collector
			const std::int32_t site = node_for_site(expression);
			mark_top(*graph, site);
			return site;
		}

		case SyntaxKind::LambdaExpression:
			return node_for_site(expression);

		case SyntaxKind::InvokationExpression:
			// the call is recorded by visit_invokation_expression; the result node is
			// created here so a parent expression can name it
			return node_for_site(expression);

		default:
		{
			const std::int32_t node = add_node(*graph);
			mark_top(*graph, node);
			return node;
		}
	}
}

std::optional<std::uint32_t> SinkAnalyzer::parameter_index(const SyntaxSymbol* symbol) const
{
	const Graph* graph = m_frames.empty() ? nullptr : m_frames.back();
	if (graph == nullptr || graph->method == nullptr || symbol == nullptr)
		return std::nullopt;

	const gmt::vector<ParameterSymbol*>& parameters = graph->method->get_parameters();
	for (std::size_t index = 0; index < parameters.size(); ++index)
	{
		if (parameters[index] == symbol)
			return static_cast<std::uint32_t>(index);
	}

	return std::nullopt;
}

void SinkAnalyzer::set_origin(SyntaxSymbol* symbol, const SinkSet& origin)
{
	Graph* graph = current_graph();
	if (graph == nullptr || symbol == nullptr)
		return;

	graph->origins[symbol] |= origin;
}

SinkSet SinkAnalyzer::origin_of(const ExpressionSyntax* expression)
{
	if (expression == nullptr || !is_reference_shaped(expression))
		return SinkSet::none();

	switch (expression->get_kind())
	{
		case SyntaxKind::IdentifierNameType:
		{
			SyntaxSymbol* symbol = symbol_of(expression);
			if (symbol == nullptr)
				return SinkSet::top();

			Graph* graph = current_graph();
			const SyntaxKind kind = symbol->get_kind();
			const bool receiverName = kind == SyntaxKind::Parameter && symbol->get_name() == L"this";

			if (receiverName)
				return graph != nullptr && graph->instance ? SinkSet::receiver() : SinkSet::top();

			if (kind == SyntaxKind::Parameter)
			{
				const std::optional<std::uint32_t> index = parameter_index(symbol);
				return index.has_value() ? SinkSet::parameter(*index) : SinkSet::top();
			}

			if (kind == SyntaxKind::VariableStatement)
			{
				if (graph == nullptr)
					return SinkSet::top();

				const auto origin = graph->origins.find(symbol);
				return origin != graph->origins.end() ? origin->second : SinkSet::top();
			}

			if (const auto* member = gmt::as<MemberSymbol>(symbol); member != nullptr)
			{
				const bool instanceMember = member->get_linking() != LINK_STATIC;
				return instanceMember && graph != nullptr && graph->instance ? SinkSet::receiver() : SinkSet::top();
			}

			return SinkSet::top();
		}

		case SyntaxKind::MemberAccessExpression:
		{
			const auto* access = static_cast<const MemberAccessExpressionSyntax*>(expression);
			if (access->get_previous() != nullptr)
				return origin_of(access->get_previous());

			const auto* member = gmt::as<MemberSymbol>(symbol_of(expression));
			Graph* graph = current_graph();

			const bool instanceMember = member != nullptr && member->get_linking() != LINK_STATIC;
			if (!instanceMember || graph == nullptr || !graph->instance)
				return SinkSet::top();

			return SinkSet::receiver();
		}

		case SyntaxKind::IndexatorExpression:
			return origin_of(static_cast<const IndexatorExpressionSyntax*>(expression)->get_previous());

		case SyntaxKind::CastExpression:
			return origin_of(static_cast<const CastExpressionSyntax*>(expression)->get_expression());

		case SyntaxKind::ObjectExpression:
		case SyntaxKind::CollectionExpression:
		case SyntaxKind::LambdaExpression:
			return SinkSet::none();

		case SyntaxKind::InvokationExpression:
			// without a return summary the result may alias anything (MVP keeps this
			// conservative; the placement pass still recovers the common store-of-call-
			// result case by walking the arguments)
			return SinkSet::top();

		default:
			return SinkSet::top();
	}
}

void SinkAnalyzer::record_binding(SyntaxSymbol* symbol, const ExpressionSyntax* value)
{
	Graph* graph = current_graph();
	if (graph == nullptr || symbol == nullptr)
		return;

	const std::int32_t target = declare_symbol(symbol);
	const std::int32_t source = node_for_expression(value);
	alias(*graph, target, source);

	set_origin(symbol, origin_of(value));
}

void SinkAnalyzer::record_store(const ExpressionSyntax* target, const ExpressionSyntax* value)
{
	Graph* graph = current_graph();
	if (graph == nullptr || target == nullptr)
		return;

	const std::int32_t source = node_for_expression(value);
	if (source < 0)
		return;

	// a property or indexator setter is an opaque call until its own summary is
	// consulted; keeping the value on the stack there would be a guess
	const SyntaxKind kind = target->get_kind();

	if (kind == SyntaxKind::IndexatorExpression)
	{
		mark_top(*graph, source);
		return;
	}

	if ((kind == SyntaxKind::MemberAccessExpression || kind == SyntaxKind::IdentifierNameType) && gmt::as<PropertySymbol>(symbol_of(target)) != nullptr)
	{
		mark_top(*graph, source);
		return;
	}

	const std::optional<std::int32_t> container = root_node(target);
	if (container.has_value() && *container >= 0)
		retain(*graph, source, *container);
	else
		mark_top(*graph, source);
}

void SinkAnalyzer::record_invocation(MethodSymbol* callee, std::int32_t receiverNode, const ArgumentsListSyntax* arguments,
	bool extension, std::int32_t result)
{
	Graph* graph = current_graph();
	if (graph == nullptr)
		return;

	gmt::vector<std::int32_t> argumentNodes;
	if (arguments != nullptr)
	{
		for (ArgumentSyntax* argument : arguments->get_arguments())
		{
			if (argument == nullptr)
				continue;

			argumentNodes.push_back(node_for_expression(argument->get_expression()));
		}
	}

	if (callee == nullptr)
	{
		// a delegate or an unresolved callee can keep anything it is given
		mark_top(*graph, receiverNode);

		for (const std::int32_t node : argumentNodes)
			mark_top(*graph, node);

		if (result >= 0)
			mark_top(*graph, result);

		return;
	}

	// a native's sinks come only from its declarations; a published summary is ignored
	if (is_native(callee))
	{
		record_native_invocation(callee, receiverNode, argumentNodes, extension, result);
		return;
	}

	CallSite site;
	site.graph = graph;
	site.callee = callee;
	site.receiver = receiverNode;
	site.result = result;
	site.arguments = std::move(argumentNodes);
	site.extension = extension;

	m_callSites.push_back(std::move(site));
}

void SinkAnalyzer::record_native_invocation(const MethodSymbol* callee, std::int32_t receiverNode,
	const gmt::vector<std::int32_t>& argumentNodes, bool extension, std::int32_t result)
{
	Graph* graph = current_graph();

	const gmt::vector<ParameterSymbol*>& parameters = callee->get_parameters();

	// For a static factory the object under construction is the instance an
	// INSTANCE_BOUNDED parameter is bounded by; for an instance call it is the receiver.
	const std::int32_t instanceNode = receiverNode >= 0 ? receiverNode : result;

	for (std::size_t index = 0; index < argumentNodes.size(); ++index)
	{
		const std::size_t parameterIndex = extension ? index + 1 : index;
		const EscapeContract contract = parameterIndex < parameters.size()
			? parameters[parameterIndex]->get_escape_contract()
			: EscapeContract::GLOBAL;

		switch (contract)
		{
			case EscapeContract::BORROWED_REFERENCE:
			{
				// read-only: neither kept nor aliased by the result
				break;
			}

			case EscapeContract::INSTANCE_BOUNDED:
			{
				// the value is stored into the instance, so it inherits exactly the sinks
				// the instance reaches and nothing else. Without an instance to bound it
				// (no receiver, no result node) it has to be conservative.
				if (instanceNode >= 0)
					retain(*graph, argumentNodes[index], instanceNode);
				else
					mark_top(*graph, argumentNodes[index]);

				break;
			}

			default:
			{
				mark_top(*graph, argumentNodes[index]);
				break;
			}
		}
	}

	if (receiverNode >= 0 && callee->get_instance_escape_contract() != EscapeContract::BORROWED_REFERENCE)
		mark_top(*graph, receiverNode);

	if (result < 0)
		return;

	// a native has no body to read: its result may hand back a parameter, a static or
	// a view into the receiver, so it reaches every sink
	mark_top(*graph, result);
}

void SinkAnalyzer::record_call(const InvokationExpressionSyntax* node)
{
	if (node == nullptr || !in_frame())
		return;

	const ExpressionSyntax* receiver = node->get_previous();
	const ArgumentsListSyntax* arguments = node->get_arguments();

	SyntaxSymbol* bound = symbol_of(node);
	MethodSymbol* callee = bound != nullptr && bound->is_method() ? static_cast<MethodSymbol*>(bound) : nullptr;

	// prefer the implementation that actually runs when the receiver's static type is
	// concrete; only a genuinely open receiver stays virtual
	if (callee != nullptr && callee->get_is_virtual() && receiver != nullptr)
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

	const std::size_t explicitArguments = arguments != nullptr ? arguments->get_arguments().size() : 0;

	bool extension = false;
	if (callee != nullptr && callee->get_linking() == LINK_STATIC && receiver != nullptr)
		extension = callee->get_parameters().size() == explicitArguments + 1;

	const std::int32_t receiverNode = node_for_expression(receiver);
	const std::int32_t result = is_reference_shaped(node) ? node_for_site(node) : -1;

	record_invocation(callee, receiverNode, arguments, extension, result);
}

void SinkAnalyzer::record_construction(const ObjectExpressionSyntax* node)
{
	if (node == nullptr || !in_frame())
		return;

	Graph* graph = current_graph();
	const std::int32_t site = node_for_site(node);

	if (node->is_array_creation())
	{
		// arrays are always materialized by the collector
		mark_top(*graph, site);
		return;
	}

	SyntaxSymbol* bound = symbol_of(node);
	MethodSymbol* constructor = bound != nullptr && bound->is_method() ? static_cast<MethodSymbol*>(bound) : nullptr;
	if (constructor == nullptr)
		return;

	record_invocation(constructor, site, node->get_arguments(), false, site);
}

void SinkAnalyzer::record_return(const ExpressionSyntax* expression)
{
	Graph* graph = current_graph();
	if (graph == nullptr)
		return;

	graph->returnAliases |= origin_of(expression);
}

void SinkAnalyzer::mark_top_expression(const ExpressionSyntax* expression)
{
	if (expression == nullptr)
		return;

	Graph* graph = current_graph();
	if (graph == nullptr)
		return;

	const std::int32_t node = node_for_expression(expression);
	if (node >= 0)
		mark_top(*graph, node);

	switch (expression->get_kind())
	{
		case SyntaxKind::InvokationExpression:
		{
			const auto* invocation = static_cast<const InvokationExpressionSyntax*>(expression);
			mark_top_expression(invocation->get_previous());

			if (invocation->get_arguments() == nullptr)
				break;

			for (ArgumentSyntax* argument : invocation->get_arguments()->get_arguments())
			{
				if (argument != nullptr)
					mark_top_expression(argument->get_expression());
			}

			break;
		}

		case SyntaxKind::ObjectExpression:
		{
			const auto* object = static_cast<const ObjectExpressionSyntax*>(expression);
			if (object->get_arguments() == nullptr)
				break;

			for (ArgumentSyntax* argument : object->get_arguments()->get_arguments())
			{
				if (argument != nullptr)
					mark_top_expression(argument->get_expression());
			}

			break;
		}

		case SyntaxKind::BinaryExpression:
		{
			const auto* binary = static_cast<const BinaryExpressionSyntax*>(expression);
			mark_top_expression(binary->get_left());
			mark_top_expression(binary->get_right());
			break;
		}

		case SyntaxKind::CastExpression:
			mark_top_expression(static_cast<const CastExpressionSyntax*>(expression)->get_expression());
			break;

		default:
			break;
	}
}

void SinkAnalyzer::apply_call_site(const CallSite& site, const gmt::unordered_map<MethodSymbol*, SinkSummary>& summaries)
{
	Graph& graph = *site.graph;

	MethodSymbol* key = summary_key(site.callee);
	const auto summary = key != nullptr ? summaries.find(key) : summaries.end();

	// native bindings have no graph in this pass, so their summary is published on the
	// model; everything else is solved locally
	SinkSummary registered;
	const SinkSummary* found = nullptr;

	if (summary != summaries.end() && summary->second.computed)
	{
		found = &summary->second;
	}
	else
	{
		registered = m_pragmatic.get_sink_summary(site.callee);
		if (registered.computed)
			found = &registered;
	}

	if (found == nullptr || site.callee->get_is_async() || site.callee->get_is_virtual())
	{
		mark_top(graph, site.receiver);

		for (const std::int32_t node : site.arguments)
			mark_top(graph, node);

		mark_top(graph, site.result);
		return;
	}

	const SinkSummary& body = *found;

	auto apply_sinks = [&](std::int32_t value, const SinkSet& sinks)
	{
		if (value < 0 || sinks.empty())
			return;

		if (sinks.has_top())
		{
			mark_top(graph, value);
			return;
		}

		if (sinks.has_receiver())
		{
			if (site.receiver >= 0)
				retain(graph, value, site.receiver);
			else
				mark_top(graph, value);
		}

		for (std::uint32_t index = 0; index < SinkSet::MAX_PARAMETERS; ++index)
		{
			if (!sinks.has_parameter(index))
				continue;

			if (index < site.arguments.size() && site.arguments[index] >= 0 && site.arguments[index] != value)
				retain(graph, value, site.arguments[index]);
			else
				mark_top(graph, value);
		}
	};

	const std::size_t argumentBase = site.extension ? 1 : 0;

	// an extension call's receiver is the callee's parameter 0
	if (site.extension && site.receiver >= 0 && !body.parameters.empty())
		apply_sinks(site.receiver, body.parameters[0]);

	for (std::size_t index = 0; index < site.arguments.size(); ++index)
	{
		const std::size_t parameterIndex = argumentBase + index;
		if (parameterIndex >= body.parameters.size())
		{
			mark_top(graph, site.arguments[index]);
			continue;
		}

		apply_sinks(site.arguments[index], body.parameters[parameterIndex]);
	}

	if (site.receiver >= 0 && !site.extension)
		apply_sinks(site.receiver, body.receiver);

	if (site.result < 0)
		return;

	const SinkSet& aliases = body.returnAliases;
	if (aliases.has_top())
		mark_top(graph, site.result);

	if (aliases.has_receiver())
	{
		if (site.receiver >= 0)
			alias(graph, site.result, site.receiver);
		else
			mark_top(graph, site.result);
	}

	for (std::uint32_t index = 0; index < SinkSet::MAX_PARAMETERS; ++index)
	{
		if (!aliases.has_parameter(index))
			continue;

		if (index < site.arguments.size() && site.arguments[index] >= 0)
			alias(graph, site.result, site.arguments[index]);
		else
			mark_top(graph, site.result);
	}
}

void SinkAnalyzer::reset_graph(Graph& graph)
{
	for (std::size_t index = 0; index < graph.sinks.size(); ++index)
		graph.sinks[index] = graph.topSeeds[index] ? SinkSet::top() : SinkSet::none();

	graph.dependents = graph.baseDependents;
}

void SinkAnalyzer::propagate(Graph& graph)
{
	gmt::vector<std::int32_t> work;
	work.reserve(graph.sinks.size());

	for (std::size_t index = 0; index < graph.sinks.size(); ++index)
	{
		if (!graph.sinks[index].empty())
			work.push_back(static_cast<std::int32_t>(index));
	}

	while (!work.empty())
	{
		const std::int32_t container = work.back();
		work.pop_back();

		for (const std::int32_t value : graph.dependents[static_cast<std::size_t>(container)])
		{
			if (value < 0 || value >= static_cast<std::int32_t>(graph.sinks.size()))
				continue;

			const SinkSet merged = graph.sinks[static_cast<std::size_t>(value)]
				| graph.sinks[static_cast<std::size_t>(container)];

			if (merged == graph.sinks[static_cast<std::size_t>(value)])
				continue;

			graph.sinks[static_cast<std::size_t>(value)] = merged;
			work.push_back(value);
		}
	}
}

bool SinkAnalyzer::same_summary(const SinkSummary& left, const SinkSummary& right)
{
	if (left.computed != right.computed || left.parameters.size() != right.parameters.size())
		return false;

	for (std::size_t index = 0; index < left.parameters.size(); ++index)
	{
		if (left.parameters[index] != right.parameters[index])
			return false;
	}

	return left.receiver == right.receiver && left.returnAliases == right.returnAliases;
}

SinkSummary SinkAnalyzer::derive_summary(const Graph& graph) const
{
	SinkSummary summary;
	summary.computed = graph.method != nullptr;
	if (graph.method == nullptr)
		return summary;

	const gmt::vector<ParameterSymbol*>& parameters = graph.method->get_parameters();
	summary.parameters.assign(parameters.size(), SinkSet::none());

	if (graph.async || graph.bodyless)
	{
		for (SinkSet& parameter : summary.parameters)
			parameter = SinkSet::top();

		summary.receiver = SinkSet::top();
		summary.returnAliases = SinkSet::top();
		return summary;
	}

	for (std::size_t index = 0; index < parameters.size(); ++index)
	{
		const auto node = graph.symbols.find(parameters[index]);
		summary.parameters[index] = node != graph.symbols.end()
			? graph.sinks[static_cast<std::size_t>(node->second)]
			: SinkSet::top();
	}

	if (graph.instance && graph.receiver >= 0)
		summary.receiver = graph.sinks[static_cast<std::size_t>(graph.receiver)];

	summary.returnAliases = graph.returnAliases;
	return summary;
}

void SinkAnalyzer::solve()
{
	gmt::unordered_map<MethodSymbol*, SinkSummary> summaries;

	for (const gmt::unique_ptr<Graph>& graphPtr : m_graphs)
	{
		const Graph& graph = *graphPtr;

		SinkSummary summary;
		summary.computed = graph.method != nullptr;

		if (graph.method != nullptr)
			summary.parameters.assign(graph.method->get_parameters().size(), SinkSet::none());

		summaries[graph.method] = std::move(summary);
	}

	// a summary travels at most one call edge per iteration, so the longest chain
	// bounds the useful iteration count; a pass that does not settle is published as
	// TOP rather than as an under-approximation
	const std::int32_t maxIterations = static_cast<std::int32_t>(m_graphs.size()) + 8;
	bool converged = false;

	for (std::int32_t iteration = 0; iteration < maxIterations; ++iteration)
	{
		for (const gmt::unique_ptr<Graph>& graphPtr : m_graphs)
			reset_graph(*graphPtr);

		for (const CallSite& site : m_callSites)
			apply_call_site(site, summaries);

		for (const gmt::unique_ptr<Graph>& graphPtr : m_graphs)
			propagate(*graphPtr);

		bool changed = false;

		for (const gmt::unique_ptr<Graph>& graphPtr : m_graphs)
		{
			const Graph& graph = *graphPtr;
			if (graph.method == nullptr)
				continue;

			SinkSummary next = derive_summary(graph);
			SinkSummary& previous = summaries[graph.method];

			if (same_summary(previous, next))
				continue;

			previous = std::move(next);
			changed = true;
		}

		if (!changed)
		{
			converged = true;
			break;
		}
	}

	if (!converged)
	{
		for (auto& [method, summary] : summaries)
		{
			if (method == nullptr)
				continue;

			summary.parameters.assign(method->get_parameters().size(), SinkSet::top());
			summary.receiver = SinkSet::top();
			summary.returnAliases = SinkSet::top();
		}
	}

	for (const auto& [method, summary] : summaries)
	{
		if (method != nullptr)
			m_pragmatic.set_sink_summary(method, summary);
	}
}

void SinkAnalyzer::visit_function_declaration(const FunctionDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	enter_declaration(lookup_symbol<MethodSymbol>(node), node->get_body());
	SyntaxVisitor::visit_function_declaration(node);
	leave_method();
}

void SinkAnalyzer::visit_operator_declaration(const OperatorDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	enter_declaration(lookup_symbol<MethodSymbol>(node), node->get_body());
	SyntaxVisitor::visit_operator_declaration(node);
	leave_method();
}

void SinkAnalyzer::visit_constructor_declaration(const ConstructorDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	enter_declaration(lookup_symbol<MethodSymbol>(node), node->get_body());
	SyntaxVisitor::visit_constructor_declaration(node);
	leave_method();
}

void SinkAnalyzer::visit_accessor_declaration(const AccessorDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	enter_declaration(lookup_symbol<MethodSymbol>(node), node->get_body());
	SyntaxVisitor::visit_accessor_declaration(node);
	leave_method();
}

void SinkAnalyzer::visit_lambda_expression(const LambdaExpressionSyntax* node)
{
	if (node == nullptr)
		return;

	MethodSymbol* method = nullptr;
	if (node->get_parameters() != nullptr)
	{
		SyntaxSymbol* bound = symbol_of(node->get_parameters());
		if (bound != nullptr && bound->is_method())
			method = static_cast<MethodSymbol*>(bound);
	}

	enter_method(method, node);
	SyntaxVisitor::visit_lambda_expression(node);
	leave_method();
}

void SinkAnalyzer::visit_variable_statement(const VariableStatementSyntax* node)
{
	if (node == nullptr)
		return;

	SyntaxSymbol* symbol = symbol_of(node);
	const ExpressionSyntax* value = node->get_expression();

	if (symbol != nullptr)
	{
		declare_symbol(symbol);

		if (value != nullptr)
			record_binding(symbol, value);
	}

	SyntaxVisitor::visit_variable_statement(node);
}

void SinkAnalyzer::visit_binary_expression(const BinaryExpressionSyntax* node)
{
	if (node == nullptr)
		return;

	const bool assignment = node->get_operator_token().get_type() == TokenType::AssignOperator;
	const ExpressionSyntax* target = node->get_left();
	const ExpressionSyntax* value = node->get_right();

	if (assignment && target != nullptr && value != nullptr)
	{
		const SyntaxKind kind = target->get_kind();

		if (kind == SyntaxKind::IdentifierNameType)
		{
			SyntaxSymbol* symbol = symbol_of(target);
			if (symbol != nullptr)
			{
				if (symbol->is_member())
					record_store(target, value);
				else
					record_binding(symbol, value);
			}
		}
		else if (kind == SyntaxKind::MemberAccessExpression || kind == SyntaxKind::IndexatorExpression)
		{
			record_store(target, value);
		}
	}

	SyntaxVisitor::visit_binary_expression(node);
}

void SinkAnalyzer::visit_invokation_expression(const InvokationExpressionSyntax* node)
{
	if (node == nullptr)
		return;

	record_call(node);
	SyntaxVisitor::visit_invokation_expression(node);
}

void SinkAnalyzer::visit_object_creation_expression(const ObjectExpressionSyntax* node)
{
	if (node == nullptr)
		return;

	record_construction(node);
	SyntaxVisitor::visit_object_creation_expression(node);
}

void SinkAnalyzer::visit_return_statement(const ReturnStatementSyntax* node)
{
	if (node == nullptr)
		return;

	record_return(node->get_expression());
	SyntaxVisitor::visit_return_statement(node);
}

void SinkAnalyzer::visit_throw_statement(const ThrowStatementSyntax* node)
{
	if (node == nullptr)
		return;

	mark_top_expression(node->get_expression());
	SyntaxVisitor::visit_throw_statement(node);
}