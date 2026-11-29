#include <shard/LibraryMetadata.hpp>

#include <shard/runtime/VirtualMachine.hpp>

#include <string>
#include <shard/libframework/FuncCallState.hpp>
#include <shard/runtime/AsyncRuntime.hpp>

#include <shard/compilation/ByteCodeDecoder.hpp>
#include <shard/compilation/VirtualProgramImage.hpp>

#include <shard/parsing/SyntaxKind.hpp>

#include <shard/pragmatic/FrameLayout.hpp>
#include <shard/pragmatic/PragmaticModel.hpp>
#include <shard/pragmatic/TypeShape.hpp>

#include <shard/semantic/SemanticModel.hpp>
#include <shard/semantic/SymbolTable.hpp>
#include <shard/semantic/symbols/AccessorSymbol.hpp>
#include <shard/semantic/symbols/ArrayTypeSymbol.hpp>
#include <shard/semantic/symbols/DelegateTypeSymbol.hpp>
#include <shard/semantic/symbols/FieldSymbol.hpp>
#include <shard/semantic/symbols/GenericTypeSymbol.hpp>
#include <shard/semantic/symbols/IndexatorSymbol.hpp>
#include <shard/semantic/symbols/MethodSymbol.hpp>
#include <shard/semantic/symbols/NullableTypeSymbol.hpp>
#include <shard/semantic/symbols/PropertySymbol.hpp>
#include <shard/semantic/symbols/StructSymbol.hpp>

#include <gmt/Allocator.hpp>
#include <gmt/Concat.hpp>
#include <gmt/Containers.hpp>
#include <gmt/SmallVector.hpp>
#include <gmt/Strings.hpp>

#include <stdexcept>

using namespace shard;

namespace
{
	std::size_t native_argument_count(MethodSymbol* method)
	{
		std::size_t count = method->get_parameters().size();
		if (method->get_linking() == LINK_INSTANCE)
			++count;

		return count;
	}

	void native_array_length(FuncCallState& state)
	{
		state.set_return_integer(state.get_argument(0).as_length());
	}

	void native_range_move_next(FuncCallState& state)
	{
		ObjectInstance self = state.get_argument(0);
		SymbolTable& table = state.get_vm().get_model().get_table();

		FieldSymbol* currentField = static_cast<FieldSymbol*>(table.get_standard_type(StandardTypes::RangeEnumerable_CurrentField));
		FieldSymbol* toField = static_cast<FieldSymbol*>(table.get_standard_type(StandardTypes::RangeEnumerable_ToField));

		ObjectInstance current = self.get_field(currentField);
		std::int64_t value = current.as_integer() + 1;
		current.write_integer(value);

		state.set_return_boolean(value < self.get_field(toField).as_integer());
	}

	void native_range_current_get(FuncCallState& state)
	{
		SymbolTable& table = state.get_vm().get_model().get_table();
		FieldSymbol* currentField = static_cast<FieldSymbol*>(table.get_standard_type(StandardTypes::RangeEnumerable_CurrentField));

		state.set_return_integer(state.get_argument(0).get_field(currentField).as_integer());
	}
}

VirtualMachine::VirtualMachine(VirtualProgramImage& program, SemanticModel& model, PragmaticModel& pragmatic)
	: m_program(program)
	, m_model(model)
	, m_pragmatic(pragmatic)
	, m_collector(model, pragmatic)
{
	SymbolTable& table = m_model.get_table();
	m_primitiveShapes.boolean = resolve_shape(table.get_boolean_primitive());
	m_primitiveShapes.integer = resolve_shape(table.get_integer_primitive());
	m_primitiveShapes.floatReal = resolve_shape(table.get_float_primitive());
	m_primitiveShapes.character = resolve_shape(table.get_char_primitive());
	m_primitiveShapes.nint = resolve_shape(table.get_nint_primitive());
	m_primitiveShapes.byte = resolve_shape(table.get_byte_primitive());
	m_primitiveShapes.string = resolve_shape(table.get_string_primitive());

	for (PropertySymbol* property : table.get_array_primitive()->properties)
	{
		if ((property == nullptr) || property->get_name() != L"Length")
			continue;

		if (!(property->get_getter() == nullptr))
			property->get_getter()->set_function_pointer(reinterpret_cast<void*>(&native_array_length));
	}

	SyntaxSymbol* rangeMoveNext = table.get_standard_type(StandardTypes::RangeEnumerable_MoveNext);
	if (rangeMoveNext != nullptr && rangeMoveNext->is_method())
		static_cast<MethodSymbol*>(rangeMoveNext)->set_function_pointer(reinterpret_cast<void*>(&native_range_move_next));

	SyntaxSymbol* rangeCurrentGet = table.get_standard_type(StandardTypes::RangeEnumerable_Current_get);
	if (rangeCurrentGet != nullptr && rangeCurrentGet->is_method())
		static_cast<MethodSymbol*>(rangeCurrentGet)->set_function_pointer(reinterpret_cast<void*>(&native_range_current_get));

	m_async = gmt::make_unique<AsyncRuntime>(*this);
}

VirtualMachine::~VirtualMachine()
{
	// suspended async frames are not part of the active chain; release them
	// before the collector and the frame pool die
	if (m_async)
	{
		m_async->nativeResources.clear();

		for (auto& [key, record] : m_async->tasks)
		{
			if (record.child == nullptr)
				continue;

			m_collector.unregister_frame(record.child);
			CallStackFrame::destroy(record.child, &m_framePool);
			record.child = nullptr;
		}

		m_async->tasks.clear();
		m_async->runnable.clear();
		m_async->runnableHead = 0;
		m_async->pendingContinuations.clear();
	}

	while (m_currentFrame != nullptr)
		pop_frame();
}

const TypeShape* VirtualMachine::resolve_shape(StructSymbol* type)
{
	if (type == nullptr)
		return nullptr;

	return m_pragmatic.find_or_create_type_shape(m_model, type);
}

const TypeShape* VirtualMachine::primitive_shape(StructSymbol* type) const
{
	if (type == nullptr)
		return nullptr;

	SymbolTable& table = m_model.get_table();
	if (type == table.get_integer_primitive())
		return m_primitiveShapes.integer;
	if (type == table.get_float_primitive())
		return m_primitiveShapes.floatReal;
	if (type == table.get_char_primitive())
		return m_primitiveShapes.character;
	if (type == table.get_nint_primitive())
		return m_primitiveShapes.nint;
	if (type == table.get_byte_primitive())
		return m_primitiveShapes.byte;
	if (type == table.get_string_primitive())
		return m_primitiveShapes.string;

	return nullptr;
}

CallStackFrame* VirtualMachine::push_frame(MethodSymbol* method, const FrameLayout* layout, std::byte* externalReturnEntry, std::size_t externalReturnPayload)
{
	// call opcodes already fetched the layout to size their argument stack;
	// only host-initiated invocations pay for the lookup here
	if (layout == nullptr)
		layout = m_pragmatic.find_frame_layout(method);

	CallStackFrame* frame = CallStackFrame::create(method, layout, m_model, m_pragmatic, m_currentFrame, &m_collector, externalReturnEntry, externalReturnPayload, &m_framePool);
	m_collector.register_frame(frame);
	m_currentFrame = frame;
	return frame;
}

void VirtualMachine::pop_frame()
{
	CallStackFrame* frame = m_currentFrame;
	m_currentFrame = frame->get_previous();
	abandon_children(frame);
	prune_tasks_for_frame(frame);
	m_collector.unregister_frame(frame);
	CallStackFrame::destroy(frame, &m_framePool);
}

bool VirtualMachine::is_void_method(MethodSymbol* method) const
{
	if ((method->get_return_type() == nullptr))
		return true;

	return method->get_return_type() == m_model.get_table().get_void_primitive();
}

bool VirtualMachine::is_instance_of(const TypeShape* objectShape, StructSymbol* targetType) const
{
	if (objectShape == nullptr || (targetType == nullptr))
		return false;

	StructSymbol* baseType = objectShape->get_base_type();
	while (baseType->get_kind() == SyntaxKind::NullableType)
		baseType = static_cast<NullableTypeSymbol*>(baseType)->get_underlaying_type();

	while (targetType->get_kind() == SyntaxKind::NullableType)
		targetType = static_cast<NullableTypeSymbol*>(targetType)->get_underlaying_type();

	if (baseType == targetType)
		return true;

	for (StructSymbol* interfaceType : baseType->interfaces)
	{
		if (interfaceType == nullptr)
			continue;

		StructSymbol* candidate = interfaceType;
		if (candidate->get_kind() == SyntaxKind::GenericType)
			candidate = static_cast<GenericTypeSymbol*>(candidate)->get_underlaying_type();

		if (candidate == targetType)
			return true;
	}

	return false;
}

