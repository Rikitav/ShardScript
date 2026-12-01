#pragma once
#include <shard/Definitions.hpp>

namespace shard
{
	// How far a value handed to a native callee travels: BORROWED_REFERENCE read/mutate
	// only, INSTANCE_BOUNDED stored in the receiver, GLOBAL stored anywhere. Managed code
	// declares nothing; the sink analysis infers these from the body.
	enum class EscapeContract
	{
		BORROWED_REFERENCE,
		INSTANCE_BOUNDED,
		GLOBAL,
	};

	inline constexpr EscapeContract ESC_BORROW = EscapeContract::BORROWED_REFERENCE;
	inline constexpr EscapeContract ESC_BOUNDED = EscapeContract::INSTANCE_BOUNDED;
	inline constexpr EscapeContract ESC_GLOBAL = EscapeContract::GLOBAL;
}