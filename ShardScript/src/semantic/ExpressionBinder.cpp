#include <shard/semantic/ExpressionBinder.hpp>

#include <shard/parsing/SyntaxKind.hpp>
#include <shard/lexical/SyntaxFacts.hpp>

#include <shard/semantic/SemanticModel.hpp>
#include <shard/semantic/SemanticScope.hpp>
#include <shard/semantic/symbols/ArrayTypeSymbol.hpp>
#include <shard/semantic/symbols/ConstructorSymbol.hpp>
#include <shard/semantic/symbols/FieldSymbol.hpp>
#include <shard/semantic/symbols/IndexatorSymbol.hpp>
#include <shard/semantic/symbols/LeftDenotationSymbol.hpp>
#include <shard/semantic/symbols/MethodSymbol.hpp>
#include <shard/semantic/symbols/NamespaceSymbol.hpp>
#include <shard/semantic/symbols/ParameterSymbol.hpp>
#include <shard/semantic/symbols/PropertySymbol.hpp>
#include <shard/semantic/symbols/StructSymbol.hpp>
#include <shard/semantic/symbols/TypeParameterSymbol.hpp>
#include <shard/semantic/symbols/VariableSymbol.hpp>

#include <gmt/Concat.hpp>
#include <gmt/Containers.hpp>

#include <gmt/InlineVector.hpp>

using namespace shard;

namespace
{
	bool is_overloadable_declaration(SyntaxKind kind)
	{
		switch (kind)
		{
			case SyntaxKind::FunctionDeclaration:
			case SyntaxKind::ConstructorDeclaration:
			case SyntaxKind::AccessorDeclaration:
			case SyntaxKind::OperatorDeclaration:
				return true;

			default:
				return false;
		}
	}
}

// walks a bound body and gathers the expressions of its value-returning
// return statements, without side effects
class ExpressionBinder::return_expression_collector final : public SyntaxVisitor
{
	std::pmr::vector<const ExpressionSyntax*>& m_expressions;

public:
	explicit return_expression_collector(std::pmr::vector<const ExpressionSyntax*>& expressions)
		: m_expressions(expressions)
	{ }

	void visit_return_statement(const ReturnStatementSyntax* node) override
	{
		if (!(node->get_expression() == nullptr))
			m_expressions.push_back(node->get_expression());

		SyntaxVisitor::visit_return_statement(node);
	}
};

ExpressionBinder::ExpressionBinder(SemanticModel& model, DiagnosticsContext& diagnostics)
	: SemanticVisitor(model, diagnostics), m_factory(&model.get_table()) { }

void ExpressionBinder::visit_expression(const ExpressionSyntax* expression)
{
	if (expression != nullptr)
		expression->accept(*this);
}

void ExpressionBinder::set_expression_type(const ExpressionSyntax* expression, StructSymbol* type)
{
	get_model().set_expression_type(expression, type);
}

StructSymbol* ExpressionBinder::get_expression_type(const ExpressionSyntax* expression)
{
	return get_model().get_expression_type(expression);
}

void ExpressionBinder::enter_translation_unit_scope(const TranslationUnitSyntax* unit, bool reportErrors)
{
	push_scope(nullptr);

	for (UsingDirectiveSyntax* const& directive : unit->get_usings())
	{
		if (reportErrors)
		{
			visit_using_directive(directive);
		}
		else if (directive != nullptr)
		{
			NamespaceSymbol* symbol = find_namespace_by_name(directive->get_qualifier());
			if (symbol != nullptr)
				import_namespace(directive, symbol, false);
		}
	}

	if (unit->has_namespace())
	{
		NamespaceSymbol* symbol = find_namespace_by_name(unit->get_namespace()->get_qualifier());
		if (symbol != nullptr)
		{
			push_scope(symbol);
			get_current_scope()->set_namespace(symbol);
		}
	}

	for (MemberDeclarationSyntax* const& member : unit->get_members())
	{
		SyntaxSymbol* symbol = get_symbol_table().lookup_symbol(member);
		if (symbol != nullptr)
			declare(symbol);
	}
}

void ExpressionBinder::leave_translation_unit_scope(const TranslationUnitSyntax* unit)
{
	if (unit->has_namespace())
	{
		NamespaceSymbol* symbol = find_namespace_by_name(unit->get_namespace()->get_qualifier());
		if (symbol != nullptr)
			pop_scope();
	}

	pop_scope();
}

void ExpressionBinder::visit_translation_unit(const TranslationUnitSyntax* node)
{
	enter_translation_unit_scope(node, true);

	for (MemberDeclarationSyntax* const& member : node->get_members())
		member->accept(*this);

	// lambdas still pending at this point never met an inferring point:
	// strict typing requires an explicit signature or a target delegate type
	for (const LambdaExpressionSyntax* pending : m_pendingLambdas)
		get_diagnostics().report_error(pending->get_location(), L"Cannot infer lambda parameter types: specify parameter types explicitly or provide a target delegate type");

	leave_translation_unit_scope(node);
}

