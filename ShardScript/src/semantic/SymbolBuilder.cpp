#include <shard/semantic/SymbolBuilder.hpp>

#include <shard/lexical/SyntaxFacts.hpp>

#include <gmt/Containers.hpp>

#include <optional>
#include <stdexcept>

using namespace shard;

namespace
{
	void apply_pure_promise(MethodSymbol* symbol, bool value)
	{
		if (symbol == nullptr)
			return;

		MethodEffectSummary& summary = symbol->get_effect_summary();
		summary.mayThrow = !value;
		summary.mutatesInstance = !value;
		summary.mutatesStatic = !value;
		summary.mutatesArguments = !value;
		summary.hasUnknownSideEffects = !value;
		symbol->set_effects_computed(true);
	}
}

// =========================================================================
// NamespaceSymbol
// =========================================================================

SymbolBuilder<NamespaceSymbol>::SymbolBuilder(SymbolTable& table, std::wstring_view name, NamespaceSymbol* parent)
	: SymbolBuilderBase(table)
{
	NamespaceSymbol* anchor = parent;
	if (anchor == nullptr)
		anchor = table.get_root_namespace();

	m_symbol = anchor->lookup_or_create(name, table);
}

SymbolBuilder<NamespaceSymbol>::SymbolBuilder(CompilationContext& context, std::wstring_view name, NamespaceSymbol* parent)
	: SymbolBuilder(context.get_semantic_model().get_table(), name, parent) { }

SymbolBuilder<MethodSymbol> SymbolBuilder<NamespaceSymbol>::add_method(std::wstring_view name, StructSymbol* returnType, SymbolLinking linking, SymbolAccesibility access)
{
	return SymbolBuilder<MethodSymbol>(*m_table, name, returnType, linking, access, m_symbol);
}

SymbolBuilder<StructSymbol> SymbolBuilder<NamespaceSymbol>::add_struct(std::wstring_view name, SymbolLinking linking, SymbolAccesibility access)
{
	SymbolBuilder<StructSymbol> builder(*m_table, name, m_symbol);
	builder.get()->set_linking(linking);
	builder.get()->set_accesibility(access);
	return builder;
}

SymbolBuilder<InterfaceSymbol> SymbolBuilder<NamespaceSymbol>::add_interface(std::wstring_view name, SymbolAccesibility access)
{
	SymbolBuilder<InterfaceSymbol> builder(*m_table, name, m_symbol);
	builder.get()->set_accesibility(access);
	return builder;
}

SymbolBuilder<EnumSymbol> SymbolBuilder<NamespaceSymbol>::add_enum(std::wstring_view name, bool isFlags, SymbolAccesibility access)
{
	SymbolBuilder<EnumSymbol> builder(*m_table, name, isFlags, m_symbol);
	builder.get()->set_accesibility(access);
	return builder;
}

SymbolBuilder<DelegateTypeSymbol> SymbolBuilder<NamespaceSymbol>::add_delegate(std::wstring_view name, StructSymbol* returnType, SymbolAccesibility access)
{
	SymbolBuilder<DelegateTypeSymbol> builder(*m_table, name, returnType, m_symbol);
	builder.get()->set_accesibility(access);
	return builder;
}

SymbolBuilder<NamespaceSymbol> SymbolBuilder<NamespaceSymbol>::add_namespace(std::wstring_view name)
{
	return SymbolBuilder<NamespaceSymbol>(*m_table, name, m_symbol);
}

// =========================================================================
// StructSymbol
// =========================================================================

SymbolBuilder<StructSymbol>::SymbolBuilder(SymbolTable& table, StructSymbol* symbol)
	: SymbolBuilderBase(table)
{
	m_symbol = symbol;
}

SymbolBuilder<StructSymbol>::SymbolBuilder(CompilationContext& context, StructSymbol* symbol)
	: SymbolBuilder(context.get_semantic_model().get_table(), symbol) { }

SymbolBuilder<StructSymbol>::SymbolBuilder(SymbolTable& table, std::wstring_view name, SyntaxSymbol* parent)
	: SymbolBuilderBase(table)
{
	m_symbol = m_factory.create_struct(name, parent);
	m_symbol->set_accesibility(ACS_PUBLIC);

	if (parent != nullptr)
		parent->on_symbol_declared(m_symbol);
}

SymbolBuilder<StructSymbol>::SymbolBuilder(CompilationContext& context, std::wstring_view name, SyntaxSymbol* parent)
	: SymbolBuilder(context.get_semantic_model().get_table(), name, parent) { }

SymbolBuilder<ConstructorSymbol> SymbolBuilder<StructSymbol>::add_constructor(SymbolAccesibility access)
{
	return SymbolBuilder<ConstructorSymbol>(*m_table, access, m_symbol);
}

