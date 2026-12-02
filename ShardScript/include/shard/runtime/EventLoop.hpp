#pragma once
#include <shard/Definitions.hpp>

#include <cstdint>

namespace shard
{
	/// <summary>
	/// The loop's private state, defined in the implementation file. It is named here rather than
	/// nested so the class body can keep its members private from the first line.
	/// </summary>
	struct EventLoopImpl;

	/// <summary>
	/// The single-threaded libuv loop the VM owns. This header deliberately stays free of uv.h:
	/// libuv is an implementation detail of the core library, never part of its public surface.
	/// </summary>
	class SHARD_API EventLoop
	{
		// ---- fields ------------------------------------------------------------

		EventLoopImpl* m_impl = nullptr;

	public:
		// ---- types -------------------------------------------------------------

		using TimerCallback = void(*)(void* context);

		// ---- ctors -------------------------------------------------------------

		EventLoop();
		~EventLoop();

		EventLoop(const EventLoop&) = delete;
		EventLoop& operator=(const EventLoop&) = delete;

		// ---- methods -----------------------------------------------------------

		/// <summary>
		/// Runs one loop iteration; <paramref name="block"/> waits for the next event when the
		/// loop has active handles.
		/// </summary>
		bool run_once(bool block);
		bool is_alive() const;
		void stop();
		void* get_native_loop() const;

		/// <summary>
		/// Schedules a one-shot timer. The callback runs on the loop thread and must not execute
		/// managed code; <paramref name="cancel"/> runs instead when the timer is closed before it
		/// fires.
		/// </summary>
		void schedule_timer(std::uint64_t milliseconds, TimerCallback callback, void* context, TimerCallback cancel = nullptr);
	};
}