void ExpressionBinder::visit_using_directive(const UsingDirectiveSyntax* node)
{
	NamespaceSymbol* symbol = find_namespace_by_name(node->get_qualifier());
	if (symbol == nullptr)
	{
		get_diagnostics().report_error(node->get_location(), gmt::wconcat(L"Namespace '", node->get_qualifier_string(), L"' was not found"));
		return;
	}

	if (node != nullptr)
		import_namespace(node, symbol, true);
}

void ExpressionBinder::import_namespace(const UsingDirectiveSyntax* node, NamespaceSymbol* namespaceSymbol, bool reportErrors)
{
	SemanticScope* scope = get_current_scope();
	if (scope->get_imported_namespaces().count(namespaceSymbol) != 0)
	{
		if (reportErrors)
			get_diagnostics().report_error(node->get_location(), L"Namespace is already imported");

		return;
	}

	scope->add_imported_namespace(namespaceSymbol);

	for (SyntaxSymbol* member : namespaceSymbol->members)
	{
		if (member == nullptr)
			continue;

		SyntaxSymbol* existing = scope->find_local(member->get_name_reference());
		if (existing != nullptr && existing != member)
		{
			bool overloadablePair = is_overloadable_declaration(existing->get_kind()) && is_overloadable_declaration(member->get_kind());
			if (overloadablePair)
			{
				scope->declare_symbol(member);
				continue;
			}

			bool isVariable = existing->get_kind() == SyntaxKind::VariableStatement;
			bool isParameter = existing->get_kind() == SyntaxKind::Parameter;
			if (!isVariable && !isParameter)
				m_ambiguousNames.insert(member->get_name());

			continue;
		}

		scope->declare_symbol(member);
	}
}

bool ExpressionBinder::is_ambiguous_name(std::wstring_view name) const
{
	return m_ambiguousNames.count(name) != 0;
}

NamespaceSymbol* ExpressionBinder::find_namespace_by_name(std::span<const SyntaxToken> name)
{
	NamespaceSymbol* current = get_symbol_table().get_root_namespace();
	for (const SyntaxToken& token : name)
	{
		NamespaceSymbol* next = current->lookup(token.get_lexeme());
		if (next == nullptr)
			return nullptr;

		current = next;
	}

	return current;
}

void ExpressionBinder::visit_type_declaration(const TypeDeclarationSyntax* node)
{
	StructSymbol* symbol = lookup_symbol<StructSymbol>(node);
	if (symbol == nullptr)
		return;

	push_scope(symbol);

	for (MemberDeclarationSyntax* const& member : node->get_members())
	{
		SyntaxSymbol* memberSymbol = get_symbol_table().lookup_symbol(member);
		if (memberSymbol != nullptr)
			get_current_scope()->declare_symbol(memberSymbol);
	}

	for (MemberDeclarationSyntax* const& member : node->get_members())
		member->accept(*this);

	pop_scope();
}

void ExpressionBinder::visit_struct_declaration(const StructDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	visit_type_declaration(node);
}

void ExpressionBinder::visit_interface_declaration(const InterfaceDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	visit_type_declaration(node);
}

void ExpressionBinder::visit_enum_declaration(const EnumDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	StructSymbol* symbol = lookup_symbol<StructSymbol>(node);
	if (symbol == nullptr)
		return;

	push_scope(symbol);

	for (EnumFieldDeclarationSyntax* const& field : node->get_fields())
	{
		SyntaxSymbol* fieldSymbol = get_symbol_table().lookup_symbol(field);
		if (fieldSymbol != nullptr)
			get_current_scope()->declare_symbol(fieldSymbol);
	}

	pop_scope();
}

void ExpressionBinder::visit_constructor_declaration(const ConstructorDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	ConstructorSymbol* symbol = lookup_symbol<ConstructorSymbol>(node);
	if (symbol == nullptr)
		return;

	const SyntaxSymbol* parent = symbol->get_parent();
	if ((parent == nullptr) || !parent->is_type())
		return;

	if ((node->get_body() == nullptr))
		return;

	push_scope(symbol);

	SemanticScope* scope = get_current_scope();

	for (TypeParameterSymbol* typeParameter : symbol->get_type_parameters())
		scope->declare_symbol(typeParameter);

	if (symbol->get_linking() == LINK_INSTANCE)
	{
		StructSymbol* ownerType = gmt::as<StructSymbol>(parent);
		scope->declare_symbol(m_factory.create_parameter(L"this", symbol, ownerType));
	}

	for (ParameterSymbol* parameter : symbol->get_parameters())
		scope->declare_symbol(parameter);

	node->get_body()->accept(*this);
	pop_scope();
}