SymbolBuilder<MethodSymbol> SymbolBuilder<StructSymbol>::add_method(std::wstring_view name, StructSymbol* returnType, SymbolLinking linking, SymbolAccesibility access)
{
	return SymbolBuilder<MethodSymbol>(*m_table, name, returnType, linking, access, m_symbol);
}

SymbolBuilder<FieldSymbol> SymbolBuilder<StructSymbol>::add_field(std::wstring_view name, StructSymbol* type, SymbolLinking linking, SymbolAccesibility access)
{
	return SymbolBuilder<FieldSymbol>(*m_table, name, type, linking, access, m_symbol);
}

SymbolBuilder<PropertySymbol> SymbolBuilder<StructSymbol>::add_property(std::wstring_view name, StructSymbol* type, SymbolLinking linking, SymbolAccesibility access)
{
	return SymbolBuilder<PropertySymbol>(*m_table, name, type, linking, access, m_symbol);
}

SymbolBuilder<IndexatorSymbol> SymbolBuilder<StructSymbol>::add_indexator(StructSymbol* type, SymbolLinking linking, SymbolAccesibility access)
{
	return SymbolBuilder<IndexatorSymbol>(*m_table, L"index", type, linking, access, m_symbol);
}

SymbolBuilder<TypeParameterSymbol> SymbolBuilder<StructSymbol>::add_type_parameter(std::wstring_view name)
{
	return SymbolBuilder<TypeParameterSymbol>(*m_table, name, m_symbol);
}

SymbolBuilder<DelegateTypeSymbol> SymbolBuilder<StructSymbol>::add_delegate(std::wstring_view name, StructSymbol* returnType, SymbolAccesibility access)
{
	SymbolBuilder<DelegateTypeSymbol> builder(*m_table, name, returnType, m_symbol);
	builder.get()->set_accesibility(access);
	return builder;
}

SymbolBuilder<OperatorSymbol> SymbolBuilder<StructSymbol>::add_operator(TokenType operatorToken, StructSymbol* returnType, SymbolLinking linking, SymbolAccesibility access)
{
	return SymbolBuilder<OperatorSymbol>(*m_table, operatorToken, returnType, linking, access, m_symbol);
}

SymbolBuilder<OperatorSymbol> SymbolBuilder<StructSymbol>::add_cast_operator(StructSymbol* targetType, SymbolLinking linking, SymbolAccesibility access)
{
	return SymbolBuilder<OperatorSymbol>(*m_table, TokenType::AsOperator, targetType, linking, access, m_symbol);
}

SymbolBuilder<StructSymbol>& SymbolBuilder<StructSymbol>::implements(StructSymbol* interface)
{
	m_symbol->interfaces.push_back(interface);
	return *this;
}

SymbolBuilder<StructSymbol>& SymbolBuilder<StructSymbol>::declare_global()
{
	m_table->get_root_namespace()->on_symbol_declared(m_symbol);
	return *this;
}

SymbolBuilder<StructSymbol>& SymbolBuilder<StructSymbol>::set_native_layout(std::uint32_t byteSize)
{
	// recorded on the table, not on the symbol: the payload layout is the pragmatic
	// layer's business and this is only the declaration it derives the shape from
	m_table->declare_native_storage(m_symbol, byteSize);
	return *this;
}

// =========================================================================
// InterfaceSymbol
// =========================================================================

SymbolBuilder<InterfaceSymbol>::SymbolBuilder(SymbolTable& table, std::wstring_view name, SyntaxSymbol* parent)
	: SymbolBuilderBase(table)
{
	m_symbol = m_factory.create_interface(name, parent, ACS_PUBLIC);

	if (parent != nullptr)
		parent->on_symbol_declared(m_symbol);
}

SymbolBuilder<InterfaceSymbol>::SymbolBuilder(CompilationContext& context, std::wstring_view name, SyntaxSymbol* parent)
	: SymbolBuilder(context.get_semantic_model().get_table(), name, parent) { }

SymbolBuilder<MethodSymbol> SymbolBuilder<InterfaceSymbol>::add_method(std::wstring_view name, StructSymbol* returnType, SymbolLinking linking, SymbolAccesibility access)
{
	return SymbolBuilder<MethodSymbol>(*m_table, name, returnType, linking, access, m_symbol);
}

SymbolBuilder<PropertySymbol> SymbolBuilder<InterfaceSymbol>::add_property(std::wstring_view name, StructSymbol* type, SymbolLinking linking, SymbolAccesibility access)
{
	return SymbolBuilder<PropertySymbol>(*m_table, name, type, linking, access, m_symbol);
}

