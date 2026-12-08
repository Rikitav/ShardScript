#include <shard/libframework/FuncCallState.hpp>
#include <shard/libframework/ScopedPin.hpp>

#include <shard/runtime/GarbageCollector.hpp>
#include <shard/runtime/AsyncRuntime.hpp>
#include <shard/runtime/VirtualMachine.hpp>

#include <shard/pragmatic/PragmaticModel.hpp>
#include <shard/pragmatic/TypeShape.hpp>

#include <shard/semantic/SemanticModel.hpp>
#include <shard/semantic/SymbolTable.hpp>
#include <shard/semantic/symbols/AccessorSymbol.hpp>
#include <shard/semantic/symbols/ConstructorSymbol.hpp>
#include <shard/semantic/symbols/GenericMethodSymbol.hpp>
#include <shard/semantic/symbols/GenericTypeSymbol.hpp>
#include <shard/semantic/symbols/MethodSymbol.hpp>
#include <shard/semantic/symbols/ParameterSymbol.hpp>
#include <shard/semantic/symbols/PropertySymbol.hpp>
#include <shard/semantic/symbols/StructSymbol.hpp>

#include <gmt/Allocator.hpp>
#include <gmt/InlineVector.hpp>

#include <cstring>
#include <stdexcept>
#include <utility>

using namespace shard;

namespace
{
	StructSymbol* constructed_definition(StructSymbol* type)
	{
		if (type != nullptr && type->get_kind() == SyntaxKind::GenericType)
			return static_cast<GenericTypeSymbol*>(type)->get_underlaying_type();

		return type;
	}

	ConstructorSymbol* find_parameterless_constructor(StructSymbol* type)
	{
		StructSymbol* definition = constructed_definition(type);
		if (definition == nullptr)
			return nullptr;

		for (ConstructorSymbol* ctor : definition->constructors)
		{
			if (ctor->get_parameters().empty())
				return ctor;
		}

		return nullptr;
	}

	// a delegate value is a capture box instance: its single method is the lambda body,
	// invoked with the box itself as the receiver. The true box type comes from the
	// object's header, which a frame-resident box keeps exactly like a heap one
	void prepare_delegate_call(const ObjectInstance& box, std::span<const ObjectInstance> args,
		MethodSymbol*& target, gmt::inline_vector<ObjectInstance, 8>& arguments)
	{
		const TypeShape* boxShape = box.get_concrete_shape();
		if (boxShape == nullptr)
			throw std::runtime_error("delegate target is not callable");

		StructSymbol* boxType = boxShape->get_base_type();
		if ((boxType == nullptr) || boxType->methods.empty())
			throw std::runtime_error("delegate target is not callable");

		target = boxType->methods.front();
		arguments.push_back(box);
		for (const ObjectInstance& arg : args)
			arguments.push_back(arg);
	}
}

InvokeResult::InvokeResult(ObjectInstance value, ObjectInstance exception)
	: m_value(value)
	, m_exception(exception)
{
}

ObjectInstance InvokeResult::get_value() const
{
	return m_value;
}

ObjectInstance InvokeResult::get_exception() const
{
	return m_exception;
}

DelegateRef::DelegateRef(VirtualMachine& vm, ObjectInstance delegate)
	: m_vm(&vm)
	, m_delegate(delegate)
{ }

DelegateRef::~DelegateRef()
{
	m_delegate = ObjectInstance::null();
	m_vm = nullptr;
}

DelegateRef::DelegateRef(DelegateRef&& other) noexcept
	: m_vm(other.m_vm)
	, m_delegate(std::move(other.m_delegate))
{
	other.m_vm = nullptr;
}

DelegateRef& DelegateRef::operator=(DelegateRef&& other) noexcept
{
	if (this == &other)
		return *this;

	m_vm = other.m_vm;
	m_delegate = std::move(other.m_delegate);
	other.m_vm = nullptr;
	return *this;
}