void ExpressionBinder::visit_function_declaration(const FunctionDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	if (m_boundFunctions.count(node) != 0 || m_bindingFunctions.count(node) != 0)
		return;

	MethodSymbol* symbol = lookup_symbol<MethodSymbol>(node);
	if (symbol == nullptr)
		return;

	m_bindingFunctions.insert(node);

	const SyntaxSymbol* parent = symbol->get_parent();
	bool instanceInType = parent != nullptr && parent->is_type() && symbol->get_linking() == LINK_INSTANCE;

	push_scope(symbol);

	SemanticScope* scope = get_current_scope();

	for (TypeParameterSymbol* typeParameter : symbol->get_type_parameters())
		scope->declare_symbol(typeParameter);

	if (instanceInType)
	{
		StructSymbol* ownerType = gmt::as<StructSymbol>(parent);
		scope->declare_symbol(m_factory.create_parameter(L"this", symbol, ownerType));
	}

	for (ParameterSymbol* parameter : symbol->get_parameters())
		scope->declare_symbol(parameter);

	// bodyless members (interface methods) have nothing to bind
	if (!(node->get_body() == nullptr))
	{
		node->get_body()->accept(*this);

		if ((symbol->get_return_type() == nullptr) && (node->get_return_type() == nullptr) && node->get_body()->get_kind() == SyntaxKind::StatementsBlock)
		{
			StructSymbol* inferred = infer_return_type_from_body(node->get_body());
			if (inferred == nullptr)
				inferred = get_symbol_table().get_void_primitive();

			symbol->set_return_type(inferred);
		}
	}

	pop_scope();

	m_bindingFunctions.erase(node);
	m_boundFunctions.insert(node);
}

void ExpressionBinder::visit_operator_declaration(const OperatorDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	MethodSymbol* symbol = lookup_symbol<MethodSymbol>(node);
	if (symbol == nullptr)
		return;

	const SyntaxSymbol* parent = symbol->get_parent();
	if (parent == nullptr)
	{
		get_diagnostics().report_error(node->get_location(), L"Cannot find parent node of operator.");
		return;
	}

	const gmt::vector<ParameterSymbol*>& parameters = symbol->get_parameters();

	push_scope(symbol);

	if (symbol->get_linking() == LINK_INSTANCE && parent->is_type())
	{
		StructSymbol* ownerType = gmt::as<StructSymbol>(parent);
		get_current_scope()->declare_symbol(m_factory.create_parameter(L"this", symbol, ownerType));
	}

	for (ParameterSymbol* parameter : parameters)
		get_current_scope()->declare_symbol(parameter);

	if ((node->get_body() == nullptr))
	{
		pop_scope();
		return;
	}

	node->get_body()->accept(*this);

	if (node->get_operator_token().get_type() == TokenType::Delimeter)
	{
		bool hasSingleParameter = parameters.size() == 1;
		if (!hasSingleParameter || parameters[0]->get_type() != get_symbol_table().get_string_primitive())
			get_diagnostics().report_error(node->get_location(), L"Access operator ('.') parameter must be of type 'string'");
	}

	pop_scope();
}

void ExpressionBinder::visit_field_declaration(const FieldDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	FieldSymbol* symbol = lookup_symbol<FieldSymbol>(node);
	const ExpressionSyntax* initializer = node->get_expression();
	if ((symbol == nullptr) || (initializer == nullptr))
		return;

	StructSymbol* returnType = symbol->get_return_type();
	if (returnType == nullptr)
	{
		get_diagnostics().report_error(node->get_location(), L"Field return type not resolved");
		return;
	}

	LeftDenotationSymbol* denotation = get_symbol_table().emplace<LeftDenotationSymbol>(returnType, symbol);
	push_scope(denotation);
	visit_expression(initializer);
	pop_scope();

	StructSymbol* initializerType = get_expression_type(initializer);
	if (initializerType == nullptr)
	{
		get_diagnostics().report_error(node->get_location(), L"Field initializer expression type could not be determined");
		return;
	}

	TextLocation location = node->get_location();
	SemanticModel& model = get_model();

	if (!model.is_assignable_to(returnType, initializerType))
	{
		get_diagnostics().report_error(location, gmt::wconcat(L"Field initializer type mismatch: expected '", model.get_type_display_name(returnType), L"' but got '", model.get_type_display_name(initializerType), L"'"));
		return;
	}

	record_conversion(initializer, returnType, initializerType);
}

void ExpressionBinder::visit_property_declaration(const PropertyDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	PropertySymbol* symbol = lookup_symbol<PropertySymbol>(node);
	if (symbol == nullptr)
		return;

	if (!(symbol->get_parent() == nullptr) && !symbol->get_parent()->is_type())
		return;

	StructSymbol* returnType = symbol->get_return_type();
	const ExpressionSyntax* initializer = node->get_expression();

	if (returnType == get_symbol_table().get_void_primitive())
		get_diagnostics().report_error(node->get_location(), gmt::wconcat(L"Property '", node->get_identifier().get_lexeme(), L"' must have return value"));

	if (initializer != nullptr)
	{
		if (returnType == nullptr)
		{
			visit_expression(initializer);
		}
		else
		{
			LeftDenotationSymbol* denotation = get_symbol_table().emplace<LeftDenotationSymbol>(returnType, symbol);
			push_scope(denotation);
			visit_expression(initializer);
			pop_scope();
		}
	}

	if (initializer != nullptr && returnType != nullptr)
	{
		StructSymbol* initializerType = get_expression_type(initializer);
		if (initializerType != nullptr && get_model().is_assignable_to(returnType, initializerType))
			record_conversion(initializer, returnType, initializerType);
	}

	push_scope(symbol);

	if (!(node->get_getter() == nullptr))
		visit_accessor_declaration(node->get_getter());

	if (!(node->get_setter() == nullptr))
		visit_accessor_declaration(node->get_setter());

	pop_scope();
}

