#pragma once
#include <shard/Definitions.hpp>

#include <shard/libframework/ArrayView.hpp>
#include <shard/runtime/ObjectInstance.hpp>

#include <cstdint>
#include <string_view>
#include <type_traits>

namespace shard
{
	/// <summary>
	/// One field of an instance, read and written without the caller naming the slot twice or
	/// re-wrapping a reference by hand. This is the plumbing three libraries each hand-rolled as
	/// their own read_field_ref, and the scalar pairs behind every get_field plus as_integer.
	/// </summary>
	class FieldView
	{
		ObjectInstance m_instance;
		std::uint32_t m_slot;

	public:
		// ---- ctors -------------------------------------------------------------

		FieldView(ObjectInstance instance, std::uint32_t slot)
			: m_instance(instance), m_slot(slot) { }

		// ---- methods -----------------------------------------------------------

		bool is_null() const
		{
			return m_instance.is_null();
		}

		/// <summary>
		/// The value the field holds, re-wrapped under its own shape when that shape is a
		/// reference: the slot may be declared wider than what it points at.
		/// </summary>
		ObjectInstance read() const
		{
			if (m_instance.is_null())
				return ObjectInstance::null();

			ObjectInstance value = m_instance.get_field(m_slot);
			if (value.get_shape() != nullptr && value.get_shape()->is_reference())
				return value.retype(value.get_shape());

			return value;
		}

		/// <summary>
		/// Stores a reference, counting it as the language's own field write does. Nothing comes
		/// back: the claim a store establishes is minted by FuncCallState::store_field, which is
		/// the call that knows the instance is the receiver.
		/// </summary>
		void write(ObjectInstance value)
		{
			m_instance.set_field(m_slot, value);
		}

		/// <summary>
		/// The field read as an array, for the fields that hold one.
		/// </summary>
		ArrayView elements() const
		{
			return ArrayView(read());
		}

		/// <summary>
		/// A scalar field by value. Only the kinds the engine stores in a cell.
		/// </summary>
		template <class T>
		T read_as() const		{
			const ObjectInstance value = read();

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
		void write_as(T value)
		{
			if constexpr (std::is_same_v<T, bool>)
				m_instance.get_field(m_slot).write_boolean(value);
			else if constexpr (std::is_same_v<T, std::int64_t>)
				m_instance.get_field(m_slot).write_integer(value);
			else if constexpr (std::is_same_v<T, double>)
				m_instance.get_field(m_slot).write_float(value);
			else if constexpr (std::is_same_v<T, wchar_t>)
				m_instance.get_field(m_slot).write_char(value);
			else if constexpr (std::is_same_v<T, std::uintptr_t>)
				m_instance.get_field(m_slot).write_pointer(reinterpret_cast<std::byte*>(value));
			else
				static_assert(sizeof(T) == 0, "no cell holds this kind");
		}
	};
}