SymbolBuilder<IndexatorSymbol> SymbolBuilder<InterfaceSymbol>::add_indexator(StructSymbol* type, SymbolLinking linking, SymbolAccesibility access)
{
	return SymbolBuilder<IndexatorSymbol>(*m_table, L"index", type, linking, access, m_symbol);
}

SymbolBuilder<TypeParameterSymbol> SymbolBuilder<InterfaceSymbol>::add_type_parameter(std::wstring_view name)
{
	return SymbolBuilder<TypeParameterSymbol>(*m_table, name, m_symbol);
}

SymbolBuilder<InterfaceSymbol>& SymbolBuilder<InterfaceSymbol>::implements(StructSymbol* interface)
{
	m_symbol->interfaces.push_back(interface);
	return *this;
}

SymbolBuilder<InterfaceSymbol>& SymbolBuilder<InterfaceSymbol>::declare_global()
{
	m_table->get_root_namespace()->on_symbol_declared(m_symbol);
	return *this;
}

// =========================================================================
// EnumSymbol
// =========================================================================

SymbolBuilder<EnumSymbol>::SymbolBuilder(SymbolTable& table, std::wstring_view name, bool isFlags, SyntaxSymbol* parent)
	: SymbolBuilderBase(table)
{
	m_symbol = m_factory.create_enum(name, parent, isFlags);
	m_symbol->set_accesibility(ACS_PUBLIC);

	if (parent != nullptr)
		parent->on_symbol_declared(m_symbol);
}

SymbolBuilder<EnumSymbol>::SymbolBuilder(CompilationContext& context, std::wstring_view name, bool isFlags, SyntaxSymbol* parent)
	: SymbolBuilder(context.get_semantic_model().get_table(), name, isFlags, parent) { }

SymbolBuilder<EnumSymbol>& SymbolBuilder<EnumSymbol>::set_flags(bool value)
{
	m_symbol->set_is_flags(value);
	return *this;
}

SymbolBuilder<EnumSymbol>& SymbolBuilder<EnumSymbol>::add_value(std::wstring_view name, std::int64_t value)
{
	FieldSymbol* field = m_factory.create_enum_field(name, m_symbol, m_symbol, value);
	m_symbol->on_symbol_declared(field);
	return *this;
}

// =========================================================================
// DelegateTypeSymbol
// =========================================================================

SymbolBuilder<DelegateTypeSymbol>::SymbolBuilder(SymbolTable& table, std::wstring_view name, StructSymbol* returnType, SyntaxSymbol* parent)
	: SymbolBuilderBase(table)
{
	m_symbol = m_factory.create_delegate(name, parent, returnType, {});
	m_symbol->set_accesibility(ACS_PUBLIC);
	m_symbol->set_return_type(returnType);

	if (parent != nullptr)
		parent->on_symbol_declared(m_symbol);
}

SymbolBuilder<DelegateTypeSymbol>::SymbolBuilder(CompilationContext& context, std::wstring_view name, StructSymbol* returnType, SyntaxSymbol* parent)
	: SymbolBuilder(context.get_semantic_model().get_table(), name, returnType, parent) { }

SymbolBuilder<DelegateTypeSymbol>& SymbolBuilder<DelegateTypeSymbol>::add_parameter(std::wstring_view name, StructSymbol* type)
{
	ParameterSymbol* parameter = m_factory.create_parameter(name, m_symbol, type, EscapeContract::GLOBAL);
	m_symbol->on_symbol_declared(parameter);
	return *this;
}

SymbolBuilder<TypeParameterSymbol> SymbolBuilder<DelegateTypeSymbol>::add_type_parameter(std::wstring_view name)
{
	return SymbolBuilder<TypeParameterSymbol>(*m_table, name, m_symbol);
}

SymbolBuilder<DelegateTypeSymbol>& SymbolBuilder<DelegateTypeSymbol>::set_is_async(bool value)
{
	m_symbol->set_is_async(value);
	return *this;
}

SymbolBuilder<DelegateTypeSymbol>& SymbolBuilder<DelegateTypeSymbol>::declare_global()
{
	m_table->get_root_namespace()->on_symbol_declared(m_symbol);
	return *this;
}

// =========================================================================
// FieldSymbol
// =========================================================================

SymbolBuilder<FieldSymbol>::SymbolBuilder(SymbolTable& table, FieldSymbol* symbol)
	: SymbolBuilderBase(table)
{
	m_symbol = symbol;
}

SymbolBuilder<FieldSymbol>::SymbolBuilder(CompilationContext& context, FieldSymbol* symbol)
	: SymbolBuilder(context.get_semantic_model().get_table(), symbol) { }

