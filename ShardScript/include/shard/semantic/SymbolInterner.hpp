#pragma once
#include <shard/Definitions.hpp>

#include <shard/semantic/SyntaxSymbol.hpp>

#include <gmt/Containers.hpp>
#include <gmt/Ref.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace shard
{
	/// <summary>
	/// Hash-consing interner for composite symbols. Keys are word sequences compared in full on
	/// every probe, so distinct types can never merge; insertion only, never removal.
	/// </summary>
	class SHARD_API SymbolInterner
	{
	public:
		// ---- types -------------------------------------------------------------

		/// <summary>
		/// One slot of the table. A null symbol marks an empty slot.
		/// </summary>
		struct Entry
		{
			SyntaxSymbol* symbol = nullptr;
			const std::uint64_t* words = nullptr;
			std::uint16_t count = 0;
		};

	private:
		// ---- fields ------------------------------------------------------------

		static constexpr std::size_t KeyChunkWords = 512;

		/// <summary>
		/// Chunk storage is allocated and released through gmt::mem_* because a header-defined
		/// container may be destroyed by a different module than the one that created it.
		/// </summary>
		struct KeyChunk
		{
			std::uint64_t* words = nullptr;

			KeyChunk() = default;

			explicit KeyChunk(std::size_t wordCount) :
				words(static_cast<std::uint64_t*>(gmt::mem_alloc(wordCount * sizeof(std::uint64_t))))
			{ }

			~KeyChunk() { gmt::mem_free(words); }

			KeyChunk(const KeyChunk&) = delete;
			KeyChunk& operator=(const KeyChunk&) = delete;

			KeyChunk(KeyChunk&& other) noexcept :
				words(other.words)
			{
				other.words = nullptr;
			}

			KeyChunk& operator=(KeyChunk&& other) noexcept
			{
				if (this != &other)
				{
					gmt::mem_free(words);
					words = other.words;
					other.words = nullptr;
				}

				return *this;
			}
		};

		gmt::vector<Entry> m_slots;
		std::size_t m_count = 0;

		/// <summary>
		/// Keys are copied into owned chunks: they must outlive every probe, and chunk arrays never
		/// move once allocated.
		/// </summary>
		gmt::vector<KeyChunk> m_keyChunks;
		std::size_t m_keyChunkUsed = 0;

		// ---- methods -----------------------------------------------------------

		void grow();
		const std::uint64_t* store_key(const std::uint64_t* words, std::uint16_t count);

	public:
		// ---- ctors -------------------------------------------------------------

		SymbolInterner();
		~SymbolInterner() = default;

		SymbolInterner(const SymbolInterner&) = delete;
		SymbolInterner& operator=(const SymbolInterner&) = delete;

		// ---- methods -----------------------------------------------------------

		SyntaxSymbol* find(const std::uint64_t* words, std::uint16_t count) const;
		void insert(const std::uint64_t* words, std::uint16_t count, SyntaxSymbol* symbol);
	};
}