bool DelegateRef::is_valid() const
{
	return m_vm != nullptr && !m_delegate.is_null();
}

ObjectInstance DelegateRef::get_instance() const
{
	return m_delegate;
}

InvokeScratch::InvokeScratch()
{
	// the return paths inspect a destination's header, so the scratch carries a real one
	// and declares itself stack-pinned: caller storage, never a heap cell
	ObjectHeader* header = header_of(payload());
	header->shape = nullptr;
	header->control = ObjectHeader::STACK_PINNED;
	header->payloadBytes = static_cast<std::uint32_t>(PayloadBytes);
}

ObjectInstance DelegateRef::operator()(std::span<const ObjectInstance> args) const
{
	if (!is_valid())
		throw std::runtime_error("DelegateRef is not valid");

	MethodSymbol* target = nullptr;
	gmt::inline_vector<ObjectInstance, 8> arguments;
	prepare_delegate_call(m_delegate, args, target, arguments);
	return m_vm->invoke(target, arguments.get_vector());
}

ObjectInstance DelegateRef::operator()(std::initializer_list<ObjectInstance> args) const
{
	return (*this)(std::span<const ObjectInstance>(args.begin(), args.size()));
}

ObjectInstance DelegateRef::operator()(ObjectInstance destination, std::span<const ObjectInstance> args) const
{
	if (!is_valid())
		throw std::runtime_error("DelegateRef is not valid");

	MethodSymbol* target = nullptr;
	gmt::inline_vector<ObjectInstance, 8> arguments;
	prepare_delegate_call(m_delegate, args, target, arguments);
	const TypeShape* shape = destination.get_shape();
	return m_vm->invoke(target, arguments.get_vector(), destination.get_memory(), shape != nullptr ? shape->get_size() : 0);
}

ObjectInstance DelegateRef::operator()(ObjectInstance destination, std::initializer_list<ObjectInstance> args) const
{
	return (*this)(destination, std::span<const ObjectInstance>(args.begin(), args.size()));
}

std::optional<std::int64_t> DelegateRef::call_integer(std::span<const ObjectInstance> args) const
{
	return call_scalar<std::int64_t>(args, m_vm->get_model().get_table().get_integer_primitive());
}

std::optional<std::int64_t> DelegateRef::call_integer(std::initializer_list<ObjectInstance> args) const
{
	return call_integer(std::span<const ObjectInstance>(args.begin(), args.size()));
}

std::optional<bool> DelegateRef::call_boolean(std::span<const ObjectInstance> args) const
{
	return call_scalar<bool>(args, m_vm->get_model().get_table().get_boolean_primitive());
}

std::optional<bool> DelegateRef::call_boolean(std::initializer_list<ObjectInstance> args) const
{
	return call_boolean(std::span<const ObjectInstance>(args.begin(), args.size()));
}

template<typename T>
std::optional<T> DelegateRef::call_scalar(std::span<const ObjectInstance> args, StructSymbol* expected) const
{
	if (!is_valid())
		throw std::runtime_error("DelegateRef is not valid");

	MethodSymbol* target = nullptr;
	gmt::inline_vector<ObjectInstance, 8> arguments;
	prepare_delegate_call(m_delegate, args, target, arguments);
	const std::span<const ObjectInstance> span = arguments.get_vector();

	// a body that declares this scalar writes its result into the scratch, which is read
	// out here: no cell, and nothing addressable escapes to the caller
	if (expected != nullptr && target->get_return_type() == expected)
	{
		ObjectInstance exception = ObjectInstance::null();
		ObjectInstance result = m_vm->try_invoke(target, span, exception, m_scratch.payload(), InvokeScratch::PayloadBytes);
		if (exception != nullptr)
			return std::nullopt;

		if (result != nullptr && result.get_memory() == m_scratch.payload())
		{
			T value{};
			std::memcpy(&value, m_scratch.payload(), sizeof(T));
			return value;
		}
	}

	// anything else keeps the ordinary call, which also raises the usual kind error when
	// the caller asked for the wrong scalar
	ObjectInstance value = m_vm->invoke(target, span);
	if (value == nullptr)
		return std::nullopt;

	if constexpr (std::is_same_v<T, bool>)
		return value.as_boolean();

	return value.as_integer();
}

