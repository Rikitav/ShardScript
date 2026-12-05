#pragma once
#include <shard/Definitions.hpp>

#include <shard/runtime/ObjectInstance.hpp>

#include <cstdint>
#include <string_view>
#include <type_traits>

namespace shard
{
	/// <summary>
	/// An array instance seen as its length and its elements, so the caller stops pairing
	/// array_length with array_element and re-deriving the element shape on every access.
	///
	/// It claims nothing about a stored value: what bounds an element is the array holding it,
	/// and the view is not told where that array came from. A store into the receiver's own field
	/// is where that is known, and FieldView is where the claim is made.
	/// </summary>
	class ArrayView
	{
		ObjectInstance m_array;

	public:
		// ---- ctors -------------------------------------------------------------

		ArrayView(ObjectInstance array)
			: m_array(array) { }

		// ---- methods -----------------------------------------------------------

		bool is_null() const
		{
			return m_array.is_null();
		}

		/// <summary>
		/// The instance itself, for the pieces that take one - ArrayAdapter, say.
		/// </summary>
		ObjectInstance raw() const
		{
			return m_array;
		}

		/// <summary>
		/// Zero for a null array, so a loop over it needs no separate guard.
		/// </summary>
		std::int64_t length() const
		{
			return m_array.array_length();
		}

		/// <summary>
		/// One element, under the array's own element shape. Bounds checking stays with the
		/// caller, exactly as the engine's own array opcodes leave it.
		/// </summary>
		ObjectInstance at(std::int64_t index) const
		{
			return m_array.array_element(index);
		}

		/// <summary>
		/// Stores an element, counting it as the language's own element write does.
		/// </summary>
		void set_at(std::int64_t index, ObjectInstance value)
		{
			m_array.set_array_element(index, value);
		}

		/// <summary>
		/// Empties an element, which drops whatever it held.
		/// </summary>
		void clear_at(std::int64_t index)
		{
			m_array.clear_array_element(index);
		}

		/// <summary>
		/// The storage of a byte array: one shared block every element points into.
		/// </summary>
		std::uint8_t* bytes() const
		{
			return m_array.byte_array_data();
		}

		/// <summary>
		/// A cell element by value. Only the kinds the engine stores in a cell.
		/// </summary>
		template <class T>
		T at_as(std::int64_t index) const
		{
			const ObjectInstance value = at(index);

			if constexpr (std::is_same_v<T, bool>)
				return value.as_boolean();
			else if constexpr (std::is_same_v<T, std::int64_t>)
				return value.as_integer();
			else if constexpr (std::is_same_v<T, double>)
				return value.as_float();
			else if constexpr (std::is_same_v<T, wchar_t>)
				return value.as_char();
			else if constexpr (std::is_same_v<T, std::uintptr_t>)
				return value.as_nint();
			else if constexpr (std::is_same_v<T, std::wstring_view>)
				return value.as_string();
			else
				static_assert(sizeof(T) == 0, "no cell holds this kind");
		}

		template <class T>
		void set_at_as(std::int64_t index, T value)
		{
			ObjectInstance cell = at(index);

			if constexpr (std::is_same_v<T, bool>)
				cell.write_boolean(value);
			else if constexpr (std::is_same_v<T, std::int64_t>)
				cell.write_integer(value);
			else if constexpr (std::is_same_v<T, double>)
				cell.write_float(value);
			else if constexpr (std::is_same_v<T, wchar_t>)
				cell.write_char(value);
			else if constexpr (std::is_same_v<T, std::uintptr_t>)
				cell.write_pointer(reinterpret_cast<std::byte*>(value));
			else
				static_assert(sizeof(T) == 0, "no cell holds this kind");
		}
	};
}
