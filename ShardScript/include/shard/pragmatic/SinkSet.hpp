#pragma once
#include <shard/Definitions.hpp>

#include <cstdint>

namespace shard
{
	/// <summary>
	/// The destinations a value may become reachable from. Unlike an escape level a sink is
	/// relative: THIS and PARAMETER(j) name a value at the caller's call site, so the caller decides
	/// whether that destination outlives the frame.
	/// <para>bit 0 TOP - storage that always outlives the frame. bit 1 RETURN - the method result.
	/// bit 2 THIS - the receiver. bits 3.. PARAMETER(j) - the j-th explicit parameter.</para>
	/// <para>Inside a method body the named sinks are symbolic: a parameter summary is the sink set
	/// of that parameter, and a call site substitutes the actual receiver, arguments and result for
	/// the names.</para>
	/// </summary>
	class SinkSet
	{
		// ---- fields ------------------------------------------------------------

		std::uint64_t m_bits = 0;

		// ---- ctors -------------------------------------------------------------

		constexpr explicit SinkSet(std::uint64_t bits) : m_bits(bits) { }

	public:
		// ---- fields ------------------------------------------------------------

		static constexpr std::uint64_t TOP = 1ull << 0;
		static constexpr std::uint64_t RETURN = 1ull << 1;
		static constexpr std::uint64_t THIS = 1ull << 2;
		static constexpr std::uint32_t PARAMETER_BASE = 3;
		static constexpr std::uint32_t MAX_PARAMETERS = 61;

		// ---- ctors -------------------------------------------------------------

		constexpr SinkSet() = default;

		// ---- methods -----------------------------------------------------------

		// ---- construction ------------------------------------------------------

		static constexpr SinkSet none()
		{
			return SinkSet();
		}

		static constexpr SinkSet top()
		{
			return SinkSet(TOP);
		}

		static constexpr SinkSet receiver()
		{
			return SinkSet(THIS);
		}

		/// <summary>
		/// The sink of one explicit parameter. A declaration with more parameters than the bitset
		/// holds gives up on precision rather than silently dropping a sink.
		/// </summary>
		static SinkSet parameter(std::uint32_t index)
		{
			if (index >= MAX_PARAMETERS)
				return top();

			return SinkSet(1ull << (PARAMETER_BASE + index));
		}

		// ---- queries -----------------------------------------------------------

		constexpr bool empty() const
		{
			return m_bits == 0;
		}

		constexpr bool has_top() const
		{
			return (m_bits & TOP) != 0;
		}

		constexpr bool has_receiver() const
		{
			return (m_bits & THIS) != 0;
		}

		constexpr bool has_parameter(std::uint32_t index) const
		{
			if (index >= MAX_PARAMETERS)
				return false;

			return (m_bits & (1ull << (PARAMETER_BASE + index))) != 0;
		}

		// ---- operators ---------------------------------------------------------

		constexpr SinkSet operator|(const SinkSet& other) const
		{
			return SinkSet(m_bits | other.m_bits);
		}

		constexpr SinkSet& operator|=(const SinkSet& other)
		{
			m_bits |= other.m_bits;
			return *this;
		}

		constexpr bool operator==(const SinkSet& other) const
		{
			return m_bits == other.m_bits;
		}

		constexpr bool operator!=(const SinkSet& other) const
		{
			return m_bits != other.m_bits;
		}
	};
}