SymbolBuilder<FieldSymbol>::SymbolBuilder(SymbolTable& table, std::wstring_view name, StructSymbol* type, SymbolLinking linking, SymbolAccesibility access, SyntaxSymbol* parent)
	: SymbolBuilderBase(table)
{
	m_symbol = m_factory.create_field(name, parent, type, linking);
	m_symbol->set_accesibility(access);

	if (parent != nullptr)
		parent->on_symbol_declared(m_symbol);
}

SymbolBuilder<FieldSymbol>::SymbolBuilder(CompilationContext& context, std::wstring_view name, StructSymbol* type, SymbolLinking linking, SymbolAccesibility access, SyntaxSymbol* parent)
	: SymbolBuilder(context.get_semantic_model().get_table(), name, type, linking, access, parent) { }

// =========================================================================
// MethodSymbol
// =========================================================================

SymbolBuilder<MethodSymbol>::SymbolBuilder(SymbolTable& table, MethodSymbol* symbol)
	: SymbolBuilderBase(table)
{
	m_symbol = symbol;
}

SymbolBuilder<MethodSymbol>::SymbolBuilder(CompilationContext& context, MethodSymbol* symbol)
	: SymbolBuilder(context.get_semantic_model().get_table(), symbol) { }

SymbolBuilder<MethodSymbol>::SymbolBuilder(SymbolTable& table, std::wstring_view name, StructSymbol* returnType, SymbolLinking linking, SymbolAccesibility access, SyntaxSymbol* parent)
	: SymbolBuilderBase(table)
{
	m_symbol = m_factory.create_method(name, parent, returnType, linking);
	m_symbol->set_accesibility(access);

	if (parent != nullptr)
		parent->on_symbol_declared(m_symbol);
}

SymbolBuilder<MethodSymbol>::SymbolBuilder(CompilationContext& context, std::wstring_view name, StructSymbol* returnType, SymbolLinking linking, SymbolAccesibility access, SyntaxSymbol* parent)
	: SymbolBuilder(context.get_semantic_model().get_table(), name, returnType, linking, access, parent) { }

SymbolBuilder<MethodSymbol>& SymbolBuilder<MethodSymbol>::add_parameter(std::wstring_view name, StructSymbol* type, EscapeContract escapeContract)
{
	ParameterSymbol* parameter = m_factory.create_parameter(name, m_symbol, type, escapeContract);
	m_symbol->on_symbol_declared(parameter);
	return *this;
}

SymbolBuilder<MethodSymbol>& SymbolBuilder<MethodSymbol>::set_callback(FuncHandler callback)
{
	if (callback == nullptr)
		throw std::invalid_argument("method callback cannot be null");

	m_symbol->set_calling_convention(CallingConvention::NativeSync);
	m_symbol->set_function_pointer(reinterpret_cast<void*>(callback));
	m_symbol->set_effects_computed(true);
	return *this;
}

SymbolBuilder<MethodSymbol>& SymbolBuilder<MethodSymbol>::set_callback(AsyncFuncHandler callback)
{
	return set_async_handler(callback);
}

SymbolBuilder<MethodSymbol>& SymbolBuilder<MethodSymbol>::set_handler(FuncHandler handler)
{
	return set_callback(handler);
}

SymbolBuilder<MethodSymbol>& SymbolBuilder<MethodSymbol>::set_async_handler(AsyncFuncHandler handler)
{
	if (handler == nullptr)
		throw std::invalid_argument("async method handler cannot be null");

	m_symbol->set_calling_convention(CallingConvention::NativeAsync);
	m_symbol->set_function_pointer(reinterpret_cast<void*>(handler));
	m_symbol->set_is_async(true);
	m_symbol->set_effects_computed(true);
	return *this;
}

SymbolBuilder<TypeParameterSymbol> SymbolBuilder<MethodSymbol>::add_type_parameter(std::wstring_view name)
{
	return SymbolBuilder<TypeParameterSymbol>(*m_table, name, m_symbol);
}

SymbolBuilder<MethodSymbol>& SymbolBuilder<MethodSymbol>::declare_global()
{
	m_table->get_root_namespace()->on_symbol_declared(m_symbol);
	return *this;
}

SymbolBuilder<MethodSymbol>& SymbolBuilder<MethodSymbol>::set_may_throw(bool value)
{
	m_symbol->get_effect_summary().mayThrow = value;
	return *this;
}

SymbolBuilder<MethodSymbol>& SymbolBuilder<MethodSymbol>::set_throws_type(StructSymbol* type)
{
	if (type != nullptr)
	{
		MethodEffectSummary& summary = m_symbol->get_effect_summary();
		summary.mayThrow = true;
		summary.thrownTypes.insert(type);
	}

	return *this;
}

SymbolBuilder<MethodSymbol>& SymbolBuilder<MethodSymbol>::set_mutates_instance(bool value)
{
	m_symbol->get_effect_summary().mutatesInstance = value;
	return *this;
}