void ExpressionBinder::visit_indexator_declaration(const IndexatorDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	IndexatorSymbol* symbol = lookup_symbol<IndexatorSymbol>(node);
	if (symbol == nullptr)
		return;

	if (symbol->get_return_type() == get_symbol_table().get_void_primitive())
		get_diagnostics().report_error(node->get_location(), L"Indexator must have return value");

	push_scope(symbol);

	if (!(node->get_getter() == nullptr))
		visit_accessor_declaration(node->get_getter());

	if (!(node->get_setter() == nullptr))
		visit_accessor_declaration(node->get_setter());

	pop_scope();
}

void ExpressionBinder::visit_accessor_declaration(const AccessorDeclarationSyntax* node)
{
	if (node == nullptr)
		return;

	AccessorSymbol* symbol = lookup_symbol<AccessorSymbol>(node);
	if (symbol == nullptr)
		return;

	push_scope(symbol);

	const SyntaxSymbol* parent = symbol->get_parent();
	if ((parent == nullptr) || !parent->is_member())
	{
		pop_scope();
		return;
	}

	const SyntaxSymbol* owner = parent->get_parent();
	bool isInstanceMember = symbol->get_linking() == LINK_INSTANCE && owner != nullptr;
	if (isInstanceMember && owner->is_type())
	{
		StructSymbol* ownerType = gmt::as<StructSymbol>(owner);
		get_current_scope()->declare_symbol(m_factory.create_parameter(L"this", symbol, ownerType));
	}

	for (ParameterSymbol* parameter : symbol->get_parameters())
		get_current_scope()->declare_symbol(parameter);

	if (!(node->get_body() == nullptr))
		node->get_body()->accept(*this);

	pop_scope();
}

void ExpressionBinder::visit_variable_statement(const VariableStatementSyntax* node)
{
	if (node == nullptr)
		return;

	VariableSymbol* symbol = lookup_symbol<VariableSymbol>(node);
	if (symbol == nullptr)
		return;

	const ExpressionSyntax* expression = node->get_expression();
	StructSymbol* symbolType = symbol->get_type();
	SemanticModel& model = get_model();

	get_current_scope()->declare_symbol(symbol);

	if (expression != nullptr)
	{
		LeftDenotationSymbol* denotation = get_symbol_table().emplace<LeftDenotationSymbol>(symbolType, symbol);
		push_scope(denotation);
		visit_expression(expression);
		pop_scope();
	}

	if (expression == nullptr)
		return;

	StructSymbol* expressionType = get_expression_type(expression);
	if (expressionType == nullptr)
		return;

	if (model.is_null_type(expressionType))
	{
		if (symbolType == nullptr)
		{
			get_diagnostics().report_error(node->get_location(), L"Cannot infer a type from 'null'; annotate the variable");
			return;
		}

		if (!model.is_assignable_to(symbolType, expressionType))
		{
			get_diagnostics().report_error(node->get_location(), gmt::wconcat(L"Cannot assign 'null' to non-nullable type '", model.get_type_display_name(symbolType), L"'"));
			return;
		}

		record_conversion(expression, symbolType, expressionType);
		return;
	}

	if (symbolType == nullptr)
	{
		symbol->set_type(expressionType);
		return;
	}

	if (!model.is_assignable_to(symbolType, expressionType))
	{
		get_diagnostics().report_error(node->get_location(), gmt::wconcat(L"Type mismatch: expected '", model.get_type_display_name(symbolType), L"' but got '", model.get_type_display_name(expressionType), L"'"));
		return;
	}

	record_conversion(expression, symbolType, expressionType);
}

StructSymbol* ExpressionBinder::infer_return_type_from_body(const BlockSyntax* body)
{
	gmt::inline_vector<const ExpressionSyntax*, 4> returns;
	return_expression_collector collector(returns.get_vector());
	body->accept(collector);

	for (const ExpressionSyntax* expression : returns.get_vector())
	{
		StructSymbol* expressionType = get_expression_type(expression);
		if ((expressionType == nullptr) || get_model().is_null_type(expressionType))
			continue;

		return expressionType;
	}

	return nullptr;
}