FuncCallState::FuncCallState(VirtualMachine& vm, CallStackFrame* frame, MethodSymbol* method)
	: m_vm(vm)
	, m_frame(frame)
	, m_method(method)
{ }

VirtualMachine& FuncCallState::get_vm() const
{
	return m_vm;
}

CallStackFrame* FuncCallState::get_frame() const
{
	return m_frame;
}

std::size_t FuncCallState::get_argument_count() const
{
	return m_frame != nullptr ? m_frame->get_argument_count() : 0;
}

ObjectInstance FuncCallState::get_argument(std::size_t index) const
{
	if (m_frame == nullptr || index >= m_frame->get_argument_count())
		throw std::out_of_range("argument index out of range");

	return m_frame->get_local(static_cast<std::uint16_t>(index));
}

Borrowed<ObjectInstance> FuncCallState::borrow_argument(std::size_t index) const
{
	return Borrowed<ObjectInstance>(get_argument(index));
}

Heaped<ObjectInstance> FuncCallState::heaped(ObjectInstance value) const
{
	return Heaped<ObjectInstance>(value);
}

Bounded<ObjectInstance> FuncCallState::store_field(std::uint32_t slot, ObjectInstance value) const
{
	ObjectInstance receiver = get_argument(0);
	if (receiver == nullptr)
		throw std::invalid_argument("a store needs the receiver");

	receiver.set_field(slot, value);
	return Bounded<ObjectInstance>(value);
}

FieldView FuncCallState::field(std::uint32_t slot) const
{
	return FieldView(get_argument(0), slot);
}

ArrayView FuncCallState::array(ObjectInstance value) const
{
	return ArrayView(value);
}

bool FuncCallState::get_boolean_argument(std::size_t index) const
{
	return get_argument(index).as_boolean();
}

std::int64_t FuncCallState::get_integer_argument(std::size_t index) const
{
	return get_argument(index).as_integer();
}

double FuncCallState::get_float_argument(std::size_t index) const
{
	return get_argument(index).as_float();
}

std::uintptr_t FuncCallState::get_nint_argument(std::size_t index) const
{
	return get_argument(index).as_nint();
}

wchar_t FuncCallState::get_char_argument(std::size_t index) const
{
	return get_argument(index).as_char();
}

std::wstring_view FuncCallState::get_string_argument(std::size_t index) const
{
	ObjectInstance instance = get_argument(index);
	if (instance == nullptr)
		return std::wstring_view();

	std::int64_t length = instance.as_length();
	const wchar_t* data = reinterpret_cast<const wchar_t*>(instance.get_memory() + sizeof(std::int64_t));
	return std::wstring_view(data, static_cast<std::size_t>(length));
}

bool FuncCallState::is_nullable_argument(std::size_t index) const
{
	if (m_method == nullptr)
		return false;

	const std::size_t receiverCount = m_method->get_linking() == LINK_INSTANCE ? 1 : 0;
	if (index < receiverCount)
		return false;

	const std::size_t parameterIndex = index - receiverCount;
	const gmt::vector<ParameterSymbol*>& parameters = m_method->get_parameters();
	if (parameterIndex >= parameters.size() || parameters[parameterIndex] == nullptr)
		return false;

	StructSymbol* type = parameters[parameterIndex]->get_type();
	return type != nullptr && type->get_kind() == SyntaxKind::NullableType;
}

bool FuncCallState::get_nullable_has_value(std::size_t index) const
{
	if (!is_nullable_argument(index))
		throw std::invalid_argument("argument is not nullable");

	return get_argument(index) != nullptr;
}

