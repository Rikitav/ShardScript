#pragma once
#include <shard/Definitions.hpp>

#include <shard/runtime/CallStackFrame.hpp>
#include <shard/runtime/ObjectInstance.hpp>

#include <gmt/Containers.hpp>
#include <gmt/Ref.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>

namespace shard
{
	class EventLoop;
	class MethodSymbol;
	class VirtualMachine;
	class StructSymbol;

	// Opaque handle a library keeps for as long as a native async resource must
	// live; the runtime owns the object and destroys it with the VM.
	class SHARD_API NativeAsyncResource
	{
	public:
		virtual ~NativeAsyncResource() = default;
	};

	enum class TaskStatus
	{
		Pending = 0,
		Completed = 1,
		Faulted = 2
	};

	struct TaskContinuation
	{
		ObjectInstance continuation;
		ObjectInstance resultState;
	};

	struct ContinuationJob
	{
		ObjectInstance continuation;
		ObjectInstance sourceState;
		ObjectInstance resultState;
	};

	// Runtime bookkeeping for one '__TaskState' instance. The script-facing
	// Task wrapper only carries a reference to the state; everything the VM
	// needs to resume waiters lives here.
	struct TaskRuntime
	{
		ObjectInstance state;
		StructSymbol* taskType = nullptr;
		CallStackFrame* child = nullptr;	// async call frame, null for externally-completed tasks
		CallStackFrame* parent = nullptr;	// frame that launched the async call
		bool frameOwned = false;
		bool completed = false;
		bool observed = false;
		TaskStatus status = TaskStatus::Pending;
		ObjectInstance result;
		ObjectInstance exception;
		gmt::vector<CallStackFrame*> waiters;
		gmt::vector<TaskContinuation> continuations;
	};

	// All async state owned by the VM. Kept out of the public header so libuv
	// and the task bookkeeping stay implementation details.
	struct SHARD_API AsyncRuntime
	{
		// the VM drives the frames; the runtime owns the tables they live in
		friend class VirtualMachine;

		explicit AsyncRuntime(VirtualMachine& virtualMachine);
		~AsyncRuntime();

		AsyncRuntime(const AsyncRuntime&) = delete;
		AsyncRuntime& operator=(const AsyncRuntime&) = delete;

		VirtualMachine& vm;
		gmt::unique_ptr<EventLoop> eventLoop;
		gmt::unordered_map<std::byte*, TaskRuntime> tasks;
		gmt::vector<CallStackFrame*> runnable;
		std::size_t runnableHead = 0;
		gmt::vector<ContinuationJob> pendingContinuations;
		gmt::vector<std::unique_ptr<NativeAsyncResource>> nativeResources;

		// ---- the surface native libraries drive async work through ----------
		ObjectInstance launch(MethodSymbol* method, std::span<const ObjectInstance> arguments);
		ObjectInstance await(ObjectInstance task);
		bool is_completed(ObjectInstance task);
		void complete(ObjectInstance task, ObjectInstance result);
		void complete(ObjectInstance task);
		void fail(ObjectInstance task, ObjectInstance exception);

		// the state-level settle paths: what a task-backed native and AsyncToken use
		void complete_state(ObjectInstance state, ObjectInstance result);
		void fail_state(ObjectInstance state, ObjectInstance exception);
		ObjectInstance create_wrapper(ObjectInstance state);
		ObjectInstance delay(std::int64_t milliseconds);
		ObjectInstance continue_with(ObjectInstance task, ObjectInstance continuation);

		EventLoop& get_event_loop();
		NativeAsyncResource* add_resource(std::unique_ptr<NativeAsyncResource> resource);

	private:
		TaskRuntime& ensure_record(ObjectInstance state);
		void complete_status(ObjectInstance state, int status, ObjectInstance result, ObjectInstance exception);
	};
}
