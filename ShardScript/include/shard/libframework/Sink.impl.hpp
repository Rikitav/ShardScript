#pragma once
#include <shard/libframework/Sink.hpp>

#include <cassert>

namespace shard
{
	template <class T>
	void Heaped<T>::give_back()
	{
		if (m_value == nullptr)
			return;

		if (GarbageCollector* collector = m_value.get_collector())
			collector->release(m_value.get_memory());

		m_value = ObjectInstance::null();
	}

	template <class T>
	Heaped<T>::Heaped(T value)
		: m_value(value)
	{
		if (m_value == nullptr)
			return;

		GarbageCollector* collector = m_value.get_collector();
		assert(collector != nullptr && "a heaped claim needs the collector that counts it");

		if (collector == nullptr)
		{
			m_value = ObjectInstance::null();
			return;
		}

		// a fresh block is born holding no counts, so a holder always adopts one of its own
		if (!collector->is_heap_backed(m_value.get_memory()))
		{
			// frame storage dies with its frame, and retain ignores a pinned payload, so the
			// value is copied onto the heap before it is claimed
			ObjectInstance copy = collector->allocate_instance(m_value.get_shape());
			collector->copy_payload(copy.get_memory(), m_value.get_memory(), m_value.get_shape(), true);

			m_value = copy;
		}

		collector->retain(m_value.get_memory());
	}

	template <class T>
	Heaped<T>::~Heaped()
	{
		give_back();
	}

	template <class T>
	Heaped<T>& Heaped<T>::operator=(Heaped<T>&& other) noexcept
	{
		if (this != &other)
		{
			give_back();
			m_value = std::exchange(other.m_value, ObjectInstance::null());
		}

		return *this;
	}

	template <class T>
	T Heaped<T>::release_ownership()
	{
		return std::exchange(m_value, ObjectInstance::null());
	}
}
