#pragma once
#include <shard/Definitions.hpp>

#include <shard/semantic/SyntaxSymbol.hpp>
#include <shard/semantic/StandardTypes.hpp>
#include <shard/semantic/SymbolInterner.hpp>
#include <shard/semantic/symbols/ArrayTypeSymbol.hpp>
#include <shard/semantic/symbols/GenericMethodSymbol.hpp>
#include <shard/semantic/symbols/GenericTypeSymbol.hpp>
#include <shard/semantic/symbols/NamespaceSymbol.hpp>
#include <shard/semantic/symbols/NullableTypeSymbol.hpp>
#include <shard/semantic/symbols/StructSymbol.hpp>
#include <shard/parsing/SyntaxNode.hpp>

#include <gmt/Arena.hpp>
#include <gmt/Containers.hpp>
#include <gmt/Ref.hpp>

#include <cstddef>
#include <array>
#include <span>
#include <unordered_map>
#include <optional>
#include <vector>

namespace shard
{
	/// <summary>
	/// Owns every symbol a compilation creates: the arena they live in, the primitive types, the
	/// table that maps a syntax node to its symbol, and the interner that makes composite types
	/// unique.
	/// </summary>
	class SHARD_API SymbolTable
	{
		// ---- fields ------------------------------------------------------------

		gmt::Arena m_arena;
		NamespaceSymbol* m_rootNamespace = nullptr;
		std::size_t m_indexedRootMembers = 0;
		gmt::unordered_map<gmt::StringReference, gmt::vector<MethodSymbol*>> m_rootFunctions;

		/// <summary>
		/// The primitive types, resolved once when the table is built.
		/// </summary>
		StructSymbol* m_void = nullptr;
		StructSymbol* m_boolean = nullptr;
		StructSymbol* m_integer = nullptr;
		StructSymbol* m_float = nullptr;
		StructSymbol* m_char = nullptr;
		StructSymbol* m_string = nullptr;
		StructSymbol* m_array = nullptr;
		StructSymbol* m_nativeInteger = nullptr;
		StructSymbol* m_byte = nullptr;
		StructSymbol* m_null = nullptr;

		gmt::unordered_map<const SyntaxNode*, SyntaxSymbol*> m_nodeToSymbolMap;
		gmt::unordered_map<SyntaxSymbol*, const SyntaxNode*> m_symbolToNodeMap;

		/// <summary>
		/// The inferred or explicit call-site type arguments per invocation node, consumed by the
		/// emitter to build instantiations.
		/// </summary>
		gmt::unordered_map<const SyntaxNode*, gmt::vector<StructSymbol*>> m_nodeTypeArguments;

		SymbolInterner m_interner;

		/// <summary>
		/// The well-known standard library slots.
		/// </summary>
		std::array<SyntaxSymbol*, static_cast<std::size_t>(StandardTypes::Count)> m_standardTypes{};

		/// <summary>
		/// The declared native payload sizes, keyed by the declaring type.
		/// </summary>
		gmt::unordered_map<const StructSymbol*, std::uint32_t> m_nativeStorage;

		// ---- methods -----------------------------------------------------------

		void resolve_primitives();
		void resolve_interfaces();
		void resolve_primitive_printables();
		void resolve_primitive_hashables();
		void resolve_primitive_comparables();
		void resolve_equality();
		void resolve_enumerables();
		void resolve_exceptions();
		void resolve_async_types();

	public:
		// ---- ctors -------------------------------------------------------------

		SymbolTable();
		~SymbolTable() = default;

		SymbolTable(const SymbolTable&) = delete;
		SymbolTable& operator=(const SymbolTable&) = delete;

		// ---- methods -----------------------------------------------------------

		// ---- arena and namespaces ----------------------------------------------

		gmt::Arena& get_arena();
		NamespaceSymbol* get_root_namespace() const;
		std::span<MethodSymbol* const> find_root_functions(std::wstring_view name);

		template<typename T, typename... Args>
		T* emplace(Args&&... args);

		template<typename T>
		std::span<T> emplace_array(std::size_t count);

