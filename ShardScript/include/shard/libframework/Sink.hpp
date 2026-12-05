#pragma once
#include <shard/Definitions.hpp>

#include <shard/runtime/GarbageCollector.hpp>
#include <shard/runtime/ObjectInstance.hpp>

#include <type_traits>
#include <utility>

namespace shard
{
	// ---- ranks -----------------------------------------------------------------

	/// <summary>
	/// How far an object a native received may travel before the storage holding it dies.
	/// The engine already states this per parameter as an EscapeContract; the wrapper states the
	/// same fact as a type, so sinking a value further than its storage reaches does not compile.
	/// </summary>
	enum class SinkRank
	{
		Borrowed = 0,
		Bounded = 1,
		Heaped = 2,
	};

	// ---- the two claims --------------------------------------------------------

	/// <summary>
	/// A value valid for the duration of the call only: what every argument and every result
	/// built into the caller's storage is. It carries no count and releases nothing, because it
	/// claims nothing.
	/// </summary>
	template <class T>
	class Borrowed
	{
	protected:
		T m_value;

	public:
		// ---- aliases -----------------------------------------------------------

		using ValueType = T;

		static constexpr SinkRank Rank = SinkRank::Borrowed;

		// ---- ctors -------------------------------------------------------------

		/// <summary>
		/// Every raw instance already satisfies the weakest claim, so this conversion is
		/// implicit: signatures that take an ObjectInstance keep compiling.
		/// </summary>
		Borrowed(T value)
			: m_value(value) { }

		/// <summary>
		/// A stronger claim satisfies a weaker one.
		/// </summary>
		template <class From, class = std::enable_if_t<(static_cast<int>(From::Rank) > static_cast<int>(SinkRank::Borrowed))>>
		Borrowed(const From& other)
			: m_value(other.raw()) { }

		// ---- methods -----------------------------------------------------------

		bool is_null() const { return m_value == nullptr; }

		T raw() const { return m_value; }
	};

	/// <summary>
	/// A value that outlives the call because the receiver holds it: what a store into the
	/// receiver's own field produces. Still not counted by the holder, since the receiver's
	/// field is the reference that keeps it.
	/// </summary>
	template <class T>
	class Bounded
	{
	protected:
		T m_value;

	public:
		// ---- aliases -----------------------------------------------------------

		using ValueType = T;

		static constexpr SinkRank Rank = SinkRank::Bounded;

		// ---- ctors -------------------------------------------------------------

		/// <summary>
		/// Explicit: only a store into the receiver establishes this claim, and the caller has
		/// to say it is that receiver's field it is storing into.
		/// </summary>
		explicit Bounded(T value)
			: m_value(value) { }

		/// <summary>
		/// A stronger claim satisfies a weaker one.
		/// </summary>
		template <class From, class = std::enable_if_t<(static_cast<int>(From::Rank) > static_cast<int>(SinkRank::Bounded))>>
		Bounded(const From& other)
			: m_value(other.raw()) { }

		// ---- methods -----------------------------------------------------------

		bool is_null() const { return m_value == nullptr; }

		T raw() const { return m_value; }
	};

	// ---- the counted claim -----------------------------------------------------

	/// <summary>
	/// A value that lives until the collector reclaims it, and that its holder keeps alive with
	/// a reference count. Move-only: one count has one holder. Constructing one acquires the
	/// count, either by taking over an allocation or by promoting a frame-resident value onto
	/// the heap, so the claim is never a cast that can lie.
	/// </summary>
	template <class T>
	class Heaped
	{
		static_assert(std::is_same_v<T, ObjectInstance>, "only an ObjectInstance is counted so far");

		T m_value;

		void give_back();

	public:
		// ---- aliases -----------------------------------------------------------

		using ValueType = T;

		static constexpr SinkRank Rank = SinkRank::Heaped;

		// ---- ctors -------------------------------------------------------------

		Heaped(const Heaped&) = delete;
		Heaped& operator=(const Heaped&) = delete;

		Heaped(Heaped&& other) noexcept
			: m_value(std::exchange(other.m_value, ObjectInstance::null())) { }

		Heaped& operator=(Heaped&& other) noexcept;

		/// <summary>
		/// The promotion. A heap-backed value is retained; a frame-resident one is copied onto
		/// the heap first, because retain does nothing to a stack-pinned payload and the claim
		/// would then be false.
		/// </summary>
		explicit Heaped(T value);

		~Heaped();

		// ---- methods -----------------------------------------------------------

		/// <summary>
		/// Gives the count away, leaving an empty holder.
		/// </summary>
		T release_ownership();

		bool is_null() const { return m_value == nullptr; }

		T raw() const { return m_value; }
	};

	// ---- names -----------------------------------------------------------------

	template <class T> using BorrowedValue = Borrowed<T>;
	template <class T> using BoundedValue = Bounded<T>;
	template <class T> using HeapedValue = Heaped<T>;

	// ---- promotion -------------------------------------------------------------

	/// <summary>
	/// The one deliberate exception to the direction rule: acquires what it claims, so it
	/// cannot produce a claim the storage does not support.
	/// </summary>
	template <class Target, class T>
	Target sink_upcast(const Borrowed<T>& value)
	{
		static_assert(static_cast<int>(Target::Rank) > static_cast<int>(SinkRank::Borrowed),
			"sink_upcast only strengthens a claim");

		return Target(value.raw());
	}
}

#include <shard/libframework/Sink.impl.hpp>