ObjectInstance FuncCallState::get_nullable_argument(std::size_t index) const
{
	if (!is_nullable_argument(index))
		throw std::invalid_argument("argument is not nullable");

	return get_argument(index);
}

void FuncCallState::set_return(ObjectInstance value)
{
	m_frame->complete_return(value);
}

void FuncCallState::set_return_boolean(bool value)
{
	m_frame->write_return(m_vm.get_primitive_shapes().boolean, &value, sizeof(value));
}

void FuncCallState::set_return_integer(std::int64_t value)
{
	m_frame->write_return(m_vm.get_primitive_shapes().integer, &value, sizeof(value));
}

void FuncCallState::set_return_nint(std::uintptr_t value)
{
	m_frame->write_return(m_vm.get_primitive_shapes().nint, &value, sizeof(value));
}

void FuncCallState::set_return_float(double value)
{
	m_frame->write_return(m_vm.get_primitive_shapes().floatReal, &value, sizeof(value));
}

void FuncCallState::set_return_char(wchar_t value)
{
	m_frame->write_return(m_vm.get_primitive_shapes().character, &value, sizeof(value));
}

void FuncCallState::set_return_byte(std::uint8_t value)
{
	m_frame->write_return(m_vm.get_primitive_shapes().byte, &value, sizeof(value));
}

void FuncCallState::set_return_string(std::wstring_view value)
{
	m_frame->complete_return(m_vm.create_string(value));
}

void FuncCallState::set_return_empty_nullable()
{
	m_frame->complete_return(ObjectInstance::null());
}

void FuncCallState::set_return_nullable_boolean(bool hasValue, bool value)
{
	if (!hasValue)
	{
		set_return_empty_nullable();
		return;
	}

	set_return_boolean(value);
}

void FuncCallState::set_return_nullable_integer(bool hasValue, std::int64_t value)
{
	if (!hasValue)
	{
		set_return_empty_nullable();
		return;
	}

	set_return_integer(value);
}

void FuncCallState::set_return_nullable_nint(bool hasValue, std::uintptr_t value)
{
	if (!hasValue)
	{
		set_return_empty_nullable();
		return;
	}

	set_return_nint(value);
}

void FuncCallState::set_return_nullable_float(bool hasValue, double value)
{
	if (!hasValue)
	{
		set_return_empty_nullable();
		return;
	}

	set_return_float(value);
}

void FuncCallState::set_return_nullable_char(bool hasValue, wchar_t value)
{
	if (!hasValue)
	{
		set_return_empty_nullable();
		return;
	}

	set_return_char(value);
}

void FuncCallState::set_return_nullable_byte(bool hasValue, std::uint8_t value)
{
	if (!hasValue)
	{
		set_return_empty_nullable();
		return;
	}

	set_return_byte(value);
}

void FuncCallState::set_return_nullable_string(bool hasValue, std::wstring_view value)
{
	if (!hasValue)
	{
		set_return_empty_nullable();
		return;
	}

	set_return_string(value);
}

void FuncCallState::set_return_nullable_reference(bool hasValue, ObjectInstance value)
{
	if (!hasValue || value == nullptr)
	{
		set_return_empty_nullable();
		return;
	}

	m_frame->complete_return(value);
}

ObjectInstance FuncCallState::get_return_value() const
{
	return m_frame != nullptr ? m_frame->get_return_slot() : ObjectInstance::null();
}

ObjectInstance FuncCallState::get_return_destination() const
{
	return m_frame != nullptr ? m_frame->get_return_destination() : ObjectInstance::null();
}

void FuncCallState::propagate(ObjectInstance exception)
{
	m_vm.raise_exception(exception);
}

ObjectInstance FuncCallState::allocate_array(StructSymbol* elementType, std::int64_t length)
{
	return m_vm.get_collector().allocate_array(elementType, length);
}

ObjectInstance FuncCallState::allocate_byte_array(std::int64_t length)
{
	return m_vm.get_collector().allocate_byte_array(length);
}
void FuncCallState::throw_runtime(std::wstring_view message)
{
	m_vm.raise_runtime_exception(message);
}

