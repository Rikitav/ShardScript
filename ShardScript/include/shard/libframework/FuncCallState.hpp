#pragma once
#include <shard/Definitions.hpp>

#include <shard/runtime/CallStackFrame.hpp>
#include <shard/runtime/ObjectHeader.hpp>
#include <shard/runtime/ObjectInstance.hpp>
#include <shard/runtime/VirtualMachine.hpp>

#include <shard/libframework/NativeHandlers.hpp>

#include <shard/semantic/symbols/ConstructorSymbol.hpp>
#include <shard/semantic/symbols/MethodSymbol.hpp>
#include <shard/semantic/symbols/PropertySymbol.hpp>
#include <shard/semantic/symbols/StructSymbol.hpp>

#include <initializer_list>
#include <optional>
#include <string_view>
#include <cstddef>
#include <cstdint>
#include <span>
#include <tuple>

namespace shard
{
	// Result of a capture-style invocation from native code: either a value
	// or the exception the callee raised, never both.
	class SHARD_API InvokeResult
	{
		ObjectInstance m_value;
		ObjectInstance m_exception;

	public:
		InvokeResult(ObjectInstance value, ObjectInstance exception);

		explicit operator bool() const { return (m_exception == nullptr); }
		bool is_ok() const { return (m_exception == nullptr); }

		ObjectInstance get_value() const;
		ObjectInstance get_exception() const;
	};

	// Engine-owned storage for one in-place invoke result: a real stack-pinned object
	// header followed by a small payload. Leaf results only -- the collector never scans
	// this storage, so a shape that carries slots must not be written here.
	class SHARD_API InvokeScratch
	{
		// mutable by design: a const delegate still writes its result into the scratch
		alignas(16) mutable std::byte m_storage[OBJECT_HEADER_BYTES + 16] = {};

	public:
		static constexpr std::size_t PayloadBytes = 16;

		InvokeScratch();

		InvokeScratch(const InvokeScratch&) = delete;
		InvokeScratch& operator=(const InvokeScratch&) = delete;

		std::byte* payload() const
		{
			return m_storage + OBJECT_HEADER_BYTES;
		}
	};

	// Callable RAII wrapper that keeps a delegate (capture box) instance alive.
	class SHARD_API DelegateRef
	{
		VirtualMachine* m_vm = nullptr;
		ObjectInstance m_delegate;
		InvokeScratch m_scratch;

	public:
		DelegateRef() = default;
		DelegateRef(VirtualMachine& vm, ObjectInstance delegate);
		~DelegateRef();

		DelegateRef(const DelegateRef&) = delete;
		DelegateRef& operator=(const DelegateRef&) = delete;

		DelegateRef(DelegateRef&& other) noexcept;
		DelegateRef& operator=(DelegateRef&& other) noexcept;

		bool is_valid() const;
		ObjectInstance get_instance() const;

		ObjectInstance operator()(std::initializer_list<ObjectInstance> args = {}) const;

		// Result written into caller storage instead of a fresh cell. Same rules as the
		// invoke tiers: only runtime-owned storage, and a reference result declines.
		ObjectInstance operator()(ObjectInstance destination, std::initializer_list<ObjectInstance> args = {}) const;

		// The scalar shortcuts for driving a delegate in a loop: the value comes back by
		// value out of engine scratch, so nothing is allocated and nothing escapes.
		// Nullopt means the body raised, or the delegate returns another kind.
		std::optional<std::int64_t> call_integer(std::initializer_list<ObjectInstance> args = {}) const;
		std::optional<bool> call_boolean(std::initializer_list<ObjectInstance> args = {}) const;

	private:
		template<typename T>
		std::optional<T> call_scalar(std::initializer_list<ObjectInstance> args, StructSymbol* expected) const;
	};

	class SHARD_API FuncCallState
	{
		VirtualMachine& m_vm;
		CallStackFrame* m_frame;
		MethodSymbol* m_method;
		std::span<const ObjectInstance> m_arguments;
		ObjectInstance m_returnValue;

		// the caller's storage when the call was compiled as a call-into; a native
		// result may be built here instead of on the heap
		ObjectInstance m_returnDestination;
		alignas(8) std::byte m_returnBuffer[16] = {};

		// Engine-owned storage for invocations whose result is a leaf value. It is reused
		// between calls, never handed out as an object, and never counted.
		InvokeScratch m_invokeScratch;

		std::byte* invoke_scratch_payload() { return m_invokeScratch.payload(); }

		const TypeShape* nullable_return_shape() const;
		void write_nullable_return(bool hasValue, const void* payload, std::size_t payloadBytes, const TypeShape* valueShape = nullptr);

		template<typename T>
		std::optional<T> invoke_scalar(MethodSymbol* method, std::span<const ObjectInstance> args, StructSymbol* expected, ObjectInstance& outException);

	public:
		FuncCallState(VirtualMachine& vm, CallStackFrame* frame, std::span<const ObjectInstance> arguments, MethodSymbol* method = nullptr, ObjectInstance returnDestination = ObjectInstance::null());

		VirtualMachine& get_vm() const;
		CallStackFrame* get_frame() const;

		std::size_t get_argument_count() const;
		ObjectInstance get_argument(std::size_t index) const;