SyntaxSymbol* ExpressionBinder::find_target_return_owner()
{
	for (SemanticScope* scope = get_current_scope(); scope != nullptr; scope = scope->get_parent())
	{
		SyntaxSymbol* owner = scope->get_owner();
		if (owner == nullptr)
			continue;

		switch (owner->get_kind())
		{
			case SyntaxKind::FunctionDeclaration:
			case SyntaxKind::OperatorDeclaration:
			case SyntaxKind::ConstructorDeclaration:
			case SyntaxKind::AccessorDeclaration:
			case SyntaxKind::FieldDeclaration:
			case SyntaxKind::PropertyDeclaration:
			case SyntaxKind::IndexatorDeclaration:
				return owner;

			default:
				break;
		}
	}

	return nullptr;
}

bool ExpressionBinder::is_pending_return_inference(SyntaxSymbol* owner)
{
	if (owner == nullptr || owner->get_kind() != SyntaxKind::FunctionDeclaration)
		return false;

	const SyntaxNode* decl = get_symbol_table().lookup_node(owner);
	if (decl == nullptr)
		return true; // anonymous lambda method

	if (decl->get_kind() != SyntaxKind::FunctionDeclaration)
		return false;

	return static_cast<const FunctionDeclarationSyntax*>(decl)->get_return_type() == nullptr;
}

void ExpressionBinder::ensure_method_return_type(MethodSymbol* method)
{
	if (method == nullptr || method->get_return_type() != nullptr)
		return;

	const SyntaxNode* decl = get_symbol_table().lookup_node(method);
	if (decl == nullptr || decl->get_kind() != SyntaxKind::FunctionDeclaration)
		return;

	const FunctionDeclarationSyntax* fnNode = static_cast<const FunctionDeclarationSyntax*>(decl);
	if (fnNode->get_return_type() != nullptr || fnNode->get_body() == nullptr)
		return;

	if (m_boundFunctions.count(fnNode) != 0 || m_bindingFunctions.count(fnNode) != 0)
		return;

	// collect enclosing type declaration (if any) and translation unit so the
	// forward-called function binds in its exact lexical scope
	const TypeDeclarationSyntax* ownerTypeNode = nullptr;
	const TranslationUnitSyntax* unitNode = nullptr;
	for (const SyntaxNode* ancestor = fnNode->get_parent(); ancestor != nullptr; ancestor = ancestor->get_parent())
	{
		SyntaxKind kind = ancestor->get_kind();
		if (ownerTypeNode == nullptr && (kind == SyntaxKind::StructDeclaration || kind == SyntaxKind::InterfaceDeclaration))
			ownerTypeNode = static_cast<const TypeDeclarationSyntax*>(ancestor);

		if (kind == SyntaxKind::CompilationUnit)
		{
			unitNode = static_cast<const TranslationUnitSyntax*>(ancestor);
			break;
		}
	}

	if (unitNode == nullptr)
		return;

	std::stack<SemanticScope> savedScopes = std::move(get_scope_stack());
	gmt::unordered_set<std::wstring_view> savedAmbiguous = std::move(m_ambiguousNames);

	enter_translation_unit_scope(unitNode, false);

	bool pushedType = false;
	if (ownerTypeNode != nullptr)
	{
		StructSymbol* ownerType = lookup_symbol<StructSymbol>(ownerTypeNode);
		if (ownerType != nullptr)
		{
			push_scope(ownerType);
			pushedType = true;
			for (MemberDeclarationSyntax* const& member : ownerTypeNode->get_members())
			{
				SyntaxSymbol* memberSymbol = get_symbol_table().lookup_symbol(member);
				if (memberSymbol != nullptr)
					get_current_scope()->declare_symbol(memberSymbol);
			}
		}
	}

	visit_function_declaration(fnNode);

	if (pushedType)
		pop_scope();

	leave_translation_unit_scope(unitNode);

	m_ambiguousNames = std::move(savedAmbiguous);
	get_scope_stack() = std::move(savedScopes);
}

void ExpressionBinder::apply_inferred_return_type(SyntaxSymbol* owner, StructSymbol* type)
{
	switch (owner->get_kind())
	{
		case SyntaxKind::FunctionDeclaration:
		case SyntaxKind::OperatorDeclaration:
		case SyntaxKind::ConstructorDeclaration:
		case SyntaxKind::AccessorDeclaration:
			static_cast<MethodSymbol*>(owner)->set_return_type(type);
			break;

		case SyntaxKind::FieldDeclaration:
			static_cast<FieldSymbol*>(owner)->set_return_type(type);
			break;

		case SyntaxKind::PropertyDeclaration:
		case SyntaxKind::IndexatorDeclaration:
			static_cast<PropertySymbol*>(owner)->set_return_type(type);
			break;

		default:
			break;
	}
}

StructSymbol* ExpressionBinder::find_target_return_type()
{
	SyntaxSymbol* owner = find_target_return_owner();
	if (owner == nullptr)
		return nullptr;

	switch (owner->get_kind())
	{
		case SyntaxKind::FunctionDeclaration:
		case SyntaxKind::OperatorDeclaration:
		case SyntaxKind::ConstructorDeclaration:
		case SyntaxKind::AccessorDeclaration:
			return static_cast<MethodSymbol*>(owner)->get_return_type();

		case SyntaxKind::FieldDeclaration:
			return static_cast<FieldSymbol*>(owner)->get_return_type();

		case SyntaxKind::PropertyDeclaration:
		case SyntaxKind::IndexatorDeclaration:
			return static_cast<PropertySymbol*>(owner)->get_return_type();

		default:
			return nullptr;
	}
}