		// ---- node binding ------------------------------------------------------

		template<typename T, typename... Args> requires std::is_constructible_v<T, Args&&...>
		T* bind_symbol(const SyntaxNode* node, Args&&... args);

		template<typename T>
		T* bind_symbol(const SyntaxNode* node, T* symbol);

		SyntaxSymbol* lookup_symbol(const SyntaxNode* node);
		const SyntaxNode* lookup_node(SyntaxSymbol* symbol);

		void bind_type_arguments(const SyntaxNode* node, std::span<StructSymbol* const> typeArguments);
		std::span<StructSymbol* const> lookup_type_arguments(const SyntaxNode* node) const;

		// ---- composite types ---------------------------------------------------

		ArrayTypeSymbol* find_array_type(StructSymbol* underlaying) const;
		ArrayTypeSymbol* find_array_type(StructSymbol* underlaying, std::size_t size) const;
		GenericTypeSymbol* find_generic_type(StructSymbol* underlaying, std::span<StructSymbol* const> typeArguments) const;
		GenericMethodSymbol* find_generic_method(MethodSymbol* underlaying, std::span<StructSymbol* const> typeArguments) const;
		NullableTypeSymbol* find_nullable_type(StructSymbol* underlaying) const;

		ArrayTypeSymbol* find_or_create_array_type(StructSymbol* underlaying);
		ArrayTypeSymbol* find_or_create_array_type(StructSymbol* underlaying, std::size_t size);
		GenericTypeSymbol* find_or_create_generic_type(StructSymbol* underlaying, std::span<StructSymbol* const> typeArguments);

		/// <summary>
		/// The span form needs a backing array for its arguments, while a registration has them as
		/// separate symbols: this collects them once instead of every library wrapper building the
		/// array itself.
		/// </summary>
		template<typename TFirstTypeArgument, typename... TRestTypeArguments>
			requires (std::is_base_of_v<SyntaxSymbol, std::remove_cv_t<TFirstTypeArgument>>
				&& (std::is_base_of_v<SyntaxSymbol, std::remove_cv_t<TRestTypeArguments>> && ...))
		GenericTypeSymbol* find_or_create_generic_type(StructSymbol* underlaying, TFirstTypeArgument* first, TRestTypeArguments*... rest)
		{
			StructSymbol* collected[] = { static_cast<StructSymbol*>(first), static_cast<StructSymbol*>(rest)... };
			return find_or_create_generic_type(underlaying, std::span<StructSymbol* const>(collected, sizeof...(rest) + 1));
		}

		GenericMethodSymbol* find_or_create_generic_method(MethodSymbol* underlaying, std::span<StructSymbol* const> typeArguments, StructSymbol* returnType);
		NullableTypeSymbol* find_or_create_nullable_type(StructSymbol* underlaying);

		// ---- primitives --------------------------------------------------------

		StructSymbol* get_void_primitive() const;
		StructSymbol* get_boolean_primitive() const;
		StructSymbol* get_integer_primitive() const;
		StructSymbol* get_float_primitive() const;
		StructSymbol* get_char_primitive() const;
		StructSymbol* get_string_primitive() const;
		StructSymbol* get_array_primitive() const;
		StructSymbol* get_nint_primitive() const;
		StructSymbol* get_byte_primitive() const;
		StructSymbol* get_null_primitive() const;

		// ---- standard types ----------------------------------------------------

		SyntaxSymbol* get_standard_type(StandardTypes type);
		void set_standard_type(StandardTypes type, SyntaxSymbol* symbol);

		// ---- native storage ----------------------------------------------------

		/// <summary>
		/// The one memory fact a library declares about its own type: the payload is a C value, so
		/// the collector must not box or scan it. Zero bytes means derive it from the fields.
		/// </summary>
		void declare_native_storage(StructSymbol* type, std::uint32_t declaredBytes = 0);
		bool is_native_storage(const StructSymbol* type) const;
		std::uint32_t get_declared_native_bytes(const StructSymbol* type) const;
	};
}

#include <shard/semantic/SymbolTable.impl.hpp>