#pragma once
#include <shard/libframework/ScopedPin.hpp>

namespace shard
{
	inline ScopedPin::ScopedPin(GarbageCollector& collector, ObjectInstance value)
		: m_collector(collector)
	{
		m_collector.pin(value);
	}

	inline ScopedPin::~ScopedPin()
	{
		m_collector.unpin(1);
	}

	inline PinBatch::PinBatch(GarbageCollector& collector)
		: m_collector(collector)
	{ }

	inline PinBatch::~PinBatch()
	{
		if (m_count > 0)
			m_collector.unpin(m_count);
	}

	inline void PinBatch::add(ObjectInstance value)
	{
		m_collector.pin(value);
		++m_count;
	}
}
