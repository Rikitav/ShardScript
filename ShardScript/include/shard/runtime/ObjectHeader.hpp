#pragma once
#include <shard/Definitions.hpp>

#include <cstddef>
#include <cstdint>

namespace shard
{
	/// <summary>
	/// The one thing an object's header says about the type it holds. This stays a declaration
	/// because the cycle is real: TypeShape.hpp includes this header, since a shape lays out the
	/// payload that this header prefixes.
	/// </summary>
	class TypeShape;

	/// <summary>
	/// The single header every object the runtime hands out carries: heap cells, frame-resident
	/// objects, their inline field cells and eval-stack entries all begin with it, so a bare
	/// reference address always identifies itself. The payload follows it, and every offset a
	/// shape records stays payload-relative, so an object's layout does not depend on where it
	/// lives.
	/// </summary>
	struct ObjectHeader
	{
		// ---- fields ------------------------------------------------------------

		const TypeShape* shape = nullptr;
		std::uint32_t control = 0;
		std::uint32_t payloadBytes = 0;

		// ---- control word ------------------------------------------------------

		/// <summary>
		/// Bits 0..23 count the incoming references. That is far beyond any fan-in this runtime
		/// produces, and the bits above it are what the collector needs to tell one storage state
		/// from another; 30 and 31 are spare.
		/// </summary>
		static constexpr std::uint32_t REFERENCE_COUNT_MASK = 0x00FFFFFFu;

		/// <summary>Listed in the young table: freed by the pass that graduates it, never before.</summary>
		static constexpr std::uint32_t YOUNG = 1u << 24;

		/// <summary>Queued for a pass, so a second drop to zero cannot queue it twice.</summary>
		static constexpr std::uint32_t LISTED_IN_ZCT = 1u << 25;

		/// <summary>The type's drop already ran, so it never runs twice.</summary>
		static constexpr std::uint32_t FINALIZED = 1u << 26;

		/// <summary>Reachable from a root; lives only inside a walk.</summary>
		static constexpr std::uint32_t MARKED = 1u << 27;

		/// <summary>Eval entries only: the payload holds a reference to the value rather than the value.</summary>
		static constexpr std::uint32_t ENTRY_TAG = 1u << 28;

		/// <summary>Frame-resident or eval entry: never counted, never freed.</summary>
		static constexpr std::uint32_t STACK_PINNED = 1u << 29;

		// ---- encoding queries --------------------------------------------------

		static constexpr bool is_finalized(std::uint32_t control)
		{
			return (control & FINALIZED) != 0;
		}

		static constexpr std::uint32_t reference_count(std::uint32_t control)
		{
			return control & REFERENCE_COUNT_MASK;
		}

		static constexpr bool is_marked(std::uint32_t control)
		{
			return (control & MARKED) != 0;
		}

		static constexpr bool is_listed(std::uint32_t control)
		{
			return (control & LISTED_IN_ZCT) != 0;
		}

		static constexpr bool is_young(std::uint32_t control)
		{
			return (control & YOUNG) != 0;
		}

		static constexpr bool is_stack_pinned(std::uint32_t control)
		{
			return (control & STACK_PINNED) != 0;
		}

		// ---- state -------------------------------------------------------------

		std::uint32_t get_reference_count() const
		{
			return reference_count(control);
		}

		bool is_stack_pinned() const
		{
			return is_stack_pinned(control);
		}

		bool is_marked() const
		{
			return is_marked(control);
		}

		bool is_listed_in_zct() const
		{
			return is_listed(control);
		}

		bool is_young() const
		{
			return shard::ObjectHeader::is_young(control);
		}

		void set_young()
		{
			control |= YOUNG;
		}

		void clear_young()
		{
			control &= ~YOUNG;
		}

		bool is_finalized() const
		{
			return shard::ObjectHeader::is_finalized(control);
		}

		void set_finalized()
		{
			control |= FINALIZED;
		}

		/// <summary>Handing storage out for a new construction starts that object's life over.</summary>
		void clear_finalized()
		{
			control &= ~FINALIZED;
		}

		void set_reference_count(std::uint32_t count)
		{
			control = (control & ~REFERENCE_COUNT_MASK) | (count & REFERENCE_COUNT_MASK);
		}

		void add_reference_count(std::uint32_t delta)
		{
			const std::uint32_t count = reference_count(control);
			const std::uint32_t raised = count + delta;
			set_reference_count(raised > REFERENCE_COUNT_MASK ? REFERENCE_COUNT_MASK : raised);
		}

		void subtract_reference_count()
		{
			const std::uint32_t count = reference_count(control);
			set_reference_count(count == 0 ? 0 : count - 1);
		}
	};

	// ---- layout ----------------------------------------------------------------

	inline constexpr std::size_t OBJECT_HEADER_BYTES = 16;

	static_assert(sizeof(ObjectHeader) == OBJECT_HEADER_BYTES, "ObjectHeader must stay 16 bytes");

	// ---- addressing ------------------------------------------------------------

	SHARD_FORCE_INLINE ObjectHeader* header_of(std::byte* payload)
	{
		return reinterpret_cast<ObjectHeader*>(payload - OBJECT_HEADER_BYTES);
	}

	SHARD_FORCE_INLINE const ObjectHeader* header_of(const std::byte* payload)
	{
		return reinterpret_cast<const ObjectHeader*>(payload - OBJECT_HEADER_BYTES);
	}

	SHARD_FORCE_INLINE std::byte* payload_of(ObjectHeader* header)
	{
		return reinterpret_cast<std::byte*>(header) + OBJECT_HEADER_BYTES;
	}

	SHARD_FORCE_INLINE std::size_t object_bytes(std::size_t payloadBytes)
	{
		return OBJECT_HEADER_BYTES + payloadBytes;
	}
}