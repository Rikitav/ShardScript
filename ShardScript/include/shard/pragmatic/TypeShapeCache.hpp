#pragma once
#include <shard/Definitions.hpp>

#include <shard/pragmatic/TypeShape.hpp>

#include <shard/semantic/SemanticModel.hpp>
#include <shard/semantic/symbols/StructSymbol.hpp>

#include <gmt/Containers.hpp>
#include <gmt/Ref.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace shard
{
	/// <summary>
	/// Shapes outlive every value that points at them, so they live in a stable contiguous store and
	/// are addressed through a flat open-addressed index instead of one heap node per shape.
	/// </summary>
	class SHARD_API TypeShapeCache
	{
		// ---- fields ------------------------------------------------------------

		/// <summary>
		/// Nodes never move once pushed, so a TypeShape* handed to a caller (or registered by a
		/// native plugin) stays valid for the cache's lifetime.
		/// </summary>
		gmt::deque<TypeShape> m_shapes;

		/// <summary>
		/// The open-addressed key index: 0 means empty, otherwise shape index + 1.
		/// </summary>
		gmt::vector<std::uint32_t> m_buckets;
		std::size_t m_count = 0;

		static constexpr std::size_t MemoSize = 8;

		/// <summary>
		/// Last-hit memo. The same handful of shapes repeat on nearly every opcode, so a
		/// direct-mapped line avoids the table probe entirely.
		/// </summary>
		mutable const TypeShape* m_memo[MemoSize] = {};

		gmt::unordered_map<const StructSymbol*, std::uint32_t> m_nativeLayouts;

		// ---- methods -----------------------------------------------------------

		static std::size_t hash_key(const void* key);
		std::size_t probe(StructSymbol* keyType) const;
		void rehash(std::size_t capacity);
		void insert(StructSymbol* keyType);
		void remember(const TypeShape* shape) const;

		void build(TypeShape* shape, SemanticModel& model);

	public:
		// ---- ctors -------------------------------------------------------------

		TypeShapeCache();
		~TypeShapeCache() = default;

		TypeShapeCache(const TypeShapeCache&) = delete;
		TypeShapeCache& operator=(const TypeShapeCache&) = delete;

		// ---- methods -----------------------------------------------------------

		TypeShape* find_type_shape(SemanticModel& model, StructSymbol* baseType, std::span<StructSymbol* const> genericArgs = {}) const;
		// ---- native layout -----------------------------------------------------

		/// <summary>
		/// Declares that a type payload is a C value rather than a set of slots, so the
		/// collector neither boxes nor scans it. Zero bytes means derive the size from the fields.
		/// </summary>
		void declare_native_layout(StructSymbol* type, std::uint32_t declaredBytes = 0)
		{
			if (type != nullptr)
				m_nativeLayouts[type] = declaredBytes;
		}

		bool is_native_layout(const StructSymbol* type) const
		{
			return type != nullptr && m_nativeLayouts.find(type) != m_nativeLayouts.end();
		}

		std::uint32_t get_declared_native_bytes(const StructSymbol* type) const
		{
			if (type == nullptr)
				return 0;

			const auto it = m_nativeLayouts.find(type);
			return it != m_nativeLayouts.end() ? it->second : 0;
		}

		TypeShape* find_or_create_type_shape(SemanticModel& model, StructSymbol* baseType, std::span<StructSymbol* const> genericArgs = {});
	};
}