#pragma once
#include <shard/Definitions.hpp>

#include <shard/semantic/SemanticModel.hpp>
#include <shard/semantic/SyntaxSymbol.hpp>
#include <shard/semantic/symbols/MethodSymbol.hpp>
#include <shard/semantic/symbols/StructSymbol.hpp>

#include <shard/pragmatic/PragmaticModel.hpp>

#include <shard/runtime/AsyncRuntime.hpp>
#include <shard/runtime/CallStackFrame.hpp>
#include <shard/runtime/GarbageCollector.hpp>
#include <shard/runtime/ObjectInstance.hpp>
#include <shard/runtime/PrimitiveMath.hpp>
#include <shard/libframework/NativeHandlers.hpp>

#include <shard/compilation/OperationCode.hpp>
#include <shard/compilation/ByteCodeDecoder.hpp>
#include <shard/compilation/VirtualProgramImage.hpp>

#include <gmt/Containers.hpp>
#include <gmt/Ref.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace shard
{
	/// <summary>
	/// Executes one compiled program: it owns the frames, the collector, the primitive shapes and the
	/// async runtime, and it is the only place the opcodes run.
	/// <para>TODO (v0.8): runtime inspection. Observer hooks on the dispatch loop for frames, calls,
	/// field writes, allocations, tasks and exceptions, plus pause and step, feeding runtime tracing
	/// and the deferred DAP server that cppdap is already linked for.</para>
	/// </summary>
	class SHARD_API VirtualMachine
	{
		friend class AsyncFuncCallState;
		friend struct AsyncRuntime;

		// ---- fields ------------------------------------------------------------

		VirtualProgramImage& m_program;
		SemanticModel& m_model;
		PragmaticModel& m_pragmatic;

		GarbageCollector m_collector;
		PrimitiveShapes m_primitiveShapes;

		bool m_hasUnhandledException = false;
		ObjectInstance m_unhandledException;
		ObjectInstance* m_exceptionCapture = nullptr;

		CallStackFrame* m_currentFrame = nullptr;
		FrameBlockPool m_framePool;

		/// <summary>
		/// The async task table, runnable queue and libuv loop. Declared after the collector so it
		/// is torn down before the collector disappears.
		/// </summary>
		gmt::unique_ptr<AsyncRuntime> m_async;

		/// <summary>
		/// The line the prompt is running, and its locals carried from one line to the next.
		/// A frame cannot be kept between lines because its size is fixed when it is made,
		/// while each line may add slots the earlier layout never had.
		/// </summary>
		MethodSymbol* m_interactiveMethod = nullptr;
		gmt::vector<ObjectInstance> m_interactiveLocals;
		ObjectInstance m_interactiveResult;

		// ---- methods -----------------------------------------------------------

		// ---- types and dispatch ------------------------------------------------

		const TypeShape* resolve_shape(StructSymbol* type);

		/// <summary>
		/// The shape a static field's storage holds, resolved through the instantiation the frame
		/// runs in, so a static typed by a parameter works without the emitter naming it.
		/// </summary>
		const TypeShape* resolve_static_shape(CallStackFrame* frame, FieldSymbol* field, bool& outIsNullable);

		MethodSymbol* resolve_interface_target(std::span<const ObjectInstance> arguments, MethodSymbol* interfaceMethod, std::uint32_t interfaceSlot, ObjectInstance& outReceiver);
		ObjectInstance invoke_virtual(MethodSymbol* interfaceMethod, std::span<const ObjectInstance> arguments, std::uint32_t interfaceSlot, std::byte* destination, std::size_t destinationBytes);

		// ---- frames ------------------------------------------------------------

		CallStackFrame* push_frame(MethodSymbol* method, const FrameLayout* layout = nullptr, std::byte* externalReturnEntry = nullptr, std::size_t externalReturnPayload = 0);
		void pop_frame();

		void execute_frame(CallStackFrame* frame);
		void process_code(CallStackFrame* frame, ByteCodeDecoder& decoder, OpCode opcode);

		// ---- interactive -------------------------------------------------------

		ObjectInstance snapshot_interactive_value(ObjectInstance value);
		void copy_interactive_payload(ObjectInstance destination, ObjectInstance source, const TypeShape* shape);
		void capture_interactive_locals(CallStackFrame* frame);
		void restore_interactive_locals(CallStackFrame* frame);
		void release_interactive_locals();
		void release_previous_interactive_state();
		bool handle_exception_in_frame(CallStackFrame* frame, ByteCodeDecoder& decoder);
		void drain_defers(CallStackFrame* frame, ByteCodeDecoder& decoder, std::size_t count);
		void run_defer_body(CallStackFrame* frame, ByteCodeDecoder& decoder, std::size_t target);

		// ---- invocation --------------------------------------------------------

		ObjectInstance invoke_managed(MethodSymbol* method, std::span<const ObjectInstance> arguments, std::byte* destination, std::size_t destinationBytes, const FrameLayout* layout);
		ObjectInstance invoke_native(MethodSymbol* method, std::span<const ObjectInstance> arguments, std::byte* destination, std::size_t destinationBytes);
		ObjectInstance invoke_native_callback(FuncHandler callback, MethodSymbol* method, std::span<const ObjectInstance> arguments, std::byte* destination, std::size_t destinationBytes);
		ObjectInstance invoke_native_async(MethodSymbol* method, std::span<const ObjectInstance> arguments, std::byte* destination, std::size_t destinationBytes);

		void push_scalar(CallStackFrame* frame, const ScalarResult& result);
		bool is_void_method(MethodSymbol* method) const;
		bool is_instance_of(const TypeShape* objectShape, StructSymbol* targetType) const;

		// ---- exceptions --------------------------------------------------------

		void throw_value(CallStackFrame* frame, ObjectInstance value);
		void propagate_exception(CallStackFrame* into, ObjectInstance exception);
		gmt::wstring build_stack_trace(CallStackFrame* frame) const;
		void inject_stack_trace(ObjectInstance exception, CallStackFrame* frame);

		// ---- async -------------------------------------------------------------

		/// <summary>
		/// Async execution. The task bookkeeping itself lives in the implementation-only AsyncRuntime
		/// owned by <see cref="m_async"/>.
		/// </summary>
		ObjectInstance invoke_async_method(MethodSymbol* method, std::span<const ObjectInstance> arguments, const FrameLayout* layout);
		void finish_async_frame(CallStackFrame* frame);
		void complete_task_status(ObjectInstance state, int status, ObjectInstance result, ObjectInstance exception);
		void resume_frame(CallStackFrame* frame);
		bool pump_async_once(bool block);
		void wait_for_children(CallStackFrame* frame);
		void wait_for_task(ObjectInstance state);
		void deliver_await_result(CallStackFrame* frame);
		void execute_await(CallStackFrame* frame, ByteCodeDecoder& decoder);
		void abandon_children(CallStackFrame* frame);
		ObjectInstance take_unobserved_fault(CallStackFrame* frame);
		void prune_tasks_for_frame(CallStackFrame* frame);
		void enqueue_runnable(CallStackFrame* frame);
		void run_pending_continuation();

	public:
		// ---- ctors -------------------------------------------------------------

		VirtualMachine(VirtualProgramImage& program, SemanticModel& model, PragmaticModel& pragmatic);
		~VirtualMachine();

		VirtualMachine(const VirtualMachine&) = delete;
		VirtualMachine& operator=(const VirtualMachine&) = delete;

		// ---- methods -----------------------------------------------------------

		// ---- execution ---------------------------------------------------------

		void run();

		/// <summary>
		/// The one way in. A value result is written into <paramref name="destination"/> when it fits
		/// and the frame takes it, and boxed otherwise; a reference result is the object itself, so
		/// the destination only ever receives value bytes.
		/// </summary>
		ObjectInstance invoke(MethodSymbol* method, std::span<const ObjectInstance> arguments, std::byte* destination = nullptr, std::size_t destinationBytes = 0, const FrameLayout* layout = nullptr, std::uint32_t interfaceSlot = DirectCallSlot);

		/// <summary>
		/// Runs one line of an interactive method from <paramref name="offset"/> to the RETURN
		/// that closes it, on a frame freshly laid out for the method as it stands now. Locals
		/// survive between lines through a snapshot, not through a retained frame.
		/// </summary>
		/// <returns>
		/// The value the line left on the eval stack, or null when it left none.
		/// </returns>
		ObjectInstance run_interactive(MethodSymbol* method, std::size_t offset);

		/// <summary>
		/// Runs the drop the instance's type declares, once per object. The collector calls it at
		/// reclamation and an owned slot calls it as its scope ends, so the two paths can never
		/// release the same object twice.
		/// </summary>
		void finalize_instance(ObjectInstance instance);

		/// <summary>
		/// The same, but a raise lands in <paramref name="outException"/> instead of unwinding the
		/// caller.
		/// </summary>
		ObjectInstance try_invoke(MethodSymbol* method, std::span<const ObjectInstance> arguments, ObjectInstance& outException, std::byte* destination = nullptr, std::size_t destinationBytes = 0);

		/// <summary>
		/// Invokes a bare native handler with a synthesized argument list: a native calling another
		/// native has no method symbol, only the handler.
		/// </summary>
		ObjectInstance invoke_native_handler(FuncHandler handler, std::span<const ObjectInstance> arguments);

		// ---- accessors ---------------------------------------------------------

		/// <summary>
		/// All async state, the task table and the libuv loop.
		/// </summary>
		AsyncRuntime& get_async();
		const AsyncRuntime& get_async() const;

		VirtualProgramImage& get_program() const;
		SemanticModel& get_model() const;
		PragmaticModel& get_pragmatic() const;
		GarbageCollector& get_collector();
		const PrimitiveShapes& get_primitive_shapes() const;

		CallStackFrame* get_current_frame() const;

		// ---- raising -----------------------------------------------------------

		ObjectInstance create_string(std::wstring_view value);
		ObjectInstance build_runtime_exception(std::wstring_view message);
		void raise_runtime_exception(std::wstring_view message);
		void raise_exception(ObjectInstance exception);

		bool get_has_unhandled_exception() const;
		ObjectInstance get_unhandled_exception() const;
		gmt::wstring get_unhandled_message() const;
	};
}