void VirtualMachine::push_scalar(CallStackFrame* frame, const ScalarResult& result)
{
	std::size_t bytes = result.shape != nullptr ? result.shape->get_size() : sizeof(std::uint64_t);
	frame->push_entry(result.shape, false, &result.payload, bytes);
}

void VirtualMachine::propagate_exception(CallStackFrame* into, ObjectInstance exception)
{
	into->set_current_exception(exception);
	into->set_interruption(InterruptionReason::ExceptionRaised);
}

void VirtualMachine::throw_value(CallStackFrame* frame, ObjectInstance value)
{
	ObjectInstance payload = value;
	const TypeShape* shape = value.get_shape();

	if (shape != nullptr && !shape->is_reference())
	{
		// primitives are boxed so in-flight exceptions are uniformly heap objects (E7)
		std::uint64_t scratch = 0;
		std::memcpy(&scratch, value.get_memory(), shape->get_size());

		payload = m_collector.allocate_instance(shape);
		std::memcpy(payload.get_memory(), &scratch, shape->get_size());
	}

	inject_stack_trace(payload, frame);
	propagate_exception(frame, payload);
}

gmt::wstring VirtualMachine::build_stack_trace(CallStackFrame* frame) const
{
	gmt::wstring trace;

	for (CallStackFrame* current = frame; current != nullptr; current = current->get_previous())
	{
		MethodSymbol* method = current->get_method();
		if (method == nullptr)
			continue;

		trace.append(L"    at ");
		trace.append(method->get_full_name());
		trace.append(L"\n");
	}

	if (!trace.empty())
		trace.shrink_to_fit();

	return trace;
}

void VirtualMachine::inject_stack_trace(ObjectInstance exception, CallStackFrame* frame)
{
	if ((exception == nullptr) || (exception.get_shape() == nullptr))
		return;

	const TypeShape* shape = exception.get_shape();
	if (!shape->is_reference())
		return;

	StructSymbol* baseType = shape->get_base_type();
	if (baseType == nullptr)
		return;

	SymbolTable& table = m_model.get_table();
	StructSymbol* throwableType = static_cast<StructSymbol*>(table.get_standard_type(StandardTypes::IThrowable));
	if (!is_instance_of(shape, throwableType))
		return;

	gmt::wstring trace = build_stack_trace(frame);
	if (trace.empty())
		return;

	// the standard exceptions expose a dedicated backing field; other
	// implementations are traced through the interface property setter
	FieldSymbol* stackTraceField = nullptr;
	if (baseType == table.get_standard_type(StandardTypes::RuntimeException))
	{
		stackTraceField = static_cast<FieldSymbol*>(table.get_standard_type(StandardTypes::RuntimeException_StackTraceField));
	}
	else if (baseType == table.get_standard_type(StandardTypes::UndefinedBehaviour))
	{
		stackTraceField = static_cast<FieldSymbol*>(table.get_standard_type(StandardTypes::UndefinedBehaviour_StackTraceField));
	}
	else
	{
		for (FieldSymbol* field : baseType->fields)
		{
			if (field == nullptr)
				continue;

			if (field->get_name() == L"_stackTrace")
			{
				stackTraceField = field;
				break;
			}
		}
	}

	AccessorSymbol* setter = nullptr;
	if (stackTraceField == nullptr)
	{
		SyntaxSymbol* interfaceSetter = table.get_standard_type(StandardTypes::IThrowable_setStackTrace);
		if ((interfaceSetter == nullptr) || !interfaceSetter->is_method())
			return;

		setter = static_cast<AccessorSymbol*>(interfaceSetter);
	}

	// the allocations below may trigger a collection; keep the exception alive
	m_collector.add_root(exception);
	ObjectInstance traceString = create_string(trace);

	if (stackTraceField != nullptr)
	{
		exception.set_field(stackTraceField, traceString);
	}
	else
	{
		ObjectInstance arguments[2] = { exception, traceString };
		ObjectInstance ignored;
		try_invoke_method(setter, std::span<const ObjectInstance>(arguments, 2), ignored);
	}

	m_collector.remove_root(exception);
}

void VirtualMachine::raise_runtime_exception(std::wstring_view message)
{
	raise_exception(build_runtime_exception(message));
}

ObjectInstance VirtualMachine::build_runtime_exception(std::wstring_view message)
{
	SymbolTable& table = m_model.get_table();
	StructSymbol* exceptionType = static_cast<StructSymbol*>(table.get_standard_type(StandardTypes::RuntimeException));

	const TypeShape* shape = m_pragmatic.find_or_create_type_shape(m_model, exceptionType);
	ObjectInstance exception = m_collector.allocate_instance(shape);
	m_collector.add_root(exception);

	FieldSymbol* messageField = static_cast<FieldSymbol*>(table.get_standard_type(StandardTypes::RuntimeException_MessageField));
	FieldSymbol* stackTraceField = static_cast<FieldSymbol*>(table.get_standard_type(StandardTypes::RuntimeException_StackTraceField));

	exception.set_field(messageField, create_string(message));
	exception.set_field(stackTraceField, create_string(L""));
	m_collector.remove_root(exception);

	inject_stack_trace(exception, m_currentFrame);

	return exception;
}

void VirtualMachine::raise_exception(ObjectInstance exception)
{
	if (m_exceptionCapture != nullptr)
	{
		*m_exceptionCapture = exception;
		return;
	}

	if (m_currentFrame == nullptr)
	{
		m_hasUnhandledException = true;
		m_unhandledException = exception;
		return;
	}

	propagate_exception(m_currentFrame, exception);
}

ObjectInstance VirtualMachine::create_string(std::wstring_view value)
{
	return m_collector.allocate_string(value);
}


void VirtualMachine::execute_frame(CallStackFrame* frame)
{
	MethodSymbol* method = frame->get_method();
	std::size_t entry = reinterpret_cast<std::size_t>(method->get_function_pointer());
	std::size_t resume = frame->get_instruction_pointer();

	if (frame->get_interruption() == InterruptionReason::Awaiting)
		frame->set_interruption(InterruptionReason::None);

	// Resume within the method's original bounds so backward jumps remain valid.
	ByteCodeDecoder decoder(m_program.get_text_section(), entry);
	if (resume != 0)
		decoder.set_cursor(resume);

	while (true)
	{
		InterruptionReason interruption = frame->get_interruption();
		if (interruption == InterruptionReason::ExceptionRaised)
		{
			if (handle_exception_in_frame(frame, decoder))
				continue;

			return;
		}

		if (interruption == InterruptionReason::ValueReturned)
			return;

		if (interruption == InterruptionReason::Awaiting)
			return;

		if (decoder.is_eof())
			return;

		OpCode opcode = decoder.absorb_opcode();
		process_code(frame, decoder, opcode);
	}
}

ObjectInstance VirtualMachine::write_return_value(const TypeShape* returnShape, std::byte* destination, ObjectInstance value)
{
	if (value == nullptr)
		return ObjectInstance(returnShape, nullptr, &m_collector);

	if (returnShape != nullptr && !returnShape->is_reference())
	{
		m_collector.pin(value);
		if (destination == nullptr || (m_collector.is_heap_backed(destination)
			&& GarbageCollector::get_header(destination)->payloadBytes < returnShape->get_size()))
		{
			ObjectInstance storage = m_collector.allocate_instance(returnShape);
			destination = storage.get_memory();
		}

		if (destination != value.get_memory())
			std::memcpy(destination, value.get_memory(), returnShape->get_size());

		m_collector.unpin(1);
		return ObjectInstance(returnShape, destination, &m_collector);
	}

	return ObjectInstance(returnShape, value.get_memory(), &m_collector);
}