StructSymbol* ExpressionBinder::resolve_left_denotation()
{
	for (SemanticScope* scope = get_current_scope(); scope != nullptr; scope = scope->get_parent())
	{
		SyntaxSymbol* owner = scope->get_owner();
		if (owner == nullptr)
			continue;

		if (owner->get_kind() == SyntaxKind::Argument)
			return static_cast<LeftDenotationSymbol*>(owner)->get_expected_type();
	}

	return nullptr;
}

void ExpressionBinder::visit_return_statement(const ReturnStatementSyntax* node)
{
	TextLocation location = node->get_location();
	const ExpressionSyntax* expression = node->get_expression();
	SemanticModel& model = get_model();

	SyntaxSymbol* returnOwner = find_target_return_owner();
	StructSymbol* returnType = find_target_return_type();
	if (returnType == nullptr)
	{
		if (is_pending_return_inference(returnOwner))
		{
			// infer the return type from the first return statement encountered,
			// so every subsequent return statement is checked against it
			if (expression == nullptr)
			{
				apply_inferred_return_type(returnOwner, get_symbol_table().get_void_primitive());
				return;
			}

			visit_expression(expression);
			StructSymbol* expressionType = get_expression_type(expression);
			if (expressionType == nullptr)
			{
				get_diagnostics().report_error(location, L"Return expression type could not be determined");
				return;
			}

			if (model.is_null_type(expressionType))
			{
				get_diagnostics().report_error(location, L"Cannot infer return type from 'null'; declare an explicit return type");
				return;
			}

			apply_inferred_return_type(returnOwner, expressionType);
			return;
		}

		if (returnOwner != nullptr && returnOwner->get_kind() == SyntaxKind::FunctionDeclaration)
		{
			// the method declared an explicit return type that failed to resolve earlier
			if (expression != nullptr)
				visit_expression(expression);

			return;
		}

		get_diagnostics().report_error(location, L"Couldn't find scope to return within");
		return;
	}

	if (returnType == get_symbol_table().get_void_primitive())
	{
		if (expression != nullptr)
		{
			visit_expression(expression);
			get_diagnostics().report_error(location, L"Void method cannot return a value");
		}

		return;
	}

	if (expression == nullptr)
	{
		get_diagnostics().report_error(location, gmt::wconcat(L"Return statement must return a value of type '", model.get_type_display_name(returnType), L"'"));
		return;
	}

	LeftDenotationSymbol* denotation = get_symbol_table().emplace<LeftDenotationSymbol>(returnType, returnOwner);
	push_scope(denotation);
	visit_expression(expression);
	pop_scope();

	StructSymbol* expressionType = get_expression_type(expression);
	if (expressionType == nullptr)
	{
		get_diagnostics().report_error(location, L"Return expression type could not be determined");
	}
	else if (returnType->get_kind() != SyntaxKind::TypeParameter)
	{
		if (!model.is_assignable_to(returnType, expressionType))
			get_diagnostics().report_error(location, gmt::wconcat(L"Return type mismatch: expected '", model.get_type_display_name(returnType), L"' but got '", model.get_type_display_name(expressionType), L"'"));
		else
			record_conversion(expression, returnType, expressionType);
	}
}

void ExpressionBinder::visit_expression_statement(const ExpressionStatementSyntax* node)
{
	visit_expression(node->get_expression());
}

void ExpressionBinder::visit_if_statement(const IfStatementSyntax* node)
{
	const ExpressionSyntax* condition = node->get_condition();

	if (condition != nullptr)
	{
		visit_expression(condition);
		StructSymbol* conditionType = get_expression_type(condition);

		if (conditionType == nullptr)
			get_diagnostics().report_error(node->get_location(), L"If condition type could not be determined");
		else if (conditionType != get_symbol_table().get_boolean_primitive())
			get_diagnostics().report_error(node->get_location(), gmt::wconcat(L"If condition must be boolean, got '", get_model().get_type_display_name(conditionType), L"'"));
	}

	if (!(node->get_block() == nullptr))
		visit_statements_block(node->get_block());

	if (!(node->get_next() == nullptr))
		node->get_next()->accept(*this);
}

void ExpressionBinder::visit_unless_statement(const UnlessStatementSyntax* node)
{
	const ExpressionSyntax* condition = node->get_condition();

	if (condition != nullptr)
	{
		visit_expression(condition);
		StructSymbol* conditionType = get_expression_type(condition);

		if (conditionType == nullptr)
			get_diagnostics().report_error(node->get_location(), L"Unless condition type could not be determined");
		else if (conditionType != get_symbol_table().get_boolean_primitive())
			get_diagnostics().report_error(node->get_location(), gmt::wconcat(L"Unless condition must be boolean, got '", get_model().get_type_display_name(conditionType), L"'"));
	}

	if (!(node->get_block() == nullptr))
		visit_statements_block(node->get_block());

	if (!(node->get_next() == nullptr))
		node->get_next()->accept(*this);
}

