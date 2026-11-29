#include <shard/libframework/FuncCallState.hpp>


#include <shard/runtime/GarbageCollector.hpp>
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

namespace
{
	// a delegate value is a capture box instance: its single method is the lambda body,
	// invoked with the box itself as the receiver. The true box type comes from the
	// object's header, which a frame-resident box keeps exactly like a heap one
	void prepare_delegate_call(const ObjectInstance& box, std::initializer_list<ObjectInstance> args,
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

ObjectInstance DelegateRef::operator()(std::initializer_list<ObjectInstance> args) const
{
	if (!is_valid())
		throw std::runtime_error("DelegateRef is not valid");

	MethodSymbol* target = nullptr;
	gmt::inline_vector<ObjectInstance, 8> arguments;
	prepare_delegate_call(m_delegate, args, target, arguments);
	return m_vm->invoke_method(target, arguments.get_vector());
}

ObjectInstance DelegateRef::operator()(ObjectInstance destination, std::initializer_list<ObjectInstance> args) const
{
	if (!is_valid())
		throw std::runtime_error("DelegateRef is not valid");

	MethodSymbol* target = nullptr;
	gmt::inline_vector<ObjectInstance, 8> arguments;
	prepare_delegate_call(m_delegate, args, target, arguments);
	return m_vm->invoke_method_into(target, arguments.get_vector(), destination);
}

std::optional<std::int64_t> DelegateRef::call_integer(std::initializer_list<ObjectInstance> args) const
{
	return call_scalar<std::int64_t>(args, m_vm->get_model().get_table().get_integer_primitive());
}

std::optional<bool> DelegateRef::call_boolean(std::initializer_list<ObjectInstance> args) const
{
	return call_scalar<bool>(args, m_vm->get_model().get_table().get_boolean_primitive());
}

template<typename T>
std::optional<T> DelegateRef::call_scalar(std::initializer_list<ObjectInstance> args, StructSymbol* expected) const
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
		ObjectInstance result = m_vm->try_invoke_method_into(target, span, m_scratch.payload(), InvokeScratch::PayloadBytes, exception);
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
	ObjectInstance value = m_vm->invoke_method(target, span);
	if (value == nullptr)
		return std::nullopt;

	if constexpr (std::is_same_v<T, bool>)
		return value.as_boolean();

	return value.as_integer();
}

FuncCallState::FuncCallState(VirtualMachine& vm, CallStackFrame* frame, std::span<const ObjectInstance> arguments, MethodSymbol* method, ObjectInstance returnDestination)
	: m_vm(vm)
	, m_frame(frame)
	, m_method(method)
	, m_arguments(arguments)
	, m_returnValue(ObjectInstance::null())
	, m_returnDestination(returnDestination)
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
	return m_arguments.size();
}

ObjectInstance FuncCallState::get_argument(std::size_t index) const
{
	if (index >= m_arguments.size())
		throw std::out_of_range("argument index out of range");

	return m_arguments[index];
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
	m_returnValue = value;
}

void FuncCallState::set_return_boolean(bool value)
{
	const TypeShape* shape = m_vm.get_primitive_shapes().boolean;
	std::memcpy(m_returnBuffer, &value, sizeof(bool));
	m_returnValue = ObjectInstance(shape, m_returnBuffer);
}

void FuncCallState::set_return_integer(std::int64_t value)
{
	const TypeShape* shape = m_vm.get_primitive_shapes().integer;
	std::memcpy(m_returnBuffer, &value, sizeof(std::int64_t));
	m_returnValue = ObjectInstance(shape, m_returnBuffer);
}

void FuncCallState::set_return_nint(std::uintptr_t value)
{
	const TypeShape* shape = m_vm.get_primitive_shapes().nint;
	std::memcpy(m_returnBuffer, &value, sizeof(std::uintptr_t));
	m_returnValue = ObjectInstance(shape, m_returnBuffer);
}

void FuncCallState::set_return_float(double value)
{
	const TypeShape* shape = m_vm.get_primitive_shapes().floatReal;
	std::memcpy(m_returnBuffer, &value, sizeof(double));
	m_returnValue = ObjectInstance(shape, m_returnBuffer);
}