ObjectInstance VirtualMachine::invoke_into(MethodSymbol* method, std::span<const ObjectInstance> arguments, std::byte* destination, const FrameLayout* layout)
{
	const CallingConvention convention = method->get_calling_convention();
	StructSymbol* returnType = method->get_return_type();
	const TypeShape* returnShape = convention == CallingConvention::NativeSync
		? primitive_shape(returnType)
		: nullptr;

	// the layout resolves the return shape once; only layouts that are still
	// open (or absent) consult the shape cache here
	if (returnShape == nullptr && layout != nullptr && layout->has_return_shape())
	{
		returnShape = layout->get_return_shape();
	}
	else if (returnShape == nullptr && (returnType == nullptr || !m_model.contains_type_parameter(returnType)))
	{
		returnShape = resolve_shape(returnType);
		if (layout != nullptr)
			layout->set_return_shape(returnShape);
	}

	if (convention == CallingConvention::NativeSync || convention == CallingConvention::NativeAsync)
	{
		// a synchronous native may construct its value straight into the caller's
		// storage; an async call hands back a Task wrapper, which has no slot
		ObjectInstance destinationView = ObjectInstance::null();
		if (convention == CallingConvention::NativeSync && destination != nullptr && returnShape != nullptr)
			destinationView = ObjectInstance(returnShape, destination, &m_collector);

		ObjectInstance result = convention == CallingConvention::NativeAsync
			? invoke_native_async(method, arguments)
			: invoke_native(method, arguments, destinationView);
		if (result.get_shape() != nullptr)
			returnShape = result.get_shape();
		return write_return_value(returnShape, destination, result);
	}

	CallStackFrame* frame = push_frame(method, layout, destination, returnShape != nullptr ? returnShape->get_size() : 0);
	for (std::size_t i = 0; i < arguments.size(); ++i)
		frame->set_local(static_cast<std::uint16_t>(i), arguments[i]);

	execute_frame(frame);

	bool raised = frame->get_interruption() == InterruptionReason::ExceptionRaised;
	ObjectInstance exception = frame->get_current_exception();
	ObjectInstance result = raised ? ObjectInstance::null() : frame->get_return_slot();
	pop_frame();

	if (!raised)
		return result;

	if (m_currentFrame == nullptr)
	{
		m_hasUnhandledException = true;
		m_unhandledException = exception;
		return ObjectInstance::null();
	}

	propagate_exception(m_currentFrame, exception);
	return ObjectInstance::null();
}

ObjectInstance VirtualMachine::invoke_managed(MethodSymbol* method, std::span<const ObjectInstance> arguments, const FrameLayout* layout)
{
	StructSymbol* declaredReturn = is_void_method(method) ? nullptr : method->get_return_type();
	const TypeShape* returnShape = nullptr;
	if (declaredReturn != nullptr && !m_model.contains_type_parameter(declaredReturn))
	{
		if (layout != nullptr && layout->has_return_shape())
		{
			returnShape = layout->get_return_shape();
		}
		else
		{
			returnShape = resolve_shape(declaredReturn);
			if (layout != nullptr)
				layout->set_return_shape(returnShape);
		}
	}

	ObjectInstance destination = returnShape != nullptr && returnShape->get_size() > 0
		? m_collector.allocate_instance(returnShape)
		: ObjectInstance::null();

	if (destination != nullptr)
		m_collector.pin(destination);

	CallStackFrame* frame = push_frame(method, layout, destination.get_memory(), returnShape != nullptr ? returnShape->get_size() : 0);
	for (std::size_t i = 0; i < arguments.size(); ++i)
		frame->set_local(static_cast<std::uint16_t>(i), arguments[i]);

	execute_frame(frame);

	bool raised = frame->get_interruption() == InterruptionReason::ExceptionRaised;
	ObjectInstance exception = frame->get_current_exception();
	ObjectInstance result = raised || is_void_method(method) ? ObjectInstance::null() : frame->get_return_slot();

	pop_frame();
	if (destination != nullptr)
		m_collector.unpin(1);

	if (raised)
	{
		if (m_exceptionCapture != nullptr)
		{
			*m_exceptionCapture = exception;
			return ObjectInstance::null();
		}

		if (m_currentFrame == nullptr)
		{
			m_hasUnhandledException = true;
			m_unhandledException = exception;
			return ObjectInstance::null();
		}

		propagate_exception(m_currentFrame, exception);
		return ObjectInstance::null();
	}

	return result;
}

ObjectInstance VirtualMachine::invoke_native_callback(FuncHandler callback, MethodSymbol* method, std::span<const ObjectInstance> arguments, ObjectInstance destination)
{
	for (const ObjectInstance& argument : arguments)
		m_collector.pin(argument);

	FuncCallState state(*this, m_currentFrame, arguments, method, destination);

	try
	{
		callback(state);
	}
	catch (const std::exception& error)
	{
		m_collector.unpin(arguments.size());
		raise_runtime_exception(gmt::utf8_to_wide(error.what()));
		return ObjectInstance::null();
	}

	m_collector.unpin(arguments.size());

	ObjectInstance result = state.get_return_value();
	const TypeShape* returnShape = result.get_shape();
	if (returnShape != nullptr && !returnShape->is_reference() && result != nullptr)
	{
		// the value lives in the call state's own buffer, which dies with this call.
		// when the caller handed us a slot that fits, write it there instead of boxing
		// a second copy; a leaf shape is required because a shape with slots would hold
		// children the destination's owner has to keep reachable
		const bool writable = returnShape->get_slot_count() == 0
			&& destination != nullptr
			&& destination.get_memory() != nullptr
			&& destination.get_shape() != nullptr
			&& destination.get_shape()->get_size() >= returnShape->get_size();

		if (writable)
		{
			std::memcpy(destination.get_memory(), result.get_memory(), returnShape->get_size());
			return ObjectInstance(returnShape, destination.get_memory(), &m_collector);
		}

		ObjectInstance copy = m_collector.allocate_instance(returnShape);
		std::memcpy(copy.get_memory(), result.get_memory(), returnShape->get_size());
		result = copy;
	}

	return result;
}

ObjectInstance VirtualMachine::invoke_native(MethodSymbol* method, std::span<const ObjectInstance> arguments, ObjectInstance destination)
{
	FuncHandler callback = reinterpret_cast<FuncHandler>(method->get_function_pointer());
	return invoke_native_callback(callback, method, arguments, destination);
}

ObjectInstance VirtualMachine::invoke_method(MethodSymbol* method, std::span<const ObjectInstance> arguments, const FrameLayout* layout, std::uint32_t interfaceSlot)
{
	if (method->get_is_virtual())
		return invoke_virtual(method, arguments, interfaceSlot);

	if (method->get_is_async() && method->get_calling_convention() == CallingConvention::Managed)
		return invoke_async_method(method, arguments, layout);

	CallingConvention convention = method->get_calling_convention();
	switch (convention)
	{
		case CallingConvention::Managed:
			return invoke_managed(method, arguments, layout);
			
		case CallingConvention::NativeSync:
			return invoke_native(method, arguments);

		case CallingConvention::NativeAsync:
			return invoke_native_async(method, arguments);

		default:
			break;
	}

	throw std::runtime_error(("Method calling convention was 'None': " + std::string(method->get_name().begin(), method->get_name().end())).c_str());
}

ObjectInstance VirtualMachine::invoke_virtual(MethodSymbol* interfaceMethod, std::span<const ObjectInstance> arguments, std::uint32_t interfaceSlot)
{
	if (arguments.empty())
	{
		raise_runtime_exception(gmt::wconcat(L"virtual member '", interfaceMethod->get_name(), L"' was invoked without a receiver"));
		return ObjectInstance::null();
	}

	// callers that hold an instruction stream carry the slot as an operand;
	// native callers only have the member symbol, so the slot comes from the
	// table the emitter encoded it from
	if (interfaceSlot == DirectCallSlot)
	{
		std::optional<std::uint32_t> slot = m_pragmatic.get_interface_slot(interfaceMethod);
		if (!slot.has_value())
		{
			raise_runtime_exception(gmt::wconcat(L"virtual member '", interfaceMethod->get_name(), L"' has no vtable slot"));
			return ObjectInstance::null();
		}

		interfaceSlot = *slot;
	}

	ObjectInstance receiver;
	MethodSymbol* implementation = resolve_interface_target(arguments, interfaceMethod, interfaceSlot, receiver);
	if (implementation == nullptr)
		return ObjectInstance::null();

	if (receiver.get_shape() == arguments.front().get_shape())
		return invoke_method(implementation, arguments);

	gmt::small_vector<ObjectInstance, 8> swapped;
	swapped.push_back(receiver);
	for (std::size_t i = 1; i < arguments.size(); ++i)
		swapped.push_back(arguments[i]);

	return invoke_method(implementation, swapped.span());
}

