#pragma once
#include <shard/Definitions.hpp>

#include <cstddef>
#include <cstdint>

namespace shard
{
	class TypeShape;

	// The single header every object the runtime hands out carries: heap cells,
	// frame-resident objects, their inline field cells and eval-stack entries all
	// begin with it, so a bare reference address always identifies itself.
	//
	// The payload follows the header; TypeShape slot offsets, array lengths and
	// string data stay payload-relative, which keeps the layout of an object
	// independent of where it lives.
	struct ObjectHeader
	{
		const TypeShape* shape = nullptr;
		std::uint32_t control = 0;
		std::uint32_t payloadBytes = 0;

		// The control word has four partitions: a count, five state bits, and two
		// spare. The count keeps 24 bits because a single object cannot have more
		// than that many live referrers in this runtime, and the state bits below
		// are what the collector needs to tell one storage state from another.
		static constexpr std::uint32_t REFERENCE_COUNT_MASK = 0x00FFFFFFu;	// bits 0..23
		static constexpr std::uint32_t YOUNG = 1u << 24;			// listed in the young table: freed by the pass that graduates it, never before
		static constexpr std::uint32_t LISTED_IN_ZCT = 1u << 25;	// queued for a pass, so a second drop to zero cannot duplicate it
		static constexpr std::uint32_t FINALIZED = 1u << 26;		// the type's drop already ran, so it never runs twice
		static constexpr std::uint32_t MARKED = 1u << 27;			// reachable from a root; lives only inside a walk
		static constexpr std::uint32_t ENTRY_TAG = 1u << 28;		// eval entries only: the payload holds a reference to the value rather than the value itself
		static constexpr std::uint32_t STACK_PINNED = 1u << 29;	// frame-resident or eval entry: never counted, never freed
		// bits 30..31 are spare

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

		// handing storage out for a new construction starts that object's life over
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

	inline constexpr std::size_t OBJECT_HEADER_BYTES = 16;

	static_assert(sizeof(ObjectHeader) == OBJECT_HEADER_BYTES, "ObjectHeader must stay 16 bytes");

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