void ExpressionBinder::visit_else_statement(const ElseStatementSyntax* node)
{
	if (!(node->get_block() == nullptr))
		visit_statements_block(node->get_block());

	if (!(node->get_next() == nullptr))
		node->get_next()->accept(*this);
}

void ExpressionBinder::visit_while_statement(const WhileStatementSyntax* node)
{
	const ExpressionSyntax* condition = node->get_condition();

	if (condition != nullptr)
	{
		visit_expression(condition);
		StructSymbol* conditionType = get_expression_type(condition);

		if (conditionType == nullptr)
			get_diagnostics().report_error(node->get_location(), L"While loop condition type could not be determined");
		else if (conditionType != get_symbol_table().get_boolean_primitive())
			get_diagnostics().report_error(node->get_location(), gmt::wconcat(L"While loop condition must be boolean, got '", get_model().get_type_display_name(conditionType), L"'"));
	}

	if (!(node->get_block() == nullptr))
		visit_statements_block(node->get_block());
}

void ExpressionBinder::visit_until_statement(const UntilStatementSyntax* node)
{
	const ExpressionSyntax* condition = node->get_condition();

	if (condition != nullptr)
	{
		visit_expression(condition);
		StructSymbol* conditionType = get_expression_type(condition);

		if (conditionType == nullptr)
			get_diagnostics().report_error(node->get_location(), L"Until loop condition type could not be determined");
		else if (conditionType != get_symbol_table().get_boolean_primitive())
			get_diagnostics().report_error(node->get_location(), gmt::wconcat(L"Until loop condition must be boolean, got '", get_model().get_type_display_name(conditionType), L"'"));
	}

	if (!(node->get_block() == nullptr))
		visit_statements_block(node->get_block());
}

void ExpressionBinder::visit_for_in_statement(const ForInStatementSyntax* node)
{
	if (node == nullptr)
		return;

	VariableSymbol* variable = static_cast<VariableSymbol*>(lookup_symbol<VariableSymbol>(node));
	const ExpressionSyntax* rangeExpression = node->get_range_expression();

	if (rangeExpression != nullptr)
	{
		visit_expression(rangeExpression);
		StructSymbol* rangeType = get_expression_type(rangeExpression);
		StructSymbol* elementType = nullptr;

		if (rangeType != nullptr)
		{
			SymbolTable& table = get_symbol_table();

			// the same order the emitter uses: array, range, enumerable, indexable
			if (rangeType->get_kind() == SyntaxKind::ArrayType)
				elementType = static_cast<ArrayTypeSymbol*>(rangeType)->get_underlaying_type();
			else if (rangeType == table.get_standard_type(StandardTypes::RangeEnumerable))
				elementType = table.get_integer_primitive();

			// an implementing type yields the argument of the 'IEnumerable<E>' it declares
			if (elementType == nullptr)
			{
				GenericTypeSymbol* enumerable = get_model().resolve_enumerable(rangeType);
				if (enumerable != nullptr)
				{
					StructSymbol* trait = static_cast<StructSymbol*>(table.get_standard_type(StandardTypes::IEnumerable));
					if (trait != nullptr && !trait->type_parameters.empty())
						elementType = enumerable->substitute_type_parameter(trait->type_parameters.front());
				}
			}

			if (elementType == nullptr)
			{
				PropertySymbol* countProperty = nullptr;
				IndexatorSymbol* indexator = nullptr;

				if (get_model().resolve_indexable(rangeType, countProperty, indexator))
				{
					GenericTypeSymbol* genericType = nullptr;
					if (rangeType->get_kind() == SyntaxKind::GenericType)
						genericType = static_cast<GenericTypeSymbol*>(rangeType);

					elementType = get_model().substitute_type(indexator->get_return_type(), genericType);
				}
			}
		}

		if (elementType != nullptr)
		{
			if (variable != nullptr && (variable->get_type() == nullptr))
				variable->set_type(elementType);
		}
		else
		{
			get_diagnostics().report_error(node->get_location(), L"'for-in' expression must be an array, a range, an IEnumerable or an indexable collection");
		}
	}

	if (variable != nullptr)
	{
		push_scope(variable);
		get_current_scope()->declare_symbol(variable);
	}

	if (!(node->get_block() == nullptr))
		visit_statements_block(node->get_block());

	if (variable != nullptr)
		pop_scope();
}

void ExpressionBinder::visit_try_statement(const TryStatementSyntax* node)
{
	if (!(node->get_try_block() == nullptr))
		visit_statements_block(node->get_try_block());

	for (CatchClauseSyntax* const& clause : node->get_catch_clauses())
		visit_catch_clause(clause);
}