void FuncCallState::set_return_char(wchar_t value)
{
	const TypeShape* shape = m_vm.get_primitive_shapes().character;
	std::memcpy(m_returnBuffer, &value, sizeof(wchar_t));
	m_returnValue = ObjectInstance(shape, m_returnBuffer);
}

void FuncCallState::set_return_byte(std::uint8_t value)
{
	const TypeShape* shape = m_vm.get_primitive_shapes().byte;
	std::memcpy(m_returnBuffer, &value, sizeof(std::uint8_t));
	m_returnValue = ObjectInstance(shape, m_returnBuffer);
}

void FuncCallState::set_return_string(std::wstring_view value)
{
	m_returnValue = m_vm.create_string(value);
}

const TypeShape* FuncCallState::nullable_return_shape() const
{
	StructSymbol* returnType = nullptr;
	if (m_method != nullptr)
		returnType = m_method->get_return_type();
	else if ((m_frame != nullptr) && (m_frame->get_method() != nullptr))
		returnType = m_frame->get_method()->get_return_type();

	if (m_method != nullptr && m_method->get_is_generic_instantiation())
	{
		GenericMethodSymbol* generic = static_cast<GenericMethodSymbol*>(m_method);
		returnType = m_vm.get_model().substitute_type(returnType, generic->get_type_arguments());
	}
	else if (!m_arguments.empty() && m_arguments.front().get_shape() != nullptr)
	{
		StructSymbol* receiverType = m_arguments.front().get_shape()->get_base_type();
		if (receiverType != nullptr && receiverType->get_kind() == SyntaxKind::GenericType)
			returnType = m_vm.get_model().substitute_type(returnType, static_cast<GenericTypeSymbol*>(receiverType));
	}

	if ((returnType == nullptr) || (returnType->get_kind() != SyntaxKind::NullableType))
		throw std::invalid_argument("method does not return a nullable");

	return m_vm.get_pragmatic().find_or_create_type_shape(m_vm.get_model(), returnType);
}

void FuncCallState::write_nullable_return(bool hasValue, const void* payload, std::size_t payloadBytes, const TypeShape* valueShape)
{
	const TypeShape* shape = valueShape != nullptr ? valueShape : nullable_return_shape();
	if (!hasValue)
	{
		m_returnValue = ObjectInstance(shape, nullptr, &m_vm.get_collector());
		return;
	}

	if (shape->is_reference())
	{
		std::byte* pointer = nullptr;
		if (payload != nullptr && payloadBytes == sizeof(std::byte*))
			std::memcpy(&pointer, payload, sizeof(std::byte*));
		if (pointer != nullptr && !m_vm.get_collector().is_heap_backed(pointer))
			throw std::runtime_error("native nullable return has an unresolved value representation");
		m_returnValue = ObjectInstance(shape, pointer, &m_vm.get_collector());
		return;
	}

	std::memset(m_returnBuffer, 0, sizeof(m_returnBuffer));
	if (payload != nullptr && payloadBytes > 0)
		std::memcpy(m_returnBuffer, payload, payloadBytes);

	m_returnValue = ObjectInstance(shape, m_returnBuffer, &m_vm.get_collector());
}

void FuncCallState::set_return_empty_nullable()
{
	write_nullable_return(false, nullptr, 0);
}

void FuncCallState::set_return_nullable_boolean(bool hasValue, bool value)
{
	write_nullable_return(hasValue, &value, sizeof(bool), m_vm.get_primitive_shapes().boolean);
}

void FuncCallState::set_return_nullable_integer(bool hasValue, std::int64_t value)
{
	write_nullable_return(hasValue, &value, sizeof(std::int64_t), m_vm.get_primitive_shapes().integer);
}

void FuncCallState::set_return_nullable_nint(bool hasValue, std::uintptr_t value)
{
	write_nullable_return(hasValue, &value, sizeof(std::uintptr_t), m_vm.get_primitive_shapes().nint);
}

void FuncCallState::set_return_nullable_float(bool hasValue, double value)
{
	write_nullable_return(hasValue, &value, sizeof(double), m_vm.get_primitive_shapes().floatReal);
}

