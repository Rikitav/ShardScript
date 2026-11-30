#pragma once
#include <shard/Definitions.hpp>

#include <shard/pragmatic/EscapeChannels.hpp>

namespace shard
{
	enum class PlacementVerdict
	{
		// storage inside the frame's own locals region
		Stack,

		// storage is this frame's return slot: the caller's buffer, handed down
		ReturnSlot,

		Heap
	};

	// both non-heap verdicts keep the payload inside the frame's storage chain; the
	// difference is which end of it owns the bytes
	constexpr bool is_frame_storage(PlacementVerdict verdict)
	{
		return verdict != PlacementVerdict::Heap;
	}

	struct SHARD_API AllocationSiteVerdict
	{
		EscapeLevel level = EscapeLevel::NoEscape;
		EscapeChannel channels = EscapeChannel::None;
		PlacementVerdict verdict = PlacementVerdict::Stack;
	};
}