MethodSymbol* VirtualMachine::resolve_interface_target(std::span<const ObjectInstance> arguments, MethodSymbol* interfaceMethod, std::uint32_t interfaceSlot, ObjectInstance& outReceiver)
{
	ObjectInstance receiver = arguments.front();
	if (receiver == nullptr)
	{
		raise_runtime_exception(L"NullReferenceException");
		return nullptr;
	}

	// the eval entry carries the static interface shape; the concrete type and
	// its vtable come from the object's own header, which frame-resident objects
	// carry just like heap objects do
	const TypeShape* receiverShape = receiver.get_shape();
	if (receiver.get_memory() != nullptr)
		receiverShape = header_of(receiver.get_memory())->shape;

	// the invoked implementation sees the receiver's concrete shape, not the
	// static interface shape the eval entry was tagged with
	outReceiver = ObjectInstance(receiverShape, receiver.get_memory(), receiver.get_collector());

	MethodSymbol* implementation = receiverShape->get_vtable_entry(interfaceSlot);
	if (implementation != nullptr)
		return implementation;

	// a miss is a compiler bug, not a dispatch failure
	raise_runtime_exception(gmt::wconcat(L"interface method '", interfaceMethod->get_name(), L"' has no vtable entry"));
	return nullptr;
}

const TypeShape* VirtualMachine::return_shape_of(MethodSymbol* method)
{
	if (method == nullptr || is_void_method(method))
		return nullptr;

	StructSymbol* declaredReturn = method->get_return_type();
	if (declaredReturn == nullptr || m_model.contains_type_parameter(declaredReturn))
		return nullptr;

	// a sealed layout caches the shape; an open one resolves it and keeps the answer
	FrameLayout* layout = m_pragmatic.find_frame_layout(method);
	if (layout != nullptr && layout->has_return_shape())
		return layout->get_return_shape();

	const TypeShape* returnShape = resolve_shape(declaredReturn);
	if (layout != nullptr)
		layout->set_return_shape(returnShape);

	return returnShape;
}

ObjectInstance VirtualMachine::invoke_method_into(MethodSymbol* method, std::span<const ObjectInstance> arguments, std::byte* destination, std::size_t destinationBytes)
{
	if (destination == nullptr || destinationBytes == 0)
		return invoke_method(method, arguments);

	if (method->get_is_virtual())
	{
		// dispatch before deciding anything else: an interface member has no body of its
		// own, so the shape that lands in the caller's storage is the implementation's.
		// The native caller only has the member symbol, so the slot comes from the table
		// the emitter encoded it from.
		if (arguments.empty())
		{
			raise_runtime_exception(gmt::wconcat(L"virtual member '", method->get_name(), L"' was invoked without a receiver"));
			return ObjectInstance::null();
		}

		std::optional<std::uint32_t> slot = m_pragmatic.get_interface_slot(method);
		if (!slot.has_value())
		{
			raise_runtime_exception(gmt::wconcat(L"virtual member '", method->get_name(), L"' has no vtable slot"));
			return ObjectInstance::null();
		}

		ObjectInstance receiver;
		MethodSymbol* implementation = resolve_interface_target(arguments, method, *slot, receiver);
		if (implementation == nullptr)
			return ObjectInstance::null();

		if (receiver.get_shape() == arguments.front().get_shape())
			return invoke_method_into(implementation, arguments, destination, destinationBytes);

		gmt::small_vector<ObjectInstance, 8> swapped;
		swapped.push_back(receiver);
		for (std::size_t i = 1; i < arguments.size(); ++i)
			swapped.push_back(arguments[i]);

		return invoke_method_into(implementation, swapped.span(), destination, destinationBytes);
	}

	if (method->get_is_async())
		return invoke_method(method, arguments);

	const TypeShape* returnShape = return_shape_of(method);
	// A value result is written with one bounded memcpy, so caller storage works. A
	// reference result may be materialised by a copying return, which writes the whole
	// object body and needs storage sized for the object. A shape that carries slots
	// would leave its children reachable only from storage the collector never scans,
	// so the raw form takes leaf shapes only.
	if (returnShape == nullptr || returnShape->is_reference())
		return invoke_method(method, arguments);

	if (returnShape->get_size() > destinationBytes || returnShape->get_slot_count() != 0)
		return invoke_method(method, arguments);

	return invoke_into(method, arguments, destination, nullptr);
}

ObjectInstance VirtualMachine::invoke_method_into(MethodSymbol* method, std::span<const ObjectInstance> arguments, ObjectInstance destination)
{
	if (destination == nullptr || destination.get_memory() == nullptr)
		return invoke_method(method, arguments);

	const TypeShape* destinationShape = destination.get_shape();
	if (destinationShape == nullptr)
		return invoke_method(method, arguments);

	return invoke_method_into(method, arguments, destination.get_memory(), destinationShape->get_size());
}

ObjectInstance VirtualMachine::try_invoke_method_into(MethodSymbol* method, std::span<const ObjectInstance> arguments, ObjectInstance destination, ObjectInstance& outException)
{
	ObjectInstance capture = ObjectInstance::null();
	ObjectInstance* previousCapture = m_exceptionCapture;
	m_exceptionCapture = &capture;

	ObjectInstance result = invoke_method_into(method, arguments, destination);

	m_exceptionCapture = previousCapture;
	if (capture != nullptr)
	{
		outException = capture;
		return ObjectInstance::null();
	}

	outException = ObjectInstance::null();
	return result;
}

ObjectInstance VirtualMachine::try_invoke_method_into(MethodSymbol* method, std::span<const ObjectInstance> arguments, std::byte* destination, std::size_t destinationBytes, ObjectInstance& outException)
{
	ObjectInstance capture = ObjectInstance::null();
	ObjectInstance* previousCapture = m_exceptionCapture;
	m_exceptionCapture = &capture;

	ObjectInstance result = invoke_method_into(method, arguments, destination, destinationBytes);

	m_exceptionCapture = previousCapture;
	if (capture != nullptr)
	{
		outException = capture;
		return ObjectInstance::null();
	}

	outException = ObjectInstance::null();
	return result;
}

ObjectInstance VirtualMachine::try_invoke_method(MethodSymbol* method, std::span<const ObjectInstance> arguments, ObjectInstance& outException)
{
	ObjectInstance capture = ObjectInstance::null();
	ObjectInstance* previousCapture = m_exceptionCapture;
	m_exceptionCapture = &capture;

	ObjectInstance result = invoke_method(method, arguments);

	m_exceptionCapture = previousCapture;
	if (capture != nullptr)
	{
		outException = capture;
		return ObjectInstance::null();
	}

	outException = ObjectInstance::null();
	return result;
}

bool VirtualMachine::handle_exception_in_frame(CallStackFrame* frame, ByteCodeDecoder& decoder)
{
	gmt::vector<ExceptionHandlerRecord>& handlers = frame->get_exception_handlers();
	if (handlers.empty())
	{
		drain_defers(frame, decoder, frame->get_defer_stack().size());
		return false;
	}

	ExceptionHandlerRecord record = handlers.back();
	handlers.pop_back();

	std::size_t pendingDefers = frame->get_defer_stack().size() - record.deferStackBase;
	drain_defers(frame, decoder, pendingDefers);

	frame->reset_eval_depth(record.evalDepthBase);

	ObjectInstance exception = frame->get_current_exception();
	const TypeShape* shape = exception.get_shape();
	std::byte* pointer = exception.get_memory();
	frame->push_entry(shape, true, &pointer, sizeof(std::byte*));

	decoder.set_cursor(static_cast<std::int64_t>(record.handlerOffset));
	frame->set_interruption(InterruptionReason::None);
	return true;
}

void VirtualMachine::drain_defers(CallStackFrame* frame, ByteCodeDecoder& decoder, std::size_t count)
{
	// the frame may be mid-unwind; clear the flag so defer bodies can run,
	// and restore it afterwards unless a body raised a new exception
	InterruptionReason pending = frame->get_interruption();
	frame->set_interruption(InterruptionReason::None);

	gmt::vector<std::size_t>& defers = frame->get_defer_stack();
	for (std::size_t i = 0; i < count && !defers.empty(); ++i)
	{
		std::size_t target = defers.back();
		defers.pop_back();

		run_defer_body(frame, decoder, target);

		if (frame->get_interruption() == InterruptionReason::ExceptionRaised)
			return;
	}

	if (pending != InterruptionReason::None)
		frame->set_interruption(pending);
}