SymbolBuilder<MethodSymbol>& SymbolBuilder<MethodSymbol>::set_mutates_static(bool value)
{
	m_symbol->get_effect_summary().mutatesStatic = value;
	return *this;
}

SymbolBuilder<MethodSymbol>& SymbolBuilder<MethodSymbol>::set_mutates_arguments(bool value)
{
	m_symbol->get_effect_summary().mutatesArguments = value;
	return *this;
}

SymbolBuilder<MethodSymbol>& SymbolBuilder<MethodSymbol>::set_has_unknown_side_effects(bool value)
{
	m_symbol->get_effect_summary().hasUnknownSideEffects = value;
	return *this;
}

SymbolBuilder<MethodSymbol>& SymbolBuilder<MethodSymbol>::set_instance_escape(EscapeContract escapeContract)
{
	m_symbol->set_instance_escape_contract(escapeContract);
	return *this;
}

SymbolBuilder<MethodSymbol>& SymbolBuilder<MethodSymbol>::set_return_escape(ReturnContract returnContract)
{
	m_symbol->set_return_contract(returnContract);
	return *this;
}

SymbolBuilder<MethodSymbol>& SymbolBuilder<MethodSymbol>::promise_pure_function(bool value)
{
	apply_pure_promise(m_symbol, value);
	return *this;
}

// =========================================================================
// ConstructorSymbol
// =========================================================================

SymbolBuilder<ConstructorSymbol>::SymbolBuilder(SymbolTable& table, SymbolAccesibility access, SyntaxSymbol* parent)
	: SymbolBuilderBase(table)
{
	m_symbol = m_factory.create_constructor(parent, access);

	if (parent != nullptr)
		parent->on_symbol_declared(m_symbol);
}

SymbolBuilder<ConstructorSymbol>::SymbolBuilder(CompilationContext& context, SymbolAccesibility access, SyntaxSymbol* parent)
	: SymbolBuilder(context.get_semantic_model().get_table(), access, parent) { }

SymbolBuilder<ConstructorSymbol>& SymbolBuilder<ConstructorSymbol>::add_parameter(std::wstring_view name, StructSymbol* type, EscapeContract escapeContract)
{
	ParameterSymbol* parameter = m_factory.create_parameter(name, m_symbol, type, escapeContract);
	m_symbol->on_symbol_declared(parameter);
	return *this;
}

SymbolBuilder<ConstructorSymbol>& SymbolBuilder<ConstructorSymbol>::set_callback(FuncHandler callback)
{
	if (callback == nullptr)
		throw std::invalid_argument("constructor callback cannot be null");

	m_symbol->set_calling_convention(CallingConvention::NativeSync);
	m_symbol->set_function_pointer(reinterpret_cast<void*>(callback));
	m_symbol->set_effects_computed(true);
	return *this;
}

SymbolBuilder<ConstructorSymbol>& SymbolBuilder<ConstructorSymbol>::set_may_throw(bool value)
{
	m_symbol->get_effect_summary().mayThrow = value;
	return *this;
}

SymbolBuilder<ConstructorSymbol>& SymbolBuilder<ConstructorSymbol>::set_throws_type(StructSymbol* type)
{
	if (type != nullptr)
	{
		MethodEffectSummary& summary = m_symbol->get_effect_summary();
		summary.mayThrow = true;
		summary.thrownTypes.insert(type);
	}

	return *this;
}

SymbolBuilder<ConstructorSymbol>& SymbolBuilder<ConstructorSymbol>::set_mutates_instance(bool value)
{
	m_symbol->get_effect_summary().mutatesInstance = value;
	return *this;
}

SymbolBuilder<ConstructorSymbol>& SymbolBuilder<ConstructorSymbol>::set_mutates_static(bool value)
{
	m_symbol->get_effect_summary().mutatesStatic = value;
	return *this;
}

SymbolBuilder<ConstructorSymbol>& SymbolBuilder<ConstructorSymbol>::set_mutates_arguments(bool value)
{
	m_symbol->get_effect_summary().mutatesArguments = value;
	return *this;
}

SymbolBuilder<ConstructorSymbol>& SymbolBuilder<ConstructorSymbol>::set_has_unknown_side_effects(bool value)
{
	m_symbol->get_effect_summary().hasUnknownSideEffects = value;
	return *this;
}

SymbolBuilder<ConstructorSymbol>& SymbolBuilder<ConstructorSymbol>::set_instance_escape(EscapeContract escapeContract)
{
	m_symbol->set_instance_escape_contract(escapeContract);
	return *this;
}

SymbolBuilder<ConstructorSymbol>& SymbolBuilder<ConstructorSymbol>::promise_pure_function(bool value)
{
	apply_pure_promise(m_symbol, value);
	return *this;
}