void ExpressionBinder::visit_throw_statement(const ThrowStatementSyntax* node)
{
	if (node == nullptr)
		return;

	const ExpressionSyntax* expression = node->get_expression();

	// bare 'throw;' rethrows the in-flight exception
	if (expression == nullptr)
		return;

	visit_expression(expression);

	StructSymbol* thrownType = get_expression_type(expression);
	if (thrownType == nullptr)
		return;

	StructSymbol* throwable = static_cast<StructSymbol*>(get_symbol_table().get_standard_type(StandardTypes::IThrowable));
	if (!get_model().is_assignable_to(throwable, thrownType))
		get_diagnostics().report_error(expression->get_location(), L"Thrown expression must be assignable to IThrowable");
}

void ExpressionBinder::visit_catch_clause(const CatchClauseSyntax* node)
{
	if (node == nullptr)
		return;

	VariableSymbol* variable = lookup_symbol<VariableSymbol>(node);
	if (variable != nullptr)
	{
		get_current_scope()->declare_symbol(variable);
		push_scope(variable);
	}

	if (!(node->get_body() == nullptr))
		visit_statements_block(node->get_body());

	if (variable != nullptr)
		pop_scope();
}

void ExpressionBinder::visit_defer_statement(const DeferStatementSyntax* node)
{
	visit_expression(node->get_expression());
}

void ExpressionBinder::visit_defer_block(const DeferBlockSyntax* node)
{
	if (!(node->get_block() == nullptr))
		visit_statements_block(node->get_block());
}

void ExpressionBinder::visit_defer_variable(const DeferVariableSyntax* node)
{
	if (!(node->get_variable() == nullptr))
		visit_variable_statement(node->get_variable());
}

void ExpressionBinder::visit_statements_block(const StatementsBlockSyntax* node)
{
	push_scope(nullptr);

	for (StatementSyntax* const& statement : node->get_statements())
		statement->accept(*this);

	pop_scope();
}

void ExpressionBinder::visit_arrow_clause(const ArrowClauseSyntax* node)
{
	StructSymbol* returnType = find_target_return_type();
	const ExpressionSyntax* expression = node->get_expression();
	bool hasTarget = returnType != nullptr;
	hasTarget = hasTarget && returnType != get_symbol_table().get_void_primitive();

	LeftDenotationSymbol* denotation = nullptr;
	if (expression != nullptr && hasTarget)
	{
		SyntaxSymbol* owner = find_target_return_owner();
		denotation = get_symbol_table().emplace<LeftDenotationSymbol>(returnType, owner);
		push_scope(denotation);
	}

	visit_expression(expression);

	if (denotation != nullptr)
		pop_scope();

	// arrow bodies without an explicit return type infer it from the expression
	if (returnType == nullptr)
	{
		StructSymbol* inferredType = get_expression_type(expression);
		if (inferredType == nullptr)
		{
			get_diagnostics().report_error(node->get_location(), L"Expression body return type could not be determined");
			return;
		}

		SyntaxSymbol* owner = find_target_return_owner();
		if (owner != nullptr)
			apply_inferred_return_type(owner, inferredType);

		return;
	}

	// a void-returning arrow body silently drops the expression value
	if (returnType == get_symbol_table().get_void_primitive())
		return;

	StructSymbol* expressionType = get_expression_type(expression);
	if (expressionType == nullptr)
	{
		get_diagnostics().report_error(node->get_location(), L"Expression body return type could not be determined");
		return;
	}

	SemanticModel& model = get_model();
	if (!model.is_assignable_to(returnType, expressionType))
		get_diagnostics().report_error(node->get_location(), gmt::wconcat(L"Return type mismatch: expected '", model.get_type_display_name(returnType), L"' but got '", model.get_type_display_name(expressionType), L"'"));
	else
		record_conversion(expression, returnType, expressionType);
}


void ExpressionBinder::visit_if_expression(const IfExpressionSyntax* node)
{
	visit_expression(node->get_condition());
	visit_expression(node->get_then_expression());
	visit_expression(node->get_else_expression());

	if (node == nullptr)
		return;

	StructSymbol* thenType = get_expression_type(node->get_then_expression());
	StructSymbol* elseType = get_expression_type(node->get_else_expression());

	StructSymbol* type = thenType;
	if (type == nullptr)
	{
		type = elseType;
	}
	else if (elseType != nullptr && !SemanticModel::are_types_equal(thenType, elseType))
	{
		if (get_model().is_assignable_to(thenType, elseType))
			type = elseType;
		else if (!get_model().is_assignable_to(elseType, thenType))
			get_diagnostics().report_error(node->get_location(), gmt::wconcat(L"Type mismatch in conditional expression: '", get_model().get_type_display_name(thenType), L"' and '", get_model().get_type_display_name(elseType), L"'"));
	}

	set_expression_type(node, type);

	if (type == nullptr)
		return;

	if (thenType != nullptr && get_model().is_assignable_to(type, thenType))
		record_conversion(node->get_then_expression(), type, thenType);

	if (elseType != nullptr && get_model().is_assignable_to(type, elseType))
		record_conversion(node->get_else_expression(), type, elseType);
}