void FuncCallState::throw_argument_null(std::wstring_view message)
{
	throw_runtime(gmt::wstring(L"ArgumentNullException: ") + gmt::wstring(message));
}

void FuncCallState::throw_argument_out_of_range(std::wstring_view message)
{
	throw_runtime(gmt::wstring(L"ArgumentOutOfRangeException: ") + gmt::wstring(message));
}

InvokeResult FuncCallState::try_invoke_method(MethodSymbol* method, std::span<const ObjectInstance> args)
{
	ObjectInstance exception = ObjectInstance::null();
	ObjectInstance result = m_vm.try_invoke(method, args, exception);
	return InvokeResult(result, exception);
}

InvokeResult FuncCallState::try_invoke_method(MethodSymbol* method, std::initializer_list<ObjectInstance> args)
{
	return try_invoke_method(method, std::span<const ObjectInstance>(args.begin(), args.size()));
}

ObjectInstance FuncCallState::invoke_native(FuncHandler handler, std::span<const ObjectInstance> args)
{
	return m_vm.invoke_native_handler(handler, args);
}

ObjectInstance FuncCallState::invoke_native(FuncHandler handler, std::initializer_list<ObjectInstance> args)
{
	return m_vm.invoke_native_handler(handler, std::span<const ObjectInstance>(args.begin(), args.size()));
}

InvokeResult FuncCallState::try_invoke_into(MethodSymbol* method, std::span<const ObjectInstance> args, ObjectInstance destination)
{
	if (destination != nullptr)
	{
		// Only storage the runtime owns may be written into. A buffer the library
		// allocated itself (an alloca'd block, a C++ member) is refused rather than
		// trusted: the runtime cannot size it, and the return paths read its header.
		GarbageCollector& collector = m_vm.get_collector();
		ObjectInstance ownSlot = get_return_destination();
		const bool isOwnReturnSlot = ownSlot != nullptr
			&& ownSlot.get_memory() == destination.get_memory();
		const bool isHeapCell = collector.is_heap_backed(destination.get_memory());

		if (!isOwnReturnSlot && !isHeapCell)
			throw std::invalid_argument("try_invoke_into: destination memory does not belong to the runtime");
	}

	ObjectInstance exception = ObjectInstance::null();
	const TypeShape* shape = destination != nullptr ? destination.get_shape() : nullptr;
	ObjectInstance result = m_vm.try_invoke(method, args, exception, destination.get_memory(), shape != nullptr ? shape->get_size() : 0);
	return InvokeResult(result, exception);
}

template<typename T>
std::optional<T> FuncCallState::invoke_scalar(MethodSymbol* method, std::span<const ObjectInstance> args, StructSymbol* expected, ObjectInstance& outException)
{
	// A declared scalar result is written into this state's scratch storage and read out
	// immediately; anything else takes the ordinary path, which boxes.
	if (expected != nullptr && method != nullptr && method->get_return_type() == expected)
	{
		ObjectInstance exception = ObjectInstance::null();
		ObjectInstance result = m_vm.try_invoke(method, args, exception, invoke_scratch_payload(), InvokeScratch::PayloadBytes);
		if (exception != nullptr)
		{
			outException = exception;
			return std::nullopt;
		}

		if (result == nullptr)
			return std::nullopt;

		// the engine reports in-place placement by handing back the scratch itself
		if (result.get_memory() == invoke_scratch_payload())
		{
			T value{};
			std::memcpy(&value, invoke_scratch_payload(), sizeof(T));
			return value;
		}
	}

	InvokeResult result = try_invoke_method(method, args);
	if (!result.is_ok())
	{
		outException = result.get_exception();
		return std::nullopt;
	}

	if constexpr (std::is_same_v<T, bool>)
		return result.get_value().as_boolean();

	return result.get_value().as_integer();
}

