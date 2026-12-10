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

namespace
{
	// the collector retains a doomed instance and hands it over after the sweep
	void run_finalizer(void* context, std::byte* payload)
	{
		VirtualMachine& vm = *static_cast<VirtualMachine*>(context);
		const TypeShape* shape = GarbageCollector::get_header(payload)->shape;
		vm.finalize_instance(ObjectInstance(shape, payload, &vm.get_collector()));
	}
}

VirtualMachine::VirtualMachine(VirtualProgramImage& program, SemanticModel& model, PragmaticModel& pragmatic)
	: m_program(program)
	, m_model(model)
	, m_pragmatic(pragmatic)
	, m_collector(model, pragmatic)
{
	SymbolTable& table = m_model.get_table();
	m_collector.set_finalizer_runner(&run_finalizer, this);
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

const TypeShape* VirtualMachine::resolve_static_shape(CallStackFrame* frame, FieldSymbol* field, bool& outIsNullable)
{
	outIsNullable = false;
	if ((field == nullptr) || (field->get_return_type() == nullptr))
		return nullptr;

	StructSymbol* declared = field->get_return_type();
	if (!m_model.contains_type_parameter(declared))
	{
		outIsNullable = declared->get_kind() == SyntaxKind::NullableType;
		return resolve_shape(declared);
	}

	// the field names a parameter of the type that declares it. The instantiation this
	// frame belongs to carries that type's arguments in declaration order, so the shape
	// is a property of the running instantiation, not of the emission context.
	MethodSymbol* method = (frame != nullptr) ? frame->get_method() : nullptr;
	if ((method == nullptr) || !method->get_is_generic_instantiation())
		return nullptr;

	const gmt::vector<StructSymbol*>& arguments = static_cast<GenericMethodSymbol*>(method)->get_type_arguments();
	if (arguments.empty())
		return nullptr;

	declared = m_model.substitute_type(declared, std::span<StructSymbol* const>(arguments.data(), arguments.size()));
	if (m_model.contains_type_parameter(declared))
		return nullptr;

	outIsNullable = declared->get_kind() == SyntaxKind::NullableType;
	return resolve_shape(declared);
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

		// a native frame is engine code, not a script frame
		const CallingConvention convention = method->get_calling_convention();
		if (convention == CallingConvention::NativeSync || convention == CallingConvention::NativeAsync)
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
		try_invoke(setter, std::span<const ObjectInstance>(arguments, 2), ignored);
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

void VirtualMachine::release_interactive_locals()
{
	for (const ObjectInstance& value : m_interactiveLocals)
		m_collector.remove_root(value);

	m_interactiveLocals.clear();
}

void VirtualMachine::copy_interactive_payload(ObjectInstance destination, ObjectInstance source, const TypeShape* shape)
{
	if (destination == nullptr || source == nullptr || shape == nullptr)
		return;

	if (shape->is_native_layout() || shape->get_slot_count() == 0)
	{
		std::memcpy(destination.get_memory(), source.get_memory(), shape->get_size());
		return;
	}

	for (std::uint32_t i = 0; i < shape->get_slot_count(); ++i)
	{
		const TypeShape::SlotInfo& slot = shape->get_slot(i);
		if (slot.fieldShape == nullptr)
			continue;

		ObjectInstance field = source.get_field(i);
		if (slot.fieldShape->is_reference() && !slot.isNullable)
		{
			// a field may point at frame storage too, so it goes through the same
			// rule: a heap target is shared, a frame-resident one is copied
			destination.set_field(i, snapshot_interactive_value(field));
			continue;
		}

		if (field == nullptr)
		{
			if (slot.isNullable)
				destination.set_field(i, ObjectInstance::null());

			continue;
		}

		if (slot.isNullable)
		{
			ObjectInstance copy = m_collector.allocate_instance(slot.fieldShape);
			copy_interactive_payload(copy, field, slot.fieldShape);
			destination.set_field(i, copy);
			continue;
		}

		copy_interactive_payload(destination.get_field(i), field, slot.fieldShape);
	}
}

ObjectInstance VirtualMachine::snapshot_interactive_value(ObjectInstance value)
{
	if (value == nullptr)
		return ObjectInstance::null();

	const TypeShape* shape = value.get_concrete_shape();
	if (shape == nullptr)
		return ObjectInstance::null();

	// a heap object already outlives the frame; only a frame-resident one has to be
	// copied out before the frame is recycled
	if (shape->is_reference())
	{
		ObjectHeader* header = GarbageCollector::get_header(value.get_memory());
		if (header != nullptr && !header->is_stack_pinned())
			return value;

		if (shape->is_array())
		{
			const TypeShape* elementShape = shape->get_element_shape();
			const std::int64_t length = value.array_length();
			ObjectInstance copy = m_collector.allocate_array(shape, elementShape, length);

			if (elementShape != nullptr)
				for (std::int64_t i = 0; i < length; ++i)
					copy.set_array_element(i, value.array_element(i, elementShape), elementShape);

			return copy;
		}

		if (shape->get_value_kind() == TypeShape::ValueKind::String)
			return m_collector.allocate_string(value.as_string());
	}

	// a value lives in the frame's locals or eval region, which the next pop invalidates
	ObjectInstance cell = m_collector.allocate_instance(shape);
	copy_interactive_payload(cell, value, shape);
	return cell;
}

void VirtualMachine::capture_interactive_locals(CallStackFrame* frame)
{
	release_interactive_locals();
	if (frame == nullptr)
		return;

	const std::uint16_t count = frame->get_local_count();
	m_interactiveLocals.reserve(count);

	for (std::uint16_t slot = 0; slot < count; ++slot)
	{
		ObjectInstance value = frame->get_local(slot);
		if (value == nullptr || value.get_shape() == nullptr)
		{
			m_interactiveLocals.push_back(ObjectInstance::null());
			continue;
		}

		// a value slot and a frame-resident reference would point into the frame that is
		// about to be recycled, so they travel as copies; a heap object just gets a root
		ObjectInstance snapshot = snapshot_interactive_value(value);
		if (snapshot != nullptr)
			m_collector.add_root(snapshot);

		m_interactiveLocals.push_back(snapshot);
	}
}

void VirtualMachine::restore_interactive_locals(CallStackFrame* frame)
{
	if (frame == nullptr)
	{
		release_interactive_locals();
		return;
	}

	const std::size_t count = frame->get_local_count();
	const std::size_t limit = m_interactiveLocals.size() < count ? m_interactiveLocals.size() : count;

	for (std::size_t slot = 0; slot < limit; ++slot)
	{
		ObjectInstance value = m_interactiveLocals[slot];
		if (value != nullptr)
			frame->set_local(static_cast<std::uint16_t>(slot), value);
	}

	// the frame holds everything now, so the roots that carried the values here can go
	release_interactive_locals();
}

void VirtualMachine::release_previous_interactive_state()
{
	if (m_hasUnhandledException && m_unhandledException != nullptr)
		m_collector.remove_root(m_unhandledException);

	m_hasUnhandledException = false;
	m_unhandledException = ObjectInstance::null();

	if (m_interactiveResult != nullptr)
		m_collector.remove_root(m_interactiveResult);

	m_interactiveResult = ObjectInstance::null();
}

ObjectInstance VirtualMachine::run_interactive(MethodSymbol* method, std::size_t offset)
{
	if (method != m_interactiveMethod)
	{
		release_interactive_locals();
		m_interactiveMethod = method;
	}

	const FrameLayout* layout = m_pragmatic.find_frame_layout(method);
	CallStackFrame* frame = push_frame(method, layout);

	// restore before dropping the previous round's roots: a restored reference has to be
	// reachable from the frame before the only root that kept it goes away
	restore_interactive_locals(frame);
	release_previous_interactive_state();

	frame->set_instruction_pointer(offset);
	execute_frame(frame);

	const bool raised = frame->get_interruption() == InterruptionReason::ExceptionRaised;
	ObjectInstance exception = frame->get_current_exception();

	ObjectInstance value = ObjectInstance::null();
	if (!raised && frame->get_eval_depth() > 0)
	{
		value = snapshot_interactive_value(frame->peek_entry());
		if (value != nullptr)
			m_collector.add_root(value);
	}

	capture_interactive_locals(frame);
	pop_frame();

	if (raised)
	{
		m_hasUnhandledException = true;
		m_unhandledException = exception;
		m_collector.add_root(exception);
		return ObjectInstance::null();
	}

	m_interactiveResult = value;
	return value;
}

void VirtualMachine::finalize_instance(ObjectInstance instance)
{
	if (instance == nullptr)
		return;

	ObjectHeader* header = header_of(instance.get_memory());
	if (header->is_finalized())
		return;

	const TypeShape* shape = header->shape;
	MethodSymbol* dropMethod = shape != nullptr ? shape->get_drop_method() : nullptr;
	if (dropMethod == nullptr)
		return;

	// the mark goes first: a drop that raises, or that is re-entered, cannot run twice
	header->set_finalized();

	m_collector.pin(instance);
	const ObjectInstance arguments[1] = { instance };
	ObjectInstance ignored = ObjectInstance::null();
	try_invoke(dropMethod, std::span<const ObjectInstance>(arguments, 1), ignored);
	m_collector.unpin(1);
}

ObjectInstance VirtualMachine::invoke(MethodSymbol* method, std::span<const ObjectInstance> arguments, std::byte* destination, std::size_t destinationBytes, const FrameLayout* layout, std::uint32_t interfaceSlot)
{
	if (method->get_is_virtual())
		return invoke_virtual(method, arguments, interfaceSlot, destination, destinationBytes);

	const CallingConvention convention = method->get_calling_convention();
	if (method->get_is_async() && convention == CallingConvention::Managed)
		return invoke_async_method(method, arguments, layout);

	switch (convention)
	{
		case CallingConvention::Managed:
			return invoke_managed(method, arguments, destination, destinationBytes, layout);

		case CallingConvention::NativeSync:
			return invoke_native(method, arguments, destination, destinationBytes);

		case CallingConvention::NativeAsync:
			return invoke_native_async(method, arguments, destination, destinationBytes);

		default:
			break;
	}

	throw std::runtime_error(("Method calling convention was 'None': " + std::string(method->get_name().begin(), method->get_name().end())).c_str());
}

ObjectInstance VirtualMachine::try_invoke(MethodSymbol* method, std::span<const ObjectInstance> arguments, ObjectInstance& outException, std::byte* destination, std::size_t destinationBytes)
{
	ObjectInstance capture = ObjectInstance::null();
	ObjectInstance* previousCapture = m_exceptionCapture;
	m_exceptionCapture = &capture;

	ObjectInstance result = invoke(method, arguments, destination, destinationBytes);

	m_exceptionCapture = previousCapture;
	outException = capture;
	return capture != nullptr ? ObjectInstance::null() : result;
}

ObjectInstance VirtualMachine::invoke_managed(MethodSymbol* method, std::span<const ObjectInstance> arguments, std::byte* destination, std::size_t destinationBytes, const FrameLayout* layout)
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

	// a copying return writes the whole object body into our storage, so the caller's
	// destination is only taken when it is sized for the declared shape
	const std::size_t payloadBytes = returnShape != nullptr ? returnShape->get_size() : 0;
	std::byte* returnEntry = destination;
	std::size_t returnBytes = destinationBytes;
	bool ownsEntry = false;

	if (payloadBytes > 0 && (returnEntry == nullptr || returnBytes < payloadBytes))
	{
		ObjectInstance storage = m_collector.allocate_instance(returnShape);
		m_collector.pin(storage);
		ownsEntry = true;
		returnEntry = storage.get_memory();
		returnBytes = payloadBytes;
	}

	CallStackFrame* frame = push_frame(method, layout, returnEntry, returnBytes);
	for (std::size_t i = 0; i < arguments.size(); ++i)
		frame->set_local(static_cast<std::uint16_t>(i), arguments[i]);

	execute_frame(frame);

	bool raised = frame->get_interruption() == InterruptionReason::ExceptionRaised;
	ObjectInstance exception = frame->get_current_exception();
	ObjectInstance result = raised || is_void_method(method) ? ObjectInstance::null() : frame->get_return_slot();

	pop_frame();
	if (ownsEntry)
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

ObjectInstance VirtualMachine::invoke_native_callback(FuncHandler callback, MethodSymbol* method, std::span<const ObjectInstance> arguments, std::byte* destination, std::size_t destinationBytes)
{
	// the arguments only need pinning until the frame's own slots hold them
	for (const ObjectInstance& argument : arguments)
		m_collector.pin(argument);

	// a native invoked by another native carries no method symbol of its own
	FrameLayout& layout = method != nullptr
		? m_pragmatic.get_or_create_native_layout(m_model, method)
		: m_pragmatic.get_or_create_dispatch_layout(arguments.size());

	// the frame writes value results straight into the caller's storage, so a
	// destination that cannot hold the declared shape is left to the frame
	const TypeShape* returnShape = layout.has_return_shape() ? layout.get_return_shape() : nullptr;
	if (returnShape != nullptr && returnShape->get_size() > destinationBytes)
	{
		destination = nullptr;
		destinationBytes = 0;
	}

	CallStackFrame* frame = push_frame(method, &layout, destination, destinationBytes);
	for (std::size_t i = 0; i < arguments.size(); ++i)
		frame->set_argument(static_cast<std::uint16_t>(i), arguments[i]);

	m_collector.unpin(arguments.size());

	FuncCallState state(*this, frame, method);

	try
	{
		callback(state);
	}
	catch (const std::exception& error)
	{
		raise_runtime_exception(gmt::utf8_to_wide(error.what()));
	}

	ObjectInstance result = frame->get_return_slot();
	const bool raised = frame->get_interruption() == InterruptionReason::ExceptionRaised;
	ObjectInstance exception = frame->get_current_exception();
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

ObjectInstance VirtualMachine::invoke_native(MethodSymbol* method, std::span<const ObjectInstance> arguments, std::byte* destination, std::size_t destinationBytes)
{
	FuncHandler callback = reinterpret_cast<FuncHandler>(method->get_function_pointer());
	return invoke_native_callback(callback, method, arguments, destination, destinationBytes);
}

ObjectInstance VirtualMachine::invoke_native_handler(FuncHandler handler, std::span<const ObjectInstance> arguments)
{
	return invoke_native_callback(handler, nullptr, arguments, nullptr, 0);
}

ObjectInstance VirtualMachine::invoke_virtual(MethodSymbol* interfaceMethod, std::span<const ObjectInstance> arguments, std::uint32_t interfaceSlot, std::byte* destination, std::size_t destinationBytes)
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
		return invoke(implementation, arguments, destination, destinationBytes);

	gmt::small_vector<ObjectInstance, 8> swapped;
	swapped.push_back(receiver);
	for (std::size_t i = 1; i < arguments.size(); ++i)
		swapped.push_back(arguments[i]);

	return invoke(implementation, swapped.span(), destination, destinationBytes);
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

	invoke(entryPoint, {});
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

		case OpCode::RETURN:
		{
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

		case OpCode::FINALIZE:
		{
			finalize_instance(frame->pop_entry());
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
			if (instance.get_shape()->get_element_shape() == nullptr)
			{
				raise_runtime_exception(L"InvalidOperationException: array value carries no element shape");
				break;
			}

			push_instance(frame, instance.array_element(index));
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

			if (instance.get_shape()->get_element_shape() == nullptr)
			{
				raise_runtime_exception(L"InvalidOperationException: array value carries no element shape");
				break;
			}

			instance.set_array_element(index, value);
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
			bool isNullable = false;
			const TypeShape* shape = resolve_static_shape(frame, field, isNullable);

			// a field whose type never shaped has no storage to read: the body ran against an
			// open type, which only an uninstantiated generic definition does
			ObjectInstance storage = m_collector.get_static_storage(field, shape, isNullable);

			if (storage.get_memory() == nullptr)
			{
				raise_runtime_exception(L"InvalidOperationException: static access on an unresolved type");
				break;
			}

			const bool isPointer = shape->is_reference() || isNullable;
			if (isPointer)
				push_instance(frame, read_pointer_slot(m_collector, storage.get_shape(), storage.get_memory()));
			else
				push_instance(frame, storage);

			break;
		}

		case OpCode::STORESTATICFIELD:
		{
			FieldSymbol* field = decoder.absorb_field_symbol();
			ObjectInstance value = frame->pop_entry();

			bool isNullable = false;
			const TypeShape* shape = resolve_static_shape(frame, field, isNullable);
			ObjectInstance storage = m_collector.get_static_storage(field, shape, isNullable);

			if (storage.get_memory() == nullptr)
			{
				raise_runtime_exception(L"InvalidOperationException: static access on an unresolved type");
				break;
			}

			const bool isPointer = shape->is_reference() || isNullable;
			if (isPointer)
			{
				write_pointer_slot(m_collector, storage.get_shape(), storage.get_memory(), value, false);
			}
			else if (value != nullptr)
			{
				std::memcpy(storage.get_memory(), value.get_memory(), shape->get_size());
			}
			else
			{
				std::memset(storage.get_memory(), 0, shape->get_size());
			}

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

			const TypeShape* destinationShape = destination != nullptr ? destination.get_shape() : nullptr;
			const std::size_t destinationBytes = destinationShape != nullptr ? destinationShape->get_size() : 0;

			ObjectInstance result = invoke(target, span, destination.get_memory(), destinationBytes, layout, interfaceSlot);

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
			const TypeShape* destinationShape = destination != nullptr ? destination.get_shape() : nullptr;
			const std::size_t destinationBytes = destinationShape != nullptr ? destinationShape->get_size() : 0;
			ObjectInstance result = invoke(method, span, destination.get_memory(), destinationBytes, layout);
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

			ObjectInstance result = invoke(target, span);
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