void FuncCallState::set_return_nullable_char(bool hasValue, wchar_t value)
{
	write_nullable_return(hasValue, &value, sizeof(wchar_t), m_vm.get_primitive_shapes().character);
}

void FuncCallState::set_return_nullable_byte(bool hasValue, std::uint8_t value)
{
	write_nullable_return(hasValue, &value, sizeof(std::uint8_t), m_vm.get_primitive_shapes().byte);
}

void FuncCallState::set_return_nullable_string(bool hasValue, std::wstring_view value)
{
	if (!hasValue)
	{
		set_return_empty_nullable();
		return;
	}

	ObjectInstance text = m_vm.create_string(value);
	std::byte* pointer = text.get_memory();
	write_nullable_return(true, &pointer, sizeof(std::byte*), m_vm.get_primitive_shapes().string);
}

void FuncCallState::set_return_nullable_reference(bool hasValue, ObjectInstance value)
{
	std::byte* pointer = value.get_memory();
	bool present = hasValue && (pointer != nullptr);

	write_nullable_return(present, &pointer, sizeof(std::byte*), value.get_shape());
}

ObjectInstance FuncCallState::get_return_value() const
{
	return m_returnValue;
}

ObjectInstance FuncCallState::get_return_destination() const
{
	return m_returnDestination;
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
	ObjectInstance result = m_vm.try_invoke_method(method, args, exception);
	return InvokeResult(result, exception);
}

InvokeResult FuncCallState::try_invoke_method(MethodSymbol* method, std::initializer_list<ObjectInstance> args)
{
	return try_invoke_method(method, std::span<const ObjectInstance>(args.begin(), args.size()));
}

InvokeResult FuncCallState::try_invoke_into(MethodSymbol* method, std::span<const ObjectInstance> args, ObjectInstance destination)
{
	if (destination != nullptr)
	{
		// Only storage the runtime owns may be written into. A buffer the library
		// allocated itself (an alloca'd block, a C++ member) is refused rather than
		// trusted: the runtime cannot size it, and the return paths read its header.
		GarbageCollector& collector = m_vm.get_collector();
		const bool isOwnReturnSlot = m_returnDestination != nullptr
			&& destination.get_memory() == m_returnDestination.get_memory();
		const bool isHeapCell = collector.is_heap_backed(destination.get_memory());

		if (!isOwnReturnSlot && !isHeapCell)
			throw std::invalid_argument("try_invoke_into: destination memory does not belong to the runtime");
	}

	ObjectInstance exception = ObjectInstance::null();
	ObjectInstance result = m_vm.try_invoke_method_into(method, args, destination, exception);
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
		ObjectInstance result = m_vm.try_invoke_method_into(method, args, invoke_scratch_payload(), InvokeScratch::PayloadBytes, exception);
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
	m_vm.try_invoke_method(ctor, fullArgs.get_vector(), exception);

	if (exception != nullptr)
		return InvokeResult(ObjectInstance::null(), exception);

	return InvokeResult(instance, ObjectInstance::null());
}

InvokeResult FuncCallState::new_object(StructSymbol* type, ConstructorSymbol* ctor, std::initializer_list<ObjectInstance> args)
{
	return new_object(type, ctor, std::span<const ObjectInstance>(args.begin(), args.size()));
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
	return m_vm.launch_async_method(method, args);
}

ObjectInstance FuncCallState::launch_async(MethodSymbol* method, std::initializer_list<ObjectInstance> args)
{
	return launch_async(method, std::span<const ObjectInstance>(args.begin(), args.size()));
}

ObjectInstance FuncCallState::await(ObjectInstance task)
{
	return m_vm.await_task(task);
}

bool FuncCallState::is_task_completed(ObjectInstance task)
{
	return m_vm.is_task_completed(task);
}

void FuncCallState::complete(ObjectInstance task, ObjectInstance result)
{
	m_vm.complete_task(task, result);
}

void FuncCallState::complete(ObjectInstance task)
{
	m_vm.complete_task(task);
}

void FuncCallState::fail(ObjectInstance task, ObjectInstance exception)
{
	m_vm.fail_task(task, exception);
}