// =========================================================================
// OperatorSymbol
// =========================================================================

SymbolBuilder<OperatorSymbol>::SymbolBuilder(SymbolTable& table, TokenType operatorToken, StructSymbol* returnType, SymbolLinking linking, SymbolAccesibility access, SyntaxSymbol* parent)
	: SymbolBuilderBase(table)
{
	m_symbol = m_table->emplace<OperatorSymbol>(get_operator_method_name(operatorToken), operatorToken, parent);
	m_symbol->set_return_type(returnType);
	m_symbol->set_linking(linking);
	m_symbol->set_accesibility(access);

	if (parent != nullptr)
		parent->on_symbol_declared(m_symbol);
}

SymbolBuilder<OperatorSymbol>::SymbolBuilder(CompilationContext& context, TokenType operatorToken, StructSymbol* returnType, SymbolLinking linking, SymbolAccesibility access, SyntaxSymbol* parent)
	: SymbolBuilder(context.get_semantic_model().get_table(), operatorToken, returnType, linking, access, parent) { }

SymbolBuilder<OperatorSymbol>& SymbolBuilder<OperatorSymbol>::add_parameter(std::wstring_view name, StructSymbol* type, EscapeContract escapeContract)
{
	ParameterSymbol* parameter = m_factory.create_parameter(name, m_symbol, type, escapeContract);
	m_symbol->on_symbol_declared(parameter);
	return *this;
}

SymbolBuilder<OperatorSymbol>& SymbolBuilder<OperatorSymbol>::set_callback(FuncHandler callback)
{
	if (callback == nullptr)
		throw std::invalid_argument("operator callback cannot be null");

	m_symbol->set_calling_convention(CallingConvention::NativeSync);
	m_symbol->set_function_pointer(reinterpret_cast<void*>(callback));
	m_symbol->set_effects_computed(true);
	return *this;
}

SymbolBuilder<OperatorSymbol>& SymbolBuilder<OperatorSymbol>::set_may_throw(bool value)
{
	m_symbol->get_effect_summary().mayThrow = value;
	return *this;
}

SymbolBuilder<OperatorSymbol>& SymbolBuilder<OperatorSymbol>::set_throws_type(StructSymbol* type)
{
	if (type != nullptr)
	{
		MethodEffectSummary& summary = m_symbol->get_effect_summary();
		summary.mayThrow = true;
		summary.thrownTypes.insert(type);
	}

	return *this;
}

SymbolBuilder<OperatorSymbol>& SymbolBuilder<OperatorSymbol>::set_mutates_instance(bool value)
{
	m_symbol->get_effect_summary().mutatesInstance = value;
	return *this;
}

SymbolBuilder<OperatorSymbol>& SymbolBuilder<OperatorSymbol>::set_mutates_static(bool value)
{
	m_symbol->get_effect_summary().mutatesStatic = value;
	return *this;
}

SymbolBuilder<OperatorSymbol>& SymbolBuilder<OperatorSymbol>::set_mutates_arguments(bool value)
{
	m_symbol->get_effect_summary().mutatesArguments = value;
	return *this;
}

SymbolBuilder<OperatorSymbol>& SymbolBuilder<OperatorSymbol>::set_has_unknown_side_effects(bool value)
{
	m_symbol->get_effect_summary().hasUnknownSideEffects = value;
	return *this;
}

SymbolBuilder<OperatorSymbol>& SymbolBuilder<OperatorSymbol>::set_instance_escape(EscapeContract escapeContract)
{
	m_symbol->set_instance_escape_contract(escapeContract);
	return *this;
}

SymbolBuilder<OperatorSymbol>& SymbolBuilder<OperatorSymbol>::set_return_escape(ReturnContract returnContract)
{
	m_symbol->set_return_contract(returnContract);
	return *this;
}

SymbolBuilder<OperatorSymbol>& SymbolBuilder<OperatorSymbol>::promise_pure_function(bool value)
{
	apply_pure_promise(m_symbol, value);
	return *this;
}

// =========================================================================
// PropertySymbol
// =========================================================================

SymbolBuilder<PropertySymbol>::SymbolBuilder(SymbolTable& table, std::wstring_view name, StructSymbol* type, SymbolLinking linking, SymbolAccesibility access, SyntaxSymbol* parent)
	: SymbolBuilderBase(table)
{
	m_symbol = m_factory.create_property(name, parent, type, linking);
	m_symbol->set_accesibility(access);

	if (parent != nullptr)
		parent->on_symbol_declared(m_symbol);
}

SymbolBuilder<PropertySymbol>::SymbolBuilder(CompilationContext& context, std::wstring_view name, StructSymbol* type, SymbolLinking linking, SymbolAccesibility access, SyntaxSymbol* parent)
	: SymbolBuilder(context.get_semantic_model().get_table(), name, type, linking, access, parent) { }