void VirtualMachine::run_defer_body(CallStackFrame* frame, ByteCodeDecoder& decoder, std::size_t target)
{
	std::size_t resume = decoder.get_cursor();
	decoder.set_cursor(static_cast<std::int64_t>(target));

	while (true)
	{
		if (decoder.is_eof())
			break;

		OpCode opcode = decoder.absorb_opcode();
		if (opcode == OpCode::DEFER_BREAK)
			break;

		process_code(frame, decoder, opcode);

		if (frame->get_interruption() == InterruptionReason::ExceptionRaised)
			break;
	}

	decoder.set_cursor(static_cast<std::int64_t>(resume));
}

void VirtualMachine::run()
{
	MethodSymbol* entryPoint = m_program.get_entry_point();
	if (entryPoint == nullptr)
		throw std::runtime_error("program image has no entry point");

	invoke_method(entryPoint, {});
}

VirtualProgramImage& VirtualMachine::get_program() const
{
	return m_program;
}

SemanticModel& VirtualMachine::get_model() const
{
	return m_model;
}

PragmaticModel& VirtualMachine::get_pragmatic() const
{
	return m_pragmatic;
}

GarbageCollector& VirtualMachine::get_collector()
{
	return m_collector;
}

const PrimitiveShapes& VirtualMachine::get_primitive_shapes() const
{
	return m_primitiveShapes;
}

CallStackFrame* VirtualMachine::get_current_frame() const
{
	return m_currentFrame;
}

bool VirtualMachine::get_has_unhandled_exception() const
{
	return m_hasUnhandledException;
}

ObjectInstance VirtualMachine::get_unhandled_exception() const
{
	return m_unhandledException;
}

gmt::wstring VirtualMachine::get_unhandled_message() const
{
	if (!m_hasUnhandledException)
		return gmt::wstring();

	// VM-raised exceptions are RuntimeException instances: surface their message
	SymbolTable& table = m_model.get_table();
	const TypeShape* shape = m_unhandledException.get_shape();

	bool isRuntimeException = shape != nullptr;
	isRuntimeException = isRuntimeException && shape->get_base_type() == table.get_standard_type(StandardTypes::RuntimeException);

	if (isRuntimeException)
	{
		FieldSymbol* messageField = static_cast<FieldSymbol*>(table.get_standard_type(StandardTypes::RuntimeException_MessageField));

		// get_field returns a view onto the slot storage; dereference the
		// reference payload before reading the string
		ObjectInstance slot = m_unhandledException.get_field(messageField);
		ObjectInstance message = slot.retype(slot.get_shape());
		if (message != nullptr)
			return PrimitiveMath::to_display_string(m_primitiveShapes, message);
	}

	return PrimitiveMath::to_display_string(m_primitiveShapes, m_unhandledException);
}

namespace
{
	void push_instance(CallStackFrame* frame, ObjectInstance instance)
	{
		const TypeShape* shape = instance.get_shape();
		if (shape == nullptr || instance == nullptr)
		{
			std::byte* pointer = nullptr;
			frame->push_entry(shape, true, &pointer, sizeof(std::byte*));
			return;
		}

		if (shape->is_reference())
		{
			std::byte* pointer = instance.get_memory();
			frame->push_entry(shape, true, &pointer, sizeof(std::byte*));
			return;
		}

		frame->push_entry(shape, false, instance.get_memory(), shape->get_size());
	}

	ObjectInstance read_pointer_slot(GarbageCollector& collector, const TypeShape* shape, std::byte* address)
	{
		std::byte* pointer = nullptr;
		std::memcpy(&pointer, address, sizeof(std::byte*));
		return ObjectInstance(shape, pointer, &collector);
	}

	// `counted` says whether the container that owns the slot is heap-resident;
	// frame slots and static storage hold their objects without a count
	void write_pointer_slot(GarbageCollector& collector, const TypeShape* shape, std::byte* address, ObjectInstance value, bool counted)
	{
		if (shape->is_reference() || value == nullptr)
		{
			std::byte* pointer = value.get_memory();
			collector.store_pointer(address, pointer, counted);
			return;
		}

		std::byte* pointer = nullptr;
		std::memcpy(&pointer, address, sizeof(std::byte*));
		if (pointer == nullptr)
		{
			ObjectInstance cell = collector.allocate_instance(shape);
			pointer = cell.get_memory();
			collector.store_pointer(address, pointer, counted);
		}

		std::memcpy(pointer, value.get_memory(), shape->get_size());
	}
}

void VirtualMachine::copy_return_into_destination(CallStackFrame* frame)
{
	// the emitter placed a returned object in the callee's own frame, so the body
	// has to travel into the caller's buffer rather than the address of a frame
	// that is about to be recycled
	ObjectInstance source = frame->pop_entry();
	const TypeShape* shape = frame->get_return_destination().get_shape();
	std::byte* destination = frame->get_return_entry();

	if ((source == nullptr) || (shape == nullptr) || (destination == nullptr)
		|| !shape->is_reference() || source.get_memory() == destination)
	{
		// nothing to move: the plain return protocol takes the value as it is
		push_instance(frame, source);
		return;
	}

	m_collector.copy_payload(destination, source.get_memory(), shape, !header_of(destination)->is_stack_pinned());
	push_instance(frame, ObjectInstance(shape, destination, &m_collector));
}