		bool get_boolean_argument(std::size_t index) const;
		std::int64_t get_integer_argument(std::size_t index) const;
		double get_float_argument(std::size_t index) const;
		std::uintptr_t get_nint_argument(std::size_t index) const;
		wchar_t get_char_argument(std::size_t index) const;
		std::wstring_view get_string_argument(std::size_t index) const;

		// nullable arguments are null or point directly to the underlying value
		bool is_nullable_argument(std::size_t index) const;
		bool get_nullable_has_value(std::size_t index) const;

		// the underlying value; the null instance when the argument is null
		ObjectInstance get_nullable_argument(std::size_t index) const;

		template<typename... TArgs>
		std::tuple<TArgs...> get_arguments() const;

		void set_return(ObjectInstance value);
		void set_return_boolean(bool value);
		void set_return_integer(std::int64_t value);
		void set_return_nint(std::uintptr_t value);
		void set_return_float(double value);
		void set_return_char(wchar_t value);
		void set_return_byte(std::uint8_t value);
		void set_return_string(std::wstring_view value);

		// nullable returns use null or a pointer to the underlying value
		void set_return_empty_nullable();
		void set_return_nullable_boolean(bool hasValue, bool value);
		void set_return_nullable_integer(bool hasValue, std::int64_t value);
		void set_return_nullable_nint(bool hasValue, std::uintptr_t value);
		void set_return_nullable_float(bool hasValue, double value);
		void set_return_nullable_char(bool hasValue, wchar_t value);
		void set_return_nullable_byte(bool hasValue, std::uint8_t value);
		void set_return_nullable_string(bool hasValue, std::wstring_view value);
		void set_return_nullable_reference(bool hasValue, ObjectInstance value);

		ObjectInstance get_return_value() const;

		// the caller-provided slot for this call, or null for an ordinary call
		ObjectInstance get_return_destination() const;

		// Re-raises the exception on the callback's frame, so unwinding
		// continues in script code once the native returns.
		void propagate(ObjectInstance exception);

		// Raises a RuntimeException with the given message. The engine builds the
		// instance, roots it before allocating the message string, and hands it to the
		// same propagate path, so a callback only has to say what went wrong.
		void throw_runtime(std::wstring_view message);
		// allocation straight off the collector: the array type and both shapes resolve here
		ObjectInstance allocate_array(StructSymbol* elementType, std::int64_t length);
		ObjectInstance allocate_byte_array(std::int64_t length);

		// The standard argument faults, spelled the way the framework's libraries report
		// them: the exception type name is the message prefix.
		void throw_argument_null(std::wstring_view message);
		void throw_argument_out_of_range(std::wstring_view message);

		InvokeResult try_invoke_method(MethodSymbol* method, std::span<const ObjectInstance> args);
		InvokeResult try_invoke_method(MethodSymbol* method, std::initializer_list<ObjectInstance> args);

		// Writes the result into storage the runtime owns instead of a fresh heap cell;
		// the caller must not keep the value when that storage belongs to someone else.
		InvokeResult try_invoke_into(MethodSymbol* method, std::span<const ObjectInstance> args, ObjectInstance destination);

		// The scalar shortcuts for driving a managed value-returning method in a loop:
		// the value is read out of engine-owned scratch and returned by value, so nothing
		// is allocated and nothing addressable escapes. Nullopt means the call raised
		// (outException is set) or the method did not return that kind of scalar.
		std::optional<std::int64_t> try_invoke_integer(MethodSymbol* method, std::span<const ObjectInstance> args, ObjectInstance& outException);
		std::optional<std::int64_t> try_invoke_integer(MethodSymbol* method, std::initializer_list<ObjectInstance> args, ObjectInstance& outException);
		std::optional<bool> try_invoke_boolean(MethodSymbol* method, std::span<const ObjectInstance> args, ObjectInstance& outException);
		std::optional<bool> try_invoke_boolean(MethodSymbol* method, std::initializer_list<ObjectInstance> args, ObjectInstance& outException);

		InvokeResult new_object(StructSymbol* type);
		InvokeResult new_object(StructSymbol* type, ConstructorSymbol* ctor, std::span<const ObjectInstance> args);
		InvokeResult new_object(StructSymbol* type, ConstructorSymbol* ctor, std::initializer_list<ObjectInstance> args);

		InvokeResult get_property(ObjectInstance obj, PropertySymbol* property);
		InvokeResult set_property(ObjectInstance obj, PropertySymbol* property, ObjectInstance value);

		DelegateRef wrap_delegate(ObjectInstance delegate);

		// async surface for native libraries: launch managed async work,
		// poll it, block on it, or settle an externally-created Task
		ObjectInstance launch_async(MethodSymbol* method, std::span<const ObjectInstance> args);
		ObjectInstance launch_async(MethodSymbol* method, std::initializer_list<ObjectInstance> args);
		ObjectInstance await(ObjectInstance task);
		bool is_task_completed(ObjectInstance task);
		void complete(ObjectInstance task, ObjectInstance result);
		void complete(ObjectInstance task);
		void fail(ObjectInstance task, ObjectInstance exception);
	};
}

#include <shard/libframework/FuncCallState.impl.hpp>
