#include <shard/semantic/symbols/DelegateTypeSymbol.hpp>

#include <shard/semantic/symbols/ParameterSymbol.hpp>
#include <shard/semantic/symbols/TypeParameterSymbol.hpp>

#include <gmt/Containers.hpp>
#include <gmt/Interner.hpp>

using namespace shard;

DelegateTypeSymbol::DelegateTypeSymbol(std::wstring_view name, SyntaxSymbol* parent)
	: DelegateTypeSymbol(gmt::intern(name), parent) { }

DelegateTypeSymbol::DelegateTypeSymbol(gmt::StringReference name, SyntaxSymbol* parent)
	: StructSymbol(name, SyntaxKind::DelegateType, parent) { }

StructSymbol* DelegateTypeSymbol::get_return_type() const
{
	return m_returnType;
}

void DelegateTypeSymbol::set_return_type(StructSymbol* returnType)
{
	m_returnType = returnType;
}

const gmt::vector<ParameterSymbol*>& DelegateTypeSymbol::get_parameters() const
{
	return m_parameters;
}

void DelegateTypeSymbol::set_parameters(const gmt::vector<ParameterSymbol*>& parameters)
{
	m_parameters = parameters;
}

const gmt::vector<TypeParameterSymbol*>& DelegateTypeSymbol::get_type_parameters() const
{
	return type_parameters;
}

void DelegateTypeSymbol::set_type_parameters(const gmt::vector<TypeParameterSymbol*>& typeParameters)
{
	type_parameters = typeParameters;
}

bool DelegateTypeSymbol::get_is_async() const
{
	return m_isAsync;
}

void DelegateTypeSymbol::set_is_async(bool isAsync)
{
	m_isAsync = isAsync;
}

void DelegateTypeSymbol::on_symbol_declared(SyntaxSymbol* symbol)
{
	if (symbol == nullptr)
		return;

	switch (symbol->get_kind())
	{
		case SyntaxKind::Parameter:
		{
			m_parameters.push_back(static_cast<ParameterSymbol*>(symbol));
			break;
		}

		case SyntaxKind::TypeParameter:
		{
			type_parameters.push_back(static_cast<TypeParameterSymbol*>(symbol));
			break;
		}

		default:
			break;
	}

	// Do not call the base class implementation to avoid adding the unnedded symbols to the members of the delegate type.
	// Like constructors, fields, properties, etc. which are not relevant for delegate types.
	//tructSymbol::on_symbol_declared(symbol);
}