void VirtualMachine::process_code(CallStackFrame* frame, ByteCodeDecoder& decoder, OpCode opcode)
{
	switch (opcode)
	{
		case OpCode::NOP:
			break;

		case OpCode::HALT:
		{
			frame->set_interruption(InterruptionReason::ValueReturned);
			break;
		}

		case OpCode::POP:
		{
			frame->pop_entry();
			break;
		}

		case OpCode::LOADCONST_NULL:
		{
			std::byte* pointer = nullptr;
			frame->push_entry(nullptr, true, &pointer, sizeof(std::byte*));
			break;
		}

		case OpCode::LOADCONST_BOOLEAN:
		{
			bool value = decoder.absorb_boolean();
			frame->push_entry(m_primitiveShapes.boolean, false, &value, sizeof(bool));
			break;
		}

		case OpCode::LOADCONST_INTEGER8:
		{
			std::int64_t value = decoder.absorb_uint8();
			frame->push_entry(m_primitiveShapes.integer, false, &value, sizeof(std::int64_t));
			break;
		}

		case OpCode::LOADCONST_INTEGER64:
		{
			std::int64_t value = decoder.absorb_int64();
			frame->push_entry(m_primitiveShapes.integer, false, &value, sizeof(std::int64_t));
			break;
		}

		case OpCode::LOADCONST_NATIVE_INTEGER:
		{
			std::intptr_t value = decoder.absorb_int_ptr();
			frame->push_entry(m_primitiveShapes.nint, false, &value, sizeof(std::intptr_t));
			break;
		}

		case OpCode::LOADCONST_RATIONAL64:
		{
			double value = decoder.absorb_float64();
			frame->push_entry(m_primitiveShapes.floatReal, false, &value, sizeof(double));
			break;
		}

		case OpCode::LOADCONST_CHAR:
		{
			wchar_t value = decoder.absorb_char16();
			frame->push_entry(m_primitiveShapes.character, false, &value, sizeof(wchar_t));
			break;
		}

		case OpCode::LOADCONST_STRING:
		{
			const std::uint32_t literalIndex = decoder.absorb_uint32();
			if (literalIndex >= m_program.get_string_literal_count())
				throw std::runtime_error("ByteCodeDecoder: invalid string literal index");

			const VirtualProgramImage::StringLiteral& literal = m_program.get_string_literal(literalIndex);
			const wchar_t* text = reinterpret_cast<const wchar_t*>(m_program.get_data_section().data() + literal.offset);
			push_instance(frame, m_collector.intern_string(std::wstring_view(text, literal.length)));
			break;
		}

		case OpCode::DUP:
		{
			push_instance(frame, frame->peek_entry());
			break;
		}

		case OpCode::STORE_LOCAL:
		case OpCode::STORE_ARG:
		{
			std::uint16_t slot = decoder.absorb_variable_slot();
			frame->set_local(slot, frame->pop_entry());
			break;
		}

		case OpCode::LOAD_LOCAL:
		case OpCode::LOAD_ARG:
		{
			std::uint16_t slot = decoder.absorb_variable_slot();
			frame->push_local(slot);
			break;
		}

		case OpCode::LOAD_SLOT_ADDR:
		{
			std::uint16_t slot = decoder.absorb_variable_slot();
			ObjectInstance address = frame->get_local_address(slot);
			push_instance(frame, address);
			break;
		}

		case OpCode::JUMP:
		{
			decoder.set_cursor(static_cast<std::int64_t>(decoder.absorb_jump()));
			break;
		}

		case OpCode::JUMP_TRUE:
		case OpCode::JUMP_FALSE:
		{
			std::size_t target = decoder.absorb_jump();
			bool condition = frame->pop_entry().as_boolean();

			bool take = opcode == OpCode::JUMP_TRUE ? condition : !condition;
			if (take)
				decoder.set_cursor(static_cast<std::int64_t>(target));

			break;
		}

		case OpCode::JUMP_NULL:
		{
			std::size_t target = decoder.absorb_jump();
			if ((frame->pop_entry() == nullptr))
				decoder.set_cursor(static_cast<std::int64_t>(target));

			break;
		}

		case OpCode::JUMP_TABLE:
		{
			std::uint32_t count = decoder.absorb_uint32();
			gmt::small_vector<std::size_t, 16> targets;
			for (std::uint32_t i = 0; i < count; ++i)
				targets.push_back(decoder.absorb_jump());

			std::int64_t index = frame->pop_entry().as_integer();
			if (index >= 0 && index < static_cast<std::int64_t>(count))
				decoder.set_cursor(static_cast<std::int64_t>(targets[static_cast<std::size_t>(index)]));

			break;
		}

		case OpCode::COPY_RETURN:
		case OpCode::RETURN:
		{
			if (opcode == OpCode::COPY_RETURN)
				copy_return_into_destination(frame);

			if (frame->get_async_state() != nullptr)
			{
				if (frame->get_pending_children() > 0)
				{
					// async frames keep the plain result in their return slot
					// and finalize once every child settles
					if (!is_void_method(frame->get_method()))
					{
						ObjectInstance value = frame->pop_entry();
						frame->complete_return(value);
					}

					frame->set_instruction_pointer(decoder.get_cursor());
					frame->set_suspended_at_return(true);
					frame->set_interruption(InterruptionReason::Awaiting);
					break;
				}
			}
			else
			{
				// non-async callers block on pending children, then surface any
				// fault the caller never observed
				if (frame->get_pending_children() > 0)
					wait_for_children(frame);

				ObjectInstance fault = take_unobserved_fault(frame);
				if (fault != nullptr)
				{
					frame->set_current_exception(fault);
					frame->set_interruption(InterruptionReason::ExceptionRaised);
					break;
				}
			}

			if (!is_void_method(frame->get_method()))
			{
				ObjectInstance value = frame->pop_entry();
				frame->complete_return(value);
			}

			frame->set_interruption(InterruptionReason::ValueReturned);
			break;
		}

		case OpCode::RETURN_PLACED:
		{
			if (frame->get_async_state() != nullptr)
			{
				if (frame->get_pending_children() > 0)
				{
					frame->set_instruction_pointer(decoder.get_cursor());
					frame->set_suspended_at_return(true);
					frame->set_interruption(InterruptionReason::Awaiting);
					break;
				}
			}
			else
			{
				if (frame->get_pending_children() > 0)
					wait_for_children(frame);

				ObjectInstance fault = take_unobserved_fault(frame);
				if (fault != nullptr)
				{
					frame->set_current_exception(fault);
					frame->set_interruption(InterruptionReason::ExceptionRaised);
					break;
				}
			}

			frame->set_interruption(InterruptionReason::ValueReturned);
			break;
		}

		case OpCode::AWAIT:
		{
			execute_await(frame, decoder);
			break;
		}

		case OpCode::THROW:
		{
			throw_value(frame, frame->pop_entry());
			break;
		}

		case OpCode::RETHROW:
		{
			frame->set_interruption(InterruptionReason::ExceptionRaised);
			break;
		}

		case OpCode::MATH_ADDITION:
		case OpCode::MATH_SUBTRACT:
		case OpCode::MATH_MULTIPLY:
		case OpCode::MATH_DIVISION:
		case OpCode::MATH_MODULO:
		case OpCode::MATH_POWER:
		case OpCode::MATH_SHL:
		case OpCode::MATH_SHR:
		case OpCode::MATH_OR:
		case OpCode::MATH_AND:
		{
			ObjectInstance right = frame->pop_entry();
			ObjectInstance left = frame->pop_entry();

			ScalarResult result;
			PrimitiveStatus status = PrimitiveMath::binary_math(opcode, m_primitiveShapes, left, right, result);
			if (status == PrimitiveStatus::DivideByZero)
			{
				raise_runtime_exception(L"DivideByZeroException");
				break;
			}

			if (status == PrimitiveStatus::Overflow)
			{
				raise_runtime_exception(L"OverflowException");
				break;
			}

			if (status == PrimitiveStatus::NotPrimitive)
			{
				bool leftString = left.get_shape() == m_primitiveShapes.string;
				bool rightString = right.get_shape() == m_primitiveShapes.string;

				if (opcode == OpCode::MATH_ADDITION && (leftString || rightString))
				{
					gmt::wstring text = gmt::wconcat(PrimitiveMath::to_display_string(m_primitiveShapes, left), PrimitiveMath::to_display_string(m_primitiveShapes, right));
					ObjectInstance combined = create_string(text);
					push_instance(frame, combined);
					break;
				}

				raise_runtime_exception(L"unsupported operands for arithmetic operation");
				break;
			}

			push_scalar(frame, result);
			break;
		}

		case OpCode::MATH_NEGATIVE:
		{
			ObjectInstance value = frame->pop_entry();

			ScalarResult result;
			PrimitiveStatus status = PrimitiveMath::negate(m_primitiveShapes, value, result);
			if (status == PrimitiveStatus::Overflow)
			{
				raise_runtime_exception(L"OverflowException");
				break;
			}

			if (status != PrimitiveStatus::Success)
			{
				raise_runtime_exception(L"unsupported operand for negation");
				break;
			}

			push_scalar(frame, result);
			break;
		}

		case OpCode::COMPARE_EQUAL:
		case OpCode::COMPARE_NOTEQUAL:
		case OpCode::COMPARE_GREATER:
		case OpCode::COMPARE_GREATER_OR_EQUAL:
		case OpCode::COMPARE_LESS:
		case OpCode::COMPARE_LESS_OR_EQUAL:
		{
			ObjectInstance right = frame->pop_entry();
			ObjectInstance left = frame->pop_entry();

			if (opcode == OpCode::COMPARE_EQUAL || opcode == OpCode::COMPARE_NOTEQUAL)
			{
				bool stringValues = left.get_shape() == m_primitiveShapes.string && right.get_shape() == m_primitiveShapes.string;
				bool referenceValues = !stringValues && ((left.get_shape() != nullptr && left.get_shape()->is_reference())
					|| (right.get_shape() != nullptr && right.get_shape()->is_reference()));
				if (left == nullptr || right == nullptr || referenceValues)
				{
					bool equal = left == nullptr || right == nullptr
						? (left == nullptr) == (right == nullptr)
						: left.get_memory() == right.get_memory();
					if (opcode == OpCode::COMPARE_NOTEQUAL)
						equal = !equal;
					frame->push_entry(m_primitiveShapes.boolean, false, &equal, sizeof(bool));
					break;
				}
			}

			ScalarResult result;
			PrimitiveStatus status = PrimitiveMath::compare(opcode, m_primitiveShapes, left, right, result);
			if (status != PrimitiveStatus::Success)
			{
				raise_runtime_exception(L"unsupported operands for comparison");
				break;
			}

			push_scalar(frame, result);
			break;
		}

		case OpCode::LOGICAL_NOT:
		{
			bool value = frame->pop_entry().as_boolean();
			bool outcome = !value;
			frame->push_entry(m_primitiveShapes.boolean, false, &outcome, sizeof(bool));
			break;
		}

		case OpCode::LOGICAL_OR:
		{
			bool right = frame->pop_entry().as_boolean();
			bool left = frame->pop_entry().as_boolean();
			bool outcome = left || right;
			frame->push_entry(m_primitiveShapes.boolean, false, &outcome, sizeof(bool));
			break;
		}

		case OpCode::LOGICAL_AND:
		{
			bool right = frame->pop_entry().as_boolean();
			bool left = frame->pop_entry().as_boolean();
			bool outcome = left && right;
			frame->push_entry(m_primitiveShapes.boolean, false, &outcome, sizeof(bool));
			break;
		}

		case OpCode::ALLOC_HEAP:
		{
			StructSymbol* type = decoder.absorb_type_symbol();
			const TypeShape* shape = resolve_shape(type);
			ObjectInstance instance = m_collector.allocate_instance(shape);
			push_instance(frame, instance);
			break;
		}

		case OpCode::IS_NOT_NULL:
		{
			ObjectInstance value = frame->pop_entry();
			bool hasValue = value != nullptr;
			frame->push_entry(m_primitiveShapes.boolean, false, &hasValue, sizeof(bool));
			break;
		}

		case OpCode::ASSERT_NONNULL:
		{
			ObjectInstance value = frame->pop_entry();
			if (value == nullptr)
			{
				raise_runtime_exception(L"InvalidOperationException: nullable value is null");
				break;
			}

			push_instance(frame, value);
			break;
		}

		case OpCode::LOADFIELD:
		{
			std::uint32_t slot = decoder.absorb_field_slot();
			ObjectInstance instance = frame->pop_entry();

			if (instance == nullptr)
			{
				raise_runtime_exception(L"NullReferenceException");
				break;
			}

			push_instance(frame, instance.get_field(slot));
			break;
		}

		case OpCode::STOREFIELD:
		case OpCode::SET_FIELD_SCALAR:
		case OpCode::INIT_FIELD_PTR:
		case OpCode::SET_FIELD_NULL:
		case OpCode::SET_FIELD_PTR:
		{
			std::uint32_t slot = decoder.absorb_field_slot();
			ObjectInstance value = frame->pop_entry();
			ObjectInstance instance = frame->pop_entry();

			if (instance == nullptr)
			{
				raise_runtime_exception(L"NullReferenceException");
				break;
			}

			switch (opcode)
			{
				case OpCode::SET_FIELD_SCALAR:
					instance.set_scalar_field(slot, value);
					break;

				case OpCode::INIT_FIELD_PTR:
					instance.init_reference_field(slot, value);
					break;

				case OpCode::SET_FIELD_NULL:
					instance.set_field(slot, ObjectInstance::null());
					break;

				default:
					instance.set_field(slot, value);
					break;
			}

			break;
		}

		case OpCode::NEWARRAY:
		{
			ArrayTypeSymbol* arrayType = decoder.absorb_array_symbol();
			const TypeShape* arrayShape = resolve_shape(arrayType);
			const TypeShape* elementShape = resolve_shape(arrayType->get_underlaying_type());

			std::int64_t count = static_cast<std::int64_t>(arrayType->get_length());
			ObjectInstance instance = m_collector.allocate_array(arrayShape, elementShape, count);

			std::byte* elements = instance.get_memory() + sizeof(std::int64_t);
			const bool countedElements = GarbageCollector::counts_field_references(instance.get_memory());

			for (std::int64_t i = count - 1; i >= 0; --i)
			{
				ObjectInstance element = frame->pop_entry();
				std::byte* target = elements + static_cast<std::size_t>(i) * sizeof(void*);
				write_pointer_slot(m_collector, elementShape, target, element, countedElements);
			}

			push_instance(frame, instance);
			break;
		}

		case OpCode::NEWARRAY_DYNAMIC:
		{
			ArrayTypeSymbol* arrayType = decoder.absorb_array_symbol();
			const TypeShape* arrayShape = resolve_shape(arrayType);
			const TypeShape* elementShape = resolve_shape(arrayType->get_underlaying_type());

			std::int64_t count = frame->pop_entry().as_integer();
			ObjectInstance instance = m_collector.allocate_array(arrayShape, elementShape, count);
			push_instance(frame, instance);
			break;
		}

		case OpCode::LOADARRAYELEMENT:
		{
			std::int64_t index = frame->pop_entry().as_integer();
			ObjectInstance instance = frame->pop_entry();

			if (instance == nullptr)
			{
				raise_runtime_exception(L"NullReferenceException");
				break;
			}

			std::int64_t length = instance.as_length();
			if (index < 0 || index >= length)
			{
				raise_runtime_exception(L"IndexOutOfRangeException");
				break;
			}

			// the array's own shape already carries its element shape, so an
			// element access costs no shape-cache probe
			const TypeShape* elementShape = instance.get_shape()->get_element_shape();
			if (elementShape == nullptr)
			{
				raise_runtime_exception(L"InvalidOperationException: array value carries no element shape");
				break;
			}

			std::byte* elementAddress = instance.get_memory() + sizeof(std::int64_t) + static_cast<std::size_t>(index) * sizeof(void*);
			push_instance(frame, read_pointer_slot(m_collector, elementShape, elementAddress));
			break;
		}

		case OpCode::STOREARRAYELEMENT:
		{
			ObjectInstance value = frame->pop_entry();
			std::int64_t index = frame->pop_entry().as_integer();
			ObjectInstance instance = frame->pop_entry();

			if (instance == nullptr)
			{
				raise_runtime_exception(L"NullReferenceException");
				break;
			}

			std::int64_t length = instance.as_length();
			if (index < 0 || index >= length)
			{
				raise_runtime_exception(L"IndexOutOfRangeException");
				break;
			}

			const TypeShape* elementShape = instance.get_shape()->get_element_shape();
			if (elementShape == nullptr)
			{
				raise_runtime_exception(L"InvalidOperationException: array value carries no element shape");
				break;
			}

			std::byte* elementAddress = instance.get_memory() + sizeof(std::int64_t) + static_cast<std::size_t>(index) * sizeof(void*);
			write_pointer_slot(m_collector, elementShape, elementAddress, value, GarbageCollector::counts_field_references(instance.get_memory()));
			break;
		}

		case OpCode::ARRAYLENGTH:
		{
			ObjectInstance instance = frame->pop_entry();
			if (instance == nullptr)
			{
				raise_runtime_exception(L"NullReferenceException");
				break;
			}

			std::int64_t length = instance.as_length();
			frame->push_entry(m_primitiveShapes.integer, false, &length, sizeof(std::int64_t));
			break;
		}

		case OpCode::CREATERANGE:
		{
			StructSymbol* rangeType = decoder.absorb_type_symbol();
			const TypeShape* rangeShape = resolve_shape(rangeType);

			bool inclusive = frame->pop_entry().as_boolean();
			std::int64_t upper = frame->pop_entry().as_integer();
			std::int64_t lower = frame->pop_entry().as_integer();

			SymbolTable& table = m_model.get_table();
			FieldSymbol* fromField = static_cast<FieldSymbol*>(table.get_standard_type(StandardTypes::RangeEnumerable_FromField));
			FieldSymbol* toField = static_cast<FieldSymbol*>(table.get_standard_type(StandardTypes::RangeEnumerable_ToField));
			FieldSymbol* currentField = static_cast<FieldSymbol*>(table.get_standard_type(StandardTypes::RangeEnumerable_CurrentField));

			ObjectInstance instance = m_collector.allocate_instance(rangeShape);
			instance.get_field(fromField).write_integer(lower);
			instance.get_field(toField).write_integer(upper + (inclusive ? 1 : 0));
			instance.get_field(currentField).write_integer(lower - 1);

			push_instance(frame, instance);
			break;
		}

		case OpCode::LOADSTATICFIELD:
		{
			FieldSymbol* field = decoder.absorb_field_symbol();
			ObjectInstance storage = m_collector.get_static_storage(field);

			const TypeShape* shape = storage.get_shape();
			push_instance(frame, read_pointer_slot(m_collector, shape, storage.get_memory()));
			break;
		}

		case OpCode::STORESTATICFIELD:
		{
			FieldSymbol* field = decoder.absorb_field_symbol();
			ObjectInstance value = frame->pop_entry();
			ObjectInstance storage = m_collector.get_static_storage(field);

			const TypeShape* shape = storage.get_shape();
			write_pointer_slot(m_collector, shape, storage.get_memory(), value, false);
			break;
		}

		case OpCode::LOADENUMFIELD:
		{
			FieldSymbol* field = decoder.absorb_field_symbol();
			const TypeShape* shape = resolve_shape(field->get_return_type());

			std::int64_t value = field->get_enum_value();
			frame->push_entry(shape, false, &value, sizeof(std::int64_t));
			break;
		}

		case OpCode::CALLMETHODSYMBOL:
		{
			MethodSymbol* method = decoder.absorb_method_symbol();
			std::uint32_t interfaceSlot = decoder.absorb_uint32();
			std::uint16_t returnSlot = decoder.absorb_uint16();

			std::size_t argumentCount;
			FrameLayout* layout = m_pragmatic.find_frame_layout(method);
			if (layout != nullptr)
				argumentCount = layout->get_argument_count();
			else
				argumentCount = native_argument_count(method);

			gmt::small_vector<ObjectInstance, 8> arguments;
			for (std::size_t i = 0; i < argumentCount; ++i)
				arguments.push_back(frame->pop_entry());

			std::span<const ObjectInstance> span = arguments.span();

			MethodSymbol* target = method;
			if (interfaceSlot != DirectCallSlot)
			{
				ObjectInstance receiver;
				target = resolve_interface_target(span, method, interfaceSlot, receiver);
				if (target == nullptr)
					break;

				arguments[0] = receiver;
				layout = m_pragmatic.find_frame_layout(target);
			}

			bool hasResult = method->get_is_async() || !is_void_method(method);
			ObjectInstance destination = hasResult ? frame->ensure_local_storage(returnSlot) : ObjectInstance::null();
			if (destination != nullptr)
				m_collector.pin(destination);

			ObjectInstance result = method->get_is_async()
				? invoke_method(target, span, layout, interfaceSlot)
				: invoke_into(target, span, destination.get_memory(), layout);

			if (destination != nullptr)
				m_collector.unpin(1);

			if (frame->get_interruption() == InterruptionReason::ExceptionRaised)
				break;

			if (hasResult)
			{
				frame->set_local(returnSlot, result);
				frame->push_local(returnSlot);
			}

			break;
		}

		case OpCode::CALL_METHOD_INTO:
		{
			MethodSymbol* method = decoder.absorb_method_symbol();
			std::uint16_t slot = decoder.absorb_uint16();

			std::size_t argumentCount;
			FrameLayout* layout = m_pragmatic.find_frame_layout(method);
			if (layout != nullptr)
				argumentCount = layout->get_argument_count();
			else
				argumentCount = native_argument_count(method);

			gmt::small_vector<ObjectInstance, 8> arguments;
			for (std::size_t i = 0; i < argumentCount; ++i)
				arguments.push_back(frame->pop_entry());

			std::span<const ObjectInstance> span = arguments.span();
			ObjectInstance destination = slot == ReturnSlotSentinel
				? frame->get_return_destination()
				: frame->ensure_local_storage(slot);

			if (destination != nullptr)
				m_collector.pin(destination);
			ObjectInstance result = invoke_into(method, span, destination.get_memory(), layout);
			if (destination != nullptr)
				m_collector.unpin(1);

			if (slot == ReturnSlotSentinel)
				frame->set_return_result(result);
			else
				frame->set_local(slot, result);
			break;
		}


		case OpCode::NEWDELEGATE:
		{
			DelegateTypeSymbol* delegateType = decoder.absorb_delegate_type_symbol();
			MethodSymbol* method = decoder.absorb_method_symbol();

			const TypeShape* shape = resolve_shape(delegateType);
			ObjectInstance instance = m_collector.allocate_instance(shape, sizeof(void*) * 2);

			MethodSymbol* target = method;
			std::memcpy(instance.get_memory(), &target, sizeof(void*));

			std::byte* display = nullptr;
			std::memcpy(instance.get_memory() + sizeof(void*), &display, sizeof(void*));

			push_instance(frame, instance);
			break;
		}

		case OpCode::CALLDELEGATE:
		{
			DelegateTypeSymbol* delegateType = decoder.absorb_delegate_type_symbol();
			ObjectInstance delegate = frame->pop_entry();

			if (delegate == nullptr)
			{
				raise_runtime_exception(L"NullReferenceException");
				break;
			}

			// a delegate value is a capture box instance: its single method is
			// the lambda body, invoked with the box itself as the receiver.
			// the eval entry may carry the slot's delegate type, so the true
			// box type comes from the object's own header, which a frame-resident
			// box keeps exactly like a heap one
			const TypeShape* boxShape = delegate.get_concrete_shape();
			if (boxShape == nullptr)
			{
				raise_runtime_exception(L"delegate target is not callable");
				break;
			}

			StructSymbol* boxType = boxShape->get_base_type();
			if ((boxType == nullptr) || boxType->methods.empty())
			{
				raise_runtime_exception(L"delegate target is not callable");
				break;
			}

			MethodSymbol* target = boxType->methods.front();
			std::size_t parameterCount = delegateType->get_parameters().size();

			gmt::small_vector<ObjectInstance, 8> arguments;
			arguments.push_back(delegate);
			for (std::size_t i = 0; i < parameterCount; ++i)
				arguments.push_back(frame->pop_entry());

			std::span<const ObjectInstance> span = arguments.span();

			ObjectInstance result = invoke_method(target, span);
			if (frame->get_interruption() == InterruptionReason::ExceptionRaised)
				break;

			StructSymbol* returnType = delegateType->get_return_type();
			if (returnType != nullptr && returnType != m_model.get_table().get_void_primitive())
				push_instance(frame, result);

			break;
		}

		case OpCode::ISINSTANCE:
		{
			StructSymbol* type = decoder.absorb_type_symbol();
			ObjectInstance instance = frame->pop_entry();

			bool outcome = instance != nullptr && is_instance_of(instance.get_shape(), type);
			frame->push_entry(m_primitiveShapes.boolean, false, &outcome, sizeof(bool));
			break;
		}

		case OpCode::CAST_AS:
		{
			StructSymbol* type = decoder.absorb_type_symbol();
			ObjectInstance instance = frame->pop_entry();

			if (instance != nullptr && is_instance_of(instance.get_shape(), type))
			{
				push_instance(frame, instance);
				break;
			}

			std::byte* pointer = nullptr;
			frame->push_entry(nullptr, true, &pointer, sizeof(std::byte*));
			break;
		}

		case OpCode::CAST:
		{
			StructSymbol* type = decoder.absorb_type_symbol();
			ObjectInstance instance = frame->pop_entry();

			if ((instance == nullptr) || is_instance_of(instance.get_shape(), type))
			{
				push_instance(frame, instance);
				break;
			}

			raise_runtime_exception(L"InvalidCastException");
			break;
		}

		case OpCode::CASTPRIMITIVE:
		{
			StructSymbol* type = decoder.absorb_type_symbol();
			ObjectInstance value = frame->pop_entry();

			const TypeShape* targetShape = resolve_shape(type);
			if (value.get_shape() == targetShape)
			{
				push_instance(frame, value);
				break;
			}

			ScalarResult result;
			PrimitiveStatus status = PrimitiveMath::convert(m_primitiveShapes, value, type, targetShape, result);
			if (status != PrimitiveStatus::Success)
			{
				raise_runtime_exception(L"InvalidCastException");
				break;
			}

			push_scalar(frame, result);
			break;
		}

		case OpCode::ENTER_TRY:
		{
			std::size_t handlerOffset = decoder.absorb_jump();

			ExceptionHandlerRecord record;
			record.handlerOffset = handlerOffset;
			record.deferStackBase = frame->get_defer_stack().size();
			record.evalDepthBase = frame->get_eval_depth();
			frame->get_exception_handlers().push_back(record);
			break;
		}

		case OpCode::LEAVE_TRY:
		{
			frame->get_exception_handlers().pop_back();
			break;
		}

		case OpCode::END_CATCH:
		{
			frame->set_current_exception(ObjectInstance::null());
			break;
		}

		case OpCode::LOAD_CURRENT_EXCEPTION:
		{
			push_instance(frame, frame->get_current_exception());
			break;
		}

		case OpCode::STORE_CURRENT_EXCEPTION:
		{
			frame->set_current_exception(frame->pop_entry());
			break;
		}

		case OpCode::DEFER:
		{
			std::size_t target = decoder.absorb_jump();
			frame->get_defer_stack().push_back(target);
			break;
		}

		case OpCode::DEFER_DRAIN:
		{
			std::size_t count = decoder.absorb_jump();
			drain_defers(frame, decoder, count);
			break;
		}

		case OpCode::DEFER_BREAK:
		{
			throw std::runtime_error("DEFER_BREAK reached outside of a defer drain");
		}

		default:
		{
			throw std::runtime_error(gmt::wide_to_utf8(gmt::wconcat(L"unsupported opcode ", std::to_wstring(static_cast<std::uint16_t>(opcode)))).c_str());
		}
	}
}
