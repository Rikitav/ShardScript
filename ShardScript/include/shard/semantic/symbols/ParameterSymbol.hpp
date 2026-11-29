#pragma once
#include <shard/Definitions.hpp>

#include <shard/parsing/SyntaxKind.hpp>
#include <shard/semantic/EscapeContract.hpp>
#include <shard/semantic/SyntaxSymbol.hpp>

#include <gmt/Arena.hpp>
#include <gmt/Interner.hpp>
#include <gmt/Ref.hpp>

#include <string_view>

namespace shard
{
	class StructSymbol;
	class ExpressionSyntax;

	class SHARD_API ParameterSymbol : public SyntaxSymbol
	{
		StructSymbol* m_type = nullptr;
		EscapeContract m_escapeContract = EscapeContract::GLOBAL;

	public:
		ParameterSymbol(std::wstring_view name, SyntaxSymbol* parent);
		ParameterSymbol(gmt::StringReference name, SyntaxSymbol* parent);
		ParameterSymbol(gmt::StringReference name, SyntaxSymbol* parent, EscapeContract escapeContract);
		virtual ~ParameterSymbol() = default;

		ParameterSymbol(const ParameterSymbol& other) = delete;
		ParameterSymbol& operator=(const ParameterSymbol& other) = delete;

		ParameterSymbol(ParameterSymbol&& other) = delete;
		ParameterSymbol& operator=(ParameterSymbol&& other) = delete;

		StructSymbol* get_type() const;
		void set_type(StructSymbol* type);

		EscapeContract get_escape_contract() const;
		void set_escape_contract(EscapeContract escapeContract);

	};
}