std::optional<std::int64_t> FuncCallState::try_invoke_integer(MethodSymbol* method, std::span<const ObjectInstance> args, ObjectInstance& outException)
{
	return invoke_scalar<std::int64_t>(method, args, m_vm.get_model().get_table().get_integer_primitive(), outException);
}

std::optional<std::int64_t> FuncCallState::try_invoke_integer(MethodSymbol* method, std::initializer_list<ObjectInstance> args, ObjectInstance& outException)
{
	return try_invoke_integer(method, std::span<const ObjectInstance>(args.begin(), args.size()), outException);
}

std::optional<bool> FuncCallState::try_invoke_boolean(MethodSymbol* method, std::span<const ObjectInstance> args, ObjectInstance& outException)
{
	return invoke_scalar<bool>(method, args, m_vm.get_model().get_table().get_boolean_primitive(), outException);
}

std::optional<bool> FuncCallState::try_invoke_boolean(MethodSymbol* method, std::initializer_list<ObjectInstance> args, ObjectInstance& outException)
{
	return try_invoke_boolean(method, std::span<const ObjectInstance>(args.begin(), args.size()), outException);
}

InvokeResult FuncCallState::new_object(StructSymbol* type)
{
	ConstructorSymbol* ctor = find_parameterless_constructor(type);
	if (ctor == nullptr)
	{
		const TypeShape* shape = m_vm.get_pragmatic().find_or_create_type_shape(m_vm.get_model(), type);
		ObjectInstance instance = m_vm.get_collector().allocate_instance(shape);
		return InvokeResult(instance, ObjectInstance::null());
	}

	return new_object(type, ctor, {});
}

InvokeResult FuncCallState::new_object(StructSymbol* type, ConstructorSymbol* ctor, std::span<const ObjectInstance> args)
{
	const TypeShape* shape = m_vm.get_pragmatic().find_or_create_type_shape(m_vm.get_model(), type);
	ObjectInstance instance = m_vm.get_collector().allocate_instance(shape);

	gmt::inline_vector<ObjectInstance, 8> fullArgs;
	fullArgs.push_back(instance);
	for (const ObjectInstance& arg : args)
		fullArgs.push_back(arg);

	ObjectInstance exception = ObjectInstance::null();
	m_vm.try_invoke(ctor, fullArgs.get_vector(), exception);

	if (exception != nullptr)
		return InvokeResult(ObjectInstance::null(), exception);

	return InvokeResult(instance, ObjectInstance::null());
}

InvokeResult FuncCallState::new_object(StructSymbol* type, ConstructorSymbol* ctor, std::initializer_list<ObjectInstance> args)
{
	return new_object(type, ctor, std::span<const ObjectInstance>(args.begin(), args.size()));
}

namespace
{
	// a destination that is anything but the return slot is storage the collector does not scan,
	// so a shape carrying references into it could have them collected under the buffer
	bool shape_holds_references(const shard::TypeShape* shape)
	{
		if (shape == nullptr)
			return false;

		for (std::size_t i = 0; i < shape->get_slot_count(); ++i)
		{
			const shard::TypeShape::SlotInfo& slot = shape->get_slot(static_cast<std::uint32_t>(i));
			if (slot.fieldShape != nullptr && (slot.fieldShape->is_reference() || slot.isNullable))
				return true;
		}

		return false;
	}
}

Heaped<ObjectInstance> InvokeResult::take_owned() const
{
	return Heaped<ObjectInstance>(m_value);
}

