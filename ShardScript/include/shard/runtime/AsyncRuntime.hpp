#pragma once
#include <shard/Definitions.hpp>

#include <shard/runtime/CallStackFrame.hpp>
#include <shard/runtime/EventLoop.hpp>
#include <shard/runtime/ObjectInstance.hpp>

#include <shard/semantic/symbols/MethodSymbol.hpp>
#include <shard/semantic/symbols/StructSymbol.hpp>

#include <gmt/Containers.hpp>
#include <gmt/Ref.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>

namespace shard
{
	class VirtualMachine;

	/// <summary>
	/// Opaque handle a library keeps for as long as a native async resource must live. The runtime
	/// owns the object and destroys it with the VM.
	/// </summary>
	class SHARD_API NativeAsyncResource
	{
	public:
		virtual ~NativeAsyncResource() = default;
	};

	/// <summary>
	/// Where one task state stands.
	/// </summary>
	enum class TaskStatus
	{
		Pending = 0,
		Completed = 1,
		Faulted = 2
	};

	/// <summary>
	/// One continuation registered against a state, with the result it will receive.
	/// </summary>
	struct TaskContinuation
	{
		ObjectInstance continuation;
		ObjectInstance resultState;
	};

	/// <summary>
	/// A continuation queued to run once its source state settles.
	/// </summary>
	struct ContinuationJob
	{
		ObjectInstance continuation;
		ObjectInstance sourceState;
		ObjectInstance resultState;
	};

	/// <summary>
	/// Runtime bookkeeping for one '__TaskState' instance. The script-facing Task wrapper only
	/// carries a reference to the state; everything the VM needs to resume waiters lives here.
	/// </summary>
	struct TaskRuntime
	{
		ObjectInstance state;
		StructSymbol* taskType = nullptr;
		CallStackFrame* child = nullptr;  // async call frame; null for externally completed tasks
		CallStackFrame* parent = nullptr; // the frame that launched the async call
		bool frameOwned = false;
		bool completed = false;
		bool observed = false;
		TaskStatus status = TaskStatus::Pending;
		ObjectInstance result;
		ObjectInstance exception;
		gmt::vector<CallStackFrame*> waiters;
		gmt::vector<TaskContinuation> continuations;
	};

	/// <summary>
	/// All async state owned by the VM: the event loop, the task table, the runnable queue and the
	/// resources libraries hand over. Kept out of the public surface of the VM so libuv and the task
	/// bookkeeping stay implementation details.
	/// </summary>
	struct SHARD_API AsyncRuntime
	{
		// the VM drives the frames; the runtime owns the tables they live in
		friend class VirtualMachine;

		// ---- fields ------------------------------------------------------------

		VirtualMachine& vm;
		gmt::unique_ptr<EventLoop> eventLoop;
		gmt::unordered_map<std::byte*, TaskRuntime> tasks;
		gmt::vector<CallStackFrame*> runnable;
		std::size_t runnableHead = 0;
		gmt::vector<ContinuationJob> pendingContinuations;
		gmt::vector<std::unique_ptr<NativeAsyncResource>> nativeResources;

		// ---- methods -----------------------------------------------------------

		TaskRuntime& ensure_record(ObjectInstance state);
		void complete_status(ObjectInstance state, int status, ObjectInstance result, ObjectInstance exception);

		// ---- ctors -------------------------------------------------------------

		explicit AsyncRuntime(VirtualMachine& virtualMachine);
		~AsyncRuntime();

		AsyncRuntime(const AsyncRuntime&) = delete;
		AsyncRuntime& operator=(const AsyncRuntime&) = delete;

		// ---- methods -----------------------------------------------------------

		// ---- the surface native libraries drive async work through -------------

		ObjectInstance launch(MethodSymbol* method, std::span<const ObjectInstance> arguments);
		ObjectInstance await(ObjectInstance task);
		bool is_completed(ObjectInstance task);
		void complete(ObjectInstance task, ObjectInstance result);
		void complete(ObjectInstance task);
		void fail(ObjectInstance task, ObjectInstance exception);

		// ---- state level -------------------------------------------------------

		/// <summary>
		/// The settle paths a task-backed native and AsyncToken use.
		/// </summary>
		void complete_state(ObjectInstance state, ObjectInstance result);
		void fail_state(ObjectInstance state, ObjectInstance exception);
		ObjectInstance create_wrapper(ObjectInstance state);
		ObjectInstance delay(std::int64_t milliseconds);
		ObjectInstance continue_with(ObjectInstance task, ObjectInstance continuation);

		// ---- resources ---------------------------------------------------------

		EventLoop& get_event_loop();
		NativeAsyncResource* add_resource(std::unique_ptr<NativeAsyncResource> resource);
	};
}