SymbolBuilder<FieldSymbol> SymbolBuilder<PropertySymbol>::add_backing_field()
{
	SyntaxSymbol* parent = const_cast<SyntaxSymbol*>(m_symbol->get_parent());
	FieldSymbol* field = m_factory.create_backing_field(m_symbol, parent);

	if (parent != nullptr)
		parent->on_symbol_declared(field);

	return SymbolBuilder<FieldSymbol>(*m_table, field);
}

SymbolBuilder<AccessorSymbol> SymbolBuilder<PropertySymbol>::add_getter(SymbolAccesibility access)
{
	return SymbolBuilder<AccessorSymbol>(*m_table, true, access, m_symbol);
}

SymbolBuilder<AccessorSymbol> SymbolBuilder<PropertySymbol>::add_setter(SymbolAccesibility access)
{
	return SymbolBuilder<AccessorSymbol>(*m_table, false, access, m_symbol);
}

// =========================================================================
// IndexatorSymbol
// =========================================================================

SymbolBuilder<IndexatorSymbol>::SymbolBuilder(SymbolTable& table, std::wstring_view name, StructSymbol* type, SymbolLinking linking, SymbolAccesibility access, SyntaxSymbol* parent)
	: SymbolBuilderBase(table)
{
	m_symbol = m_factory.create_indexator(name, parent, type);
	m_symbol->set_linking(linking);
	m_symbol->set_accesibility(access);

	if (parent != nullptr)
		parent->on_symbol_declared(m_symbol);
}

SymbolBuilder<IndexatorSymbol>::SymbolBuilder(CompilationContext& context, std::wstring_view name, StructSymbol* type, SymbolLinking linking, SymbolAccesibility access, SyntaxSymbol* parent)
	: SymbolBuilder(context.get_semantic_model().get_table(), name, type, linking, access, parent) { }

SymbolBuilder<IndexatorSymbol>& SymbolBuilder<IndexatorSymbol>::add_parameter(std::wstring_view name, StructSymbol* type, EscapeContract escapeContract)
{
	ParameterSymbol* parameter = m_factory.create_parameter(name, m_symbol, type, escapeContract);
	m_symbol->on_symbol_declared(parameter);
	return *this;
}

SymbolBuilder<AccessorSymbol> SymbolBuilder<IndexatorSymbol>::add_getter(SymbolAccesibility access)
{
	AccessorSymbol* accessor = m_table->emplace<AccessorSymbol>(L"get", m_symbol);
	accessor->set_return_type(m_symbol->get_return_type());
	accessor->set_linking(m_symbol->get_linking());
	accessor->set_accesibility(access);

	for (ParameterSymbol* parameter : m_symbol->get_parameters())
	{
		ParameterSymbol* copy = m_factory.create_parameter(parameter->get_name(), accessor, parameter->get_type());
		accessor->on_symbol_declared(copy);
	}

	m_symbol->set_getter(accessor);
	return SymbolBuilder<AccessorSymbol>(*m_table, accessor);
}

SymbolBuilder<AccessorSymbol> SymbolBuilder<IndexatorSymbol>::add_setter(SymbolAccesibility access)
{
	AccessorSymbol* accessor = m_table->emplace<AccessorSymbol>(L"set", m_symbol);
	accessor->set_return_type(m_table->get_void_primitive());
	accessor->set_linking(m_symbol->get_linking());
	accessor->set_accesibility(access);

	for (ParameterSymbol* parameter : m_symbol->get_parameters())
	{
		ParameterSymbol* copy = m_factory.create_parameter(parameter->get_name(), accessor, parameter->get_type());
		accessor->on_symbol_declared(copy);
	}

	ParameterSymbol* value = m_factory.create_parameter(L"value", accessor, m_symbol->get_return_type());
	accessor->on_symbol_declared(value);

	m_symbol->set_setter(accessor);
	return SymbolBuilder<AccessorSymbol>(*m_table, accessor);
}

// =========================================================================
// AccessorSymbol
// =========================================================================

SymbolBuilder<AccessorSymbol>::SymbolBuilder(SymbolTable& table, AccessorSymbol* symbol)
	: SymbolBuilderBase(table)
{
	m_symbol = symbol;
}

SymbolBuilder<AccessorSymbol>::SymbolBuilder(CompilationContext& context, AccessorSymbol* symbol)
	: SymbolBuilder(context.get_semantic_model().get_table(), symbol) { }