Borrowed<ObjectInstance> FuncCallState::new_object_into(std::byte* destination, std::size_t bytes, StructSymbol* type, ConstructorSymbol* ctor, std::span<const ObjectInstance> args)
{
	if (destination == nullptr || type == nullptr)
		throw std::invalid_argument("a placement needs a destination and a type");

	const TypeShape* shape = m_vm.get_pragmatic().find_or_create_type_shape(m_vm.get_model(), type);
	const std::size_t size = shape != nullptr ? shape->get_size() : 0;
	if (size == 0 || size > bytes)
		throw std::invalid_argument("the destination cannot hold the placed type");

	// the call's own return slot is a frame slot of the caller, which the collector scans; any
	// other destination is storage of the caller's that nothing keeps a reference in alive
	const ObjectInstance returnSlot = get_return_destination();
	const bool isReturnSlot = !returnSlot.is_null() && returnSlot.get_memory() == destination;
	if (!isReturnSlot && shape_holds_references(shape))
		throw std::invalid_argument("a destination that is not the return slot may not hold references");

	ObjectHeader* header = header_of(destination);
	header->shape = shape;
	header->control = ObjectHeader::STACK_PINNED;
	header->payloadBytes = static_cast<std::uint32_t>(size);

	// frame-resident storage is never counted, so the pin is the only thing keeping a constructor
	// that allocates from collecting what it has built so far; the guard drops it on every path
	ObjectInstance instance(shape, destination, &m_vm.get_collector());
	ScopedPin pinned(m_vm.get_collector(), instance);

	ObjectInstance exception = ObjectInstance::null();
	if (ctor != nullptr)
	{
		gmt::inline_vector<ObjectInstance, 8> fullArgs;
		fullArgs.push_back(instance);
		for (const ObjectInstance& arg : args)
			fullArgs.push_back(arg);

		m_vm.try_invoke(ctor, fullArgs.get_vector(), exception);
	}

	if (exception != nullptr)
	{
		propagate(exception);
		return Borrowed<ObjectInstance>(ObjectInstance::null());
	}

	return Borrowed<ObjectInstance>(instance);
}

Borrowed<ObjectInstance> FuncCallState::new_object_into(std::byte* destination, std::size_t bytes, StructSymbol* type, ConstructorSymbol* ctor, std::initializer_list<ObjectInstance> args)
{
	return new_object_into(destination, bytes, type, ctor, std::span<const ObjectInstance>(args.begin(), args.size()));
}

InvokeResult FuncCallState::get_property(ObjectInstance obj, PropertySymbol* property)
{
	AccessorSymbol* getter = property->get_getter();
	if (getter == nullptr)
		throw std::invalid_argument("property has no getter");

	const ObjectInstance args[1] = { obj };
	return try_invoke_method(getter, std::span<const ObjectInstance>(args, 1));
}

InvokeResult FuncCallState::set_property(ObjectInstance obj, PropertySymbol* property, ObjectInstance value)
{
	AccessorSymbol* setter = property->get_setter();
	if (setter == nullptr)
		throw std::invalid_argument("property has no setter");

	const ObjectInstance args[2] = { obj, value };
	return try_invoke_method(setter, std::span<const ObjectInstance>(args, 2));
}

DelegateRef FuncCallState::wrap_delegate(ObjectInstance delegate)
{
	return DelegateRef(m_vm, delegate);
}

ObjectInstance FuncCallState::launch_async(MethodSymbol* method, std::span<const ObjectInstance> args)
{
	return m_vm.get_async().launch(method, args);
}

ObjectInstance FuncCallState::launch_async(MethodSymbol* method, std::initializer_list<ObjectInstance> args)
{
	return launch_async(method, std::span<const ObjectInstance>(args.begin(), args.size()));
}

ObjectInstance FuncCallState::await(ObjectInstance task)
{
	return m_vm.get_async().await(task);
}

bool FuncCallState::is_task_completed(ObjectInstance task)
{
	return m_vm.get_async().is_completed(task);
}

void FuncCallState::complete(ObjectInstance task, ObjectInstance result)
{
	m_vm.get_async().complete(task, result);
}

void FuncCallState::complete(ObjectInstance task)
{
	m_vm.get_async().complete(task);
}

void FuncCallState::fail(ObjectInstance task, ObjectInstance exception)
{
	m_vm.get_async().fail(task, exception);
}
