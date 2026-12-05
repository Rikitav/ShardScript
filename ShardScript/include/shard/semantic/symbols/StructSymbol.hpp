#pragma once
#include <shard/Definitions.hpp>

#include <shard/parsing/SyntaxKind.hpp>
#include <shard/semantic/SyntaxSymbol.hpp>
#include <shard/semantic/symbols/ConstructorSymbol.hpp>
#include <shard/semantic/symbols/FieldSymbol.hpp>
#include <shard/semantic/symbols/IndexatorSymbol.hpp>
#include <shard/semantic/symbols/MemberSymbol.hpp>
#include <shard/semantic/symbols/MethodSymbol.hpp>
#include <shard/semantic/symbols/OperatorSymbol.hpp>
#include <shard/semantic/symbols/PropertySymbol.hpp>

#include <gmt/Arena.hpp>
#include <gmt/Containers.hpp>
#include <gmt/Ref.hpp>

#include <string_view>
#include <vector>

namespace shard
{
	/// <summary>
	/// A parameter of an enclosing generic type. The declaration stays here rather than an include,
	/// because TypeParameterSymbol derives from this class.
	/// </summary>
	class TypeParameterSymbol;

	/// <summary>
	/// One named type: what it derives from, what it implements, and the members declared in it. The
	/// member lists are the semantic model's public index of a type's surface, so they stay public.
	/// </summary>
	class SHARD_API StructSymbol : public MemberSymbol
	{
	public:
		// ---- fields ------------------------------------------------------------

		gmt::vector<StructSymbol*> interfaces;
		gmt::vector<TypeParameterSymbol*> type_parameters;

		gmt::vector<FieldSymbol*> fields;
		gmt::vector<PropertySymbol*> properties;
		gmt::vector<IndexatorSymbol*> indexators;
		gmt::vector<ConstructorSymbol*> constructors;
		gmt::vector<OperatorSymbol*> operators;
		gmt::vector<MethodSymbol*> methods;

		// ---- ctors -------------------------------------------------------------

		StructSymbol(std::wstring_view name, const SyntaxKind kind, SyntaxSymbol* parent);
		StructSymbol(gmt::StringReference name, const SyntaxKind kind, SyntaxSymbol* parent);
		virtual ~StructSymbol() = default;

		StructSymbol(const StructSymbol& other) = delete;
		StructSymbol& operator=(const StructSymbol& other) = delete;

		StructSymbol(StructSymbol&& other) = delete;
		StructSymbol& operator=(StructSymbol&& other) = delete;

		// ---- methods -----------------------------------------------------------

		bool is_type() const override;
		void on_symbol_declared(SyntaxSymbol* symbol) override;
	};
}