SymbolBuilder<AccessorSymbol>::SymbolBuilder(SymbolTable& table, bool isGetter, SymbolAccesibility access, PropertySymbol* property)
	: SymbolBuilderBase(table)
{
	m_symbol = isGetter
		? m_factory.create_getter(property)
		: m_factory.create_setter(property);

	m_symbol->set_accesibility(access);
}

SymbolBuilder<AccessorSymbol>::SymbolBuilder(CompilationContext& context, bool isGetter, SymbolAccesibility access, PropertySymbol* property)
	: SymbolBuilder(context.get_semantic_model().get_table(), isGetter, access, property) { }

SymbolBuilder<AccessorSymbol>& SymbolBuilder<AccessorSymbol>::add_parameter(std::wstring_view name, StructSymbol* type, EscapeContract escapeContract)
{
	ParameterSymbol* parameter = m_factory.create_parameter(name, m_symbol, type, escapeContract);
	m_symbol->on_symbol_declared(parameter);
	return *this;
}

SymbolBuilder<AccessorSymbol>& SymbolBuilder<AccessorSymbol>::set_callback(FuncHandler callback)
{
	if (callback == nullptr)
		throw std::invalid_argument("accessor callback cannot be null");

	m_symbol->set_calling_convention(CallingConvention::NativeSync);
	m_symbol->set_function_pointer(reinterpret_cast<void*>(callback));
	m_symbol->set_effects_computed(true);
	return *this;
}

SymbolBuilder<AccessorSymbol>& SymbolBuilder<AccessorSymbol>::set_may_throw(bool value)
{
	m_symbol->get_effect_summary().mayThrow = value;
	return *this;
}

SymbolBuilder<AccessorSymbol>& SymbolBuilder<AccessorSymbol>::set_throws_type(StructSymbol* type)
{
	if (type != nullptr)
	{
		MethodEffectSummary& summary = m_symbol->get_effect_summary();
		summary.mayThrow = true;
		summary.thrownTypes.insert(type);
	}

	return *this;
}

SymbolBuilder<AccessorSymbol>& SymbolBuilder<AccessorSymbol>::set_mutates_instance(bool value)
{
	m_symbol->get_effect_summary().mutatesInstance = value;
	return *this;
}

SymbolBuilder<AccessorSymbol>& SymbolBuilder<AccessorSymbol>::set_mutates_static(bool value)
{
	m_symbol->get_effect_summary().mutatesStatic = value;
	return *this;
}

SymbolBuilder<AccessorSymbol>& SymbolBuilder<AccessorSymbol>::set_mutates_arguments(bool value)
{
	m_symbol->get_effect_summary().mutatesArguments = value;
	return *this;
}

SymbolBuilder<AccessorSymbol>& SymbolBuilder<AccessorSymbol>::set_has_unknown_side_effects(bool value)
{
	m_symbol->get_effect_summary().hasUnknownSideEffects = value;
	return *this;
}

SymbolBuilder<AccessorSymbol>& SymbolBuilder<AccessorSymbol>::set_instance_escape(EscapeContract escapeContract)
{
	m_symbol->set_instance_escape_contract(escapeContract);
	return *this;
}

SymbolBuilder<AccessorSymbol>& SymbolBuilder<AccessorSymbol>::set_return_escape(ReturnContract returnContract)
{
	m_symbol->set_return_contract(returnContract);
	return *this;
}

SymbolBuilder<AccessorSymbol>& SymbolBuilder<AccessorSymbol>::promise_pure_function(bool value)
{
	apply_pure_promise(m_symbol, value);
	return *this;
}

// =========================================================================
// TypeParameterSymbol
// =========================================================================

SymbolBuilder<TypeParameterSymbol>::SymbolBuilder(SymbolTable& table, std::wstring_view name, SyntaxSymbol* parent)
	: SymbolBuilderBase(table)
{
	bool isMethodParent = parent != nullptr && parent->get_kind() == SyntaxKind::FunctionDeclaration;
	bool isTypeParent = parent != nullptr && parent->is_type();

	if (isMethodParent)
		m_symbol = m_factory.create_type_parameter(name, static_cast<MethodSymbol*>(parent));
	else if (isTypeParent)
		m_symbol = m_factory.create_type_parameter(name, static_cast<StructSymbol*>(parent));

	if (m_symbol != nullptr && parent != nullptr)
		parent->on_symbol_declared(m_symbol);
}

SymbolBuilder<TypeParameterSymbol>::SymbolBuilder(CompilationContext& context, std::wstring_view name, SyntaxSymbol* parent)
	: SymbolBuilder(context.get_semantic_model().get_table(), name, parent) { }

SymbolBuilder<TypeParameterSymbol>& SymbolBuilder<TypeParameterSymbol>::add_constraint(StructSymbol* constraint)
{
	if (constraint != nullptr)
		m_symbol->add_constraint(constraint);

	return *this;
}
