#pragma once
#include <shard/semantic/SymbolTable.hpp>

namespace shard
{
	template<typename T, typename... Args> requires std::is_constructible_v<T, Args&&...>
	SHARD_FORCE_INLINE T* SymbolTable::bind_symbol(const SyntaxNode* node, Args&&... args)
	{
		static_assert(std::is_base_of_v<SyntaxSymbol, T>, "bound symbol must derive from SyntaxSymbol");

		T* symbol = m_arena.emplace_obj<T>(std::forward<Args>(args)...);
		m_nodeToSymbolMap[node] = symbol;
		m_symbolToNodeMap.try_emplace(symbol, node);
		return symbol;
	}

	template<typename T>
	SHARD_FORCE_INLINE T* SymbolTable::bind_symbol(const SyntaxNode* node, T* symbol)
	{
		static_assert(std::is_base_of_v<SyntaxSymbol, T>, "bound symbol must derive from SyntaxSymbol");

		m_nodeToSymbolMap[node] = symbol;
		m_symbolToNodeMap.try_emplace(symbol, node);
		return symbol;
	}

	template<typename T, typename... Args>
	SHARD_FORCE_INLINE T* SymbolTable::emplace(Args&&... args)
	{
		return m_arena.emplace_obj<T>(std::forward<Args>(args)...);
	}

	template<typename T>
	SHARD_FORCE_INLINE std::span<T> SymbolTable::emplace_array(std::size_t count)
	{
		return m_arena.emplace_array<T>(count);
	}
}