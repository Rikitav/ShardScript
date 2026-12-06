#include <shard/pragmatic/LayoutGenerator.hpp>

#include "LocalType.hpp"

#include <shard/parsing/SyntaxKind.hpp>
#include <shard/parsing/SyntaxTree.hpp>

#include <shard/parsing/nodes/members/AccessorDeclarationSyntax.hpp>
#include <shard/parsing/nodes/members/FunctionDeclarationSyntax.hpp>
#include <shard/parsing/nodes/members/OperatorDeclarationSyntax.hpp>
#include <shard/parsing/nodes/members/ConstructorDeclarationSyntax.hpp>
#include <shard/parsing/nodes/members/StructDeclarationSyntax.hpp>


#include <shard/parsing/nodes/expressions/LambdaExpressionSyntax.hpp>

#include <shard/semantic/symbols/AccessorSymbol.hpp>
#include <shard/semantic/symbols/ConstructorSymbol.hpp>
#include <shard/semantic/symbols/FieldSymbol.hpp>
#include <shard/semantic/symbols/MethodSymbol.hpp>
#include <shard/semantic/symbols/ParameterSymbol.hpp>
#include <shard/semantic/symbols/StructSymbol.hpp>

#include <gmt/Containers.hpp>
#include <gmt/InlineVector.hpp>

using namespace shard;

LayoutGenerator::LayoutGenerator(SemanticModel& model, PragmaticModel& pragmatic, DiagnosticsContext& diagnostics)
	: SemanticVisitor(model, diagnostics)
	, m_pragmatic(pragmatic)
{
}

void LayoutGenerator::analyze(SyntaxTree& tree)
{
	visit_syntax_tree(tree);
}

void LayoutGenerator::build_frame(MethodSymbol* method)
{
	if (method == nullptr)
		return;

	SemanticModel& model = get_model();
	FrameLayout& layout = m_pragmatic.get_or_create_frame_layout(method);

	// the pass may run again over a tree that only grew: an interactive line is
	// appended and the whole tree is re-analyzed. Rebuild from the current node
	// list instead of appending a second copy of every slot.
	layout.reset_arguments();
	layout.reset_variables();

	gmt::inline_vector<StructSymbol*, 4> argumentTypes;
	if (method->get_linking() == LINK_INSTANCE)
	{
		// the receiver slot carries the owning type; accessors are parented to
		// their property, so walk to the enclosing type. Top-level functions
		// own no type and pass a null receiver
		StructSymbol* receiverType = nullptr;
		const SyntaxSymbol* parent = method->get_parent();
		while (parent != nullptr)
		{
			if (parent->is_type())
			{
				receiverType = gmt::as<StructSymbol>(parent);
				break;
			}

			parent = parent->get_parent();
		}

		argumentTypes.push_back(receiverType);
	}

	for (ParameterSymbol* parameter : method->get_parameters())
		argumentTypes.push_back(parameter->get_type());

	for (StructSymbol* argumentType : argumentTypes.get_vector())
		layout.add_argument(argumentType);

	const std::uint16_t argumentCount = static_cast<std::uint16_t>(argumentTypes.get_vector().size());
	layout.set_argument_count(argumentCount);

	gmt::inline_vector<const TypeShape*, 8> argumentShapes;
	for (StructSymbol* argumentType : argumentTypes.get_vector())
	{
		if (argumentType == nullptr)
		{
			argumentShapes.push_back(nullptr);
			continue;
		}

		// an open declaration keeps a null placeholder for slots that still name a
		// type parameter; each instantiation re-resolves them
		TypeShape* shape = model.contains_type_parameter(argumentType)
			? nullptr
			: m_pragmatic.find_or_create_type_shape(model, argumentType);

		argumentShapes.push_back(shape);
	}

	gmt::inline_vector<const TypeShape*, 8> variableShapes;

	// hand the resolved shapes to the frame layout so materializing a frame
	// never has to look them up again
	auto publish_shapes = [&]()
	{
		layout.set_argument_shapes(gmt::vector<const TypeShape*>(argumentShapes.get_vector().begin(), argumentShapes.get_vector().end()));
		layout.set_variable_shapes(gmt::vector<const TypeShape*>(variableShapes.get_vector().begin(), variableShapes.get_vector().end()));
	};

	const gmt::vector<SyntaxSymbol*>* order = m_pragmatic.get_local_order(method);
	if (order == nullptr)
	{
		publish_shapes();
		layout.set_locals_bytes(layout.compute_locals_bytes(argumentShapes.get_vector(), variableShapes.get_vector()));
		return;
	}

	for (SyntaxSymbol* local : *order)
	{
		if (local == nullptr)
			continue;

		// parameters are caller-owned argument slots, not variable slots
		if (local->get_kind() == SyntaxKind::Parameter)
			continue;

		PlacementVerdict verdict = m_pragmatic.get_local_verdict(method, local);
		StructSymbol* localType = local_type(local);

		std::uint16_t variableIndex = layout.add_variable(localType, verdict);
		m_pragmatic.set_local_slot(method, local, argumentCount + variableIndex);

		TypeShape* shape = nullptr;
		if (localType != nullptr && !model.contains_type_parameter(localType))
			shape = m_pragmatic.find_or_create_type_shape(model, localType);

		variableShapes.push_back(shape);
	}

	publish_shapes();
	layout.set_locals_bytes(layout.compute_locals_bytes(argumentShapes.get_vector(), variableShapes.get_vector()));
}

void LayoutGenerator::visit_function_declaration(const FunctionDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	MethodSymbol* symbol = lookup_symbol<MethodSymbol>(node);
	if (symbol == nullptr)
		return;


	build_frame(symbol);

	SyntaxVisitor::visit_function_declaration(node);
}

void LayoutGenerator::visit_operator_declaration(const OperatorDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	MethodSymbol* symbol = lookup_symbol<MethodSymbol>(node);
	if (symbol == nullptr)
		return;

	build_frame(symbol);

	SyntaxVisitor::visit_operator_declaration(node);
}

void LayoutGenerator::visit_constructor_declaration(const ConstructorDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	ConstructorSymbol* symbol = lookup_symbol<ConstructorSymbol>(node);
	if (symbol == nullptr)
		return;

	build_frame(symbol);

	SyntaxVisitor::visit_constructor_declaration(node);
}

void LayoutGenerator::visit_lambda_expression(const LambdaExpressionSyntax* node)
{
	if (node == nullptr)
		return;

	// the anonymous method symbol is bound to the lambda's parameters list node
	MethodSymbol* symbol = nullptr;
	if (!(node->get_parameters() == nullptr))
	{
		SyntaxSymbol* bound = get_symbol_table().lookup_symbol(node->get_parameters());
		if (bound != nullptr && bound->is_method())
			symbol = static_cast<MethodSymbol*>(bound);
	}

	build_frame(symbol);

	SyntaxVisitor::visit_lambda_expression(node);
}

void LayoutGenerator::visit_accessor_declaration(const AccessorDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	AccessorSymbol* symbol = lookup_symbol<AccessorSymbol>(node);
	if (symbol != nullptr)
		build_frame(symbol);
}

void LayoutGenerator::visit_struct_declaration(const StructDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	SyntaxVisitor::visit_struct_declaration(node);

	// synthesized constructors own no ConstructorDeclaration node, so no
	// visitor ever reaches them; their frame is field initializers over the
	// receiver only. The symbol-to-node map keeps the first binding, which
	// for them is an arbitrary construction site, not a declaration
	StructSymbol* symbol = lookup_symbol<StructSymbol>(node);
	if (symbol == nullptr)
		return;

	// a payload that is a C value owns no counted slot, so nothing it held could be
	// finalized through the collector: rejected here, where the layout is known
	if (m_pragmatic.is_native_layout(symbol))
	{
		for (MethodSymbol* method : symbol->methods)
		{
			if (method != nullptr && method->get_name() == L"drop")
			{
				get_diagnostics().report_error(node->get_location(), L"'drop' needs a reference type");
				break;
			}
		}
	}

	for (ConstructorSymbol* constructor : symbol->constructors)
	{
		if (constructor == nullptr)
			continue;

		const SyntaxNode* declaration = get_symbol_table().lookup_node(constructor);
		if (declaration != nullptr && declaration->get_kind() == SyntaxKind::ConstructorDeclaration)
			continue;

		build_frame(constructor);
	}
}
