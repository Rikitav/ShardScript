#pragma once
#include <shard/Definitions.hpp>

#include <shard/runtime/ObjectInstance.hpp>

#include <cstdint>

namespace shard
{
	/// <summary>
	/// Iterates a script array from native code with a range-for loop.
	///
	/// An array is not IEnumerable: resolve_enumerables gives it a Length and nothing else, and
	/// the byte code emitter iterates it by index rather than through the protocol. This walks it
	/// the same way, with array_length and array_element, so it needs no call state and no virtual
	/// dispatch - unlike EnumerableAdapter, which is for the types that do implement the protocol.
	/// </summary>
	class SHARD_API ArrayAdapter
	{
		ObjectInstance m_array;

	public:
		class SHARD_API iterator
		{
			friend class ArrayAdapter;

			ObjectInstance m_array;
			std::int64_t m_index = 0;

			iterator(ObjectInstance array, std::int64_t index);

		public:
			iterator() = default;

			ObjectInstance operator*() const;
			iterator& operator++();

			bool operator==(const iterator& other) const;
			bool operator!=(const iterator& other) const;
		};

		ArrayAdapter(ObjectInstance array);

		// Bounds are the array's own, and a null array is empty, so begin() == end() without a
		// guard at the call site. Copying is allowed: the adapter holds a view and owns nothing.
		iterator begin() const;
		iterator end() const;
	};
}
