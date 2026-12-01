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

		// bits 0..27 count the incoming references held by fields of heap objects;
		// only a heap-to-object store changes them, a stack slot never does
		static constexpr std::uint32_t REFERENCE_COUNT_MASK = 0x0FFFFFFFu;
		static constexpr std::uint32_t FINALIZED = 1u << 28;			// the type's drop already ran, so it never runs twice
		static constexpr std::uint32_t MARKED = 1u << 29;			// reachable from a frame slot; lives only inside a ZCT pass
		static constexpr std::uint32_t LISTED_IN_ZCT = 1u << 30;	// already queued, so a second drop to zero cannot duplicate it
		static constexpr std::uint32_t STACK_PINNED = 1u << 31;	// frame-resident or eval entry: never counted, never freed

		// eval entries only: the payload holds a reference to the value rather than
		// the value itself. Pinned objects carry no counts, so the bit is free here
		static constexpr std::uint32_t ENTRY_TAG = 1u << 28;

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