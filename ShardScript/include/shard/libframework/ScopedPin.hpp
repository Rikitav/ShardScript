#pragma once
#include <shard/Definitions.hpp>

#include <shard/runtime/GarbageCollector.hpp>
#include <shard/runtime/ObjectInstance.hpp>

namespace shard
{
	// Keeps a value alive while native code holds it in a local: the store that makes it
	// reachable may itself allocate and reconcile. pin/unpin is LIFO, so it must not
	// outlive its scope; the destructor releases it.
	class ScopedPin
	{
		GarbageCollector& m_collector;

	public:
		ScopedPin(GarbageCollector& collector, ObjectInstance value);
		~ScopedPin();

		ScopedPin(const ScopedPin&) = delete;
		ScopedPin& operator=(const ScopedPin&) = delete;
	};

	// ScopedPin for a group: add() pins, the destructor releases them together. For values
	// accumulated in a C++ container across a loop that allocates.
	class PinBatch
	{
		GarbageCollector& m_collector;
		std::size_t m_count = 0;

	public:
		explicit PinBatch(GarbageCollector& collector);
		~PinBatch();

		PinBatch(const PinBatch&) = delete;
		PinBatch& operator=(const PinBatch&) = delete;

		void add(ObjectInstance value);
	};
}

#include <shard/libframework/ScopedPin.impl.hpp>
