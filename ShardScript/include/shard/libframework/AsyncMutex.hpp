#pragma once
#include <shard/Definitions.hpp>

#include <atomic>
#include <cstddef>
#include <cstdint>

namespace shard
{
	/// <summary>
	/// Mutual exclusion for native code the async runtime calls into: concurrent collections,
	/// channels, model state, anything that must not interleave between tasks.
	/// <para>Wraps a libuv mutex, so it pairs with uv_cond_t waits on the event loop, and it is
	/// Lockable: std::lock_guard, std::unique_lock, std::scoped_lock and
	/// std::condition_variable_any work directly.</para>
	/// <para>Tasks all run on the loop thread, so a lock held across an await is reached by the
	/// next task on that same thread: re-entry fails fast instead of hanging the VM. Use
	/// <see cref="RecursiveAsyncMutex"/> where same-thread re-entry is intended.</para>
	/// </summary>
	class SHARD_API AsyncMutex
	{
		/// <summary>
		/// The uv_mutex_t, by value. uv.h stays out of this header so framework libraries keep
		/// building against the core's public includes.
		/// </summary>
		alignas(std::max_align_t) std::byte m_storage[64] = {};
		std::atomic<std::uint64_t> m_owner{ 0 };

	public:
		// ---- ctors -------------------------------------------------------------

		AsyncMutex();
		~AsyncMutex();

		AsyncMutex(const AsyncMutex&) = delete;
		AsyncMutex& operator=(const AsyncMutex&) = delete;

		// ---- methods -----------------------------------------------------------

		void lock();
		bool try_lock();
		void unlock();
	};

	/// <summary>
	/// The recursive counterpart: the owning thread may lock again, and the mutex is released only
	/// when the outermost unlock runs.
	/// </summary>
	class SHARD_API RecursiveAsyncMutex
	{
		alignas(std::max_align_t) std::byte m_storage[64] = {};
		std::atomic<std::uint64_t> m_owner{ 0 };
		std::uint32_t m_depth = 0;

	public:
		// ---- ctors -------------------------------------------------------------

		RecursiveAsyncMutex();
		~RecursiveAsyncMutex();

		RecursiveAsyncMutex(const RecursiveAsyncMutex&) = delete;
		RecursiveAsyncMutex& operator=(const RecursiveAsyncMutex&) = delete;

		// ---- methods -----------------------------------------------------------

		void lock();
		bool try_lock();
		void unlock();
	};
}