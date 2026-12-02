#include <shard/compilation/ByteCodeEmitter.hpp>

#include <shard/parsing/SyntaxKind.hpp>
#include <shard/parsing/TokenType.hpp>

#include <shard/parsing/nodes/blocks/StatementsBlockSyntax.hpp>
#include <shard/parsing/nodes/expressions/ObjectExpressionSyntax.hpp>
#include <shard/parsing/nodes/expressions/RangeExpressionSyntax.hpp>
#include <shard/parsing/nodes/lists/ArgumentsListSyntax.hpp>
#include <shard/parsing/nodes/loops/ForInStatementSyntax.hpp>
#include <shard/parsing/nodes/loops/UntilStatementSyntax.hpp>
#include <shard/parsing/nodes/loops/WhileStatementSyntax.hpp>
#include <shard/parsing/nodes/statements/BreakStatementSyntax.hpp>
#include <shard/parsing/nodes/statements/CatchClauseSyntax.hpp>
#include <shard/parsing/nodes/statements/ConditionalClauseBaseSyntax.hpp>
#include <shard/parsing/nodes/statements/ConditionalClauseSyntax.hpp>
#include <shard/parsing/nodes/statements/ContinueStatementSyntax.hpp>
#include <shard/parsing/nodes/statements/DeferBlockSyntax.hpp>
#include <shard/parsing/nodes/statements/DeferStatementSyntax.hpp>
#include <shard/parsing/nodes/statements/DeferVariableSyntax.hpp>
#include <shard/parsing/nodes/statements/ExpressionStatementSyntax.hpp>
#include <shard/parsing/nodes/statements/IfStatementSyntax.hpp>
#include <shard/parsing/nodes/statements/ReturnStatementSyntax.hpp>
#include <shard/parsing/nodes/statements/ThrowStatementSyntax.hpp>
#include <shard/parsing/nodes/statements/TryStatementSyntax.hpp>
#include <shard/parsing/nodes/statements/UnlessStatementSyntax.hpp>
#include <shard/parsing/nodes/statements/VariableStatementSyntax.hpp>
#include <shard/parsing/nodes/TypeSyntax.hpp>

#include <shard/pragmatic/FrameLayout.hpp>
#include <shard/pragmatic/PragmaticModel.hpp>

#include <shard/semantic/SemanticModel.hpp>
#include <shard/semantic/StandardTypes.hpp>
#include <shard/semantic/SymbolTable.hpp>
#include <shard/semantic/symbols/AccessorSymbol.hpp>
#include <shard/semantic/symbols/FieldSymbol.hpp>
#include <shard/semantic/symbols/IndexatorSymbol.hpp>
#include <shard/semantic/symbols/InterfaceSymbol.hpp>
#include <shard/semantic/symbols/MethodSymbol.hpp>
#include <shard/semantic/symbols/PropertySymbol.hpp>
#include <shard/semantic/symbols/StructSymbol.hpp>
#include <shard/semantic/symbols/TypeParameterSymbol.hpp>
#include <shard/semantic/symbols/VariableSymbol.hpp>

#include <gmt/Containers.hpp>

using namespace shard;

void ByteCodeEmitter::emit_defer_drain(std::size_t count)
{
	if (count == 0)
		return;

	m_encoder.emit_defer_drain(count);
}

void ByteCodeEmitter::emit_scope_defers()
{
	if (m_deferScopes.empty())
		return;

	emit_defer_drain(m_deferScopes.back());
	m_deferScopes.pop_back();
}

void ByteCodeEmitter::emit_loop_defers()
{
	if (m_loops.empty())
		return;

	std::size_t depth = m_loops.back().deferScopeDepth;
	std::size_t count = 0;
	for (std::size_t i = depth; i < m_deferScopes.size(); ++i)
		count += m_deferScopes[i];

	emit_defer_drain(count);
}

void ByteCodeEmitter::emit_all_defers()
{
	std::size_t count = 0;
	for (std::size_t scope : m_deferScopes)
		count += scope;

	emit_defer_drain(count);
}

void ByteCodeEmitter::register_defer()
{
	if (m_deferScopes.empty())
		m_deferScopes.push_back(0);

	++m_deferScopes.back();
}

void ByteCodeEmitter::emit_defer_region(const SyntaxNode* bodyNode)
{
	register_defer();

	std::size_t deferAt = mark_position();
	m_encoder.emit_defer(0);

	std::size_t skipAt = mark_position();
	m_encoder.emit_jump(0);

	patch_jump(deferAt);
	bodyNode->accept(*this);
	m_encoder.emit_defer_break();

	patch_jump(skipAt);
}

void ByteCodeEmitter::visit_statements_block(const StatementsBlockSyntax* node)
{
	if (node == nullptr)
		return;

	m_deferScopes.push_back(0);
	for (StatementSyntax* const& statement : node->get_statements())
		statement->accept(*this);

	emit_scope_defers();
}

MethodSymbol* ByteCodeEmitter::resolve_drop_method(StructSymbol* type)
{
	if (type == nullptr)
		return nullptr;

	// a nullable slot holds a pointer to the value, so the value's own type is the one
	// that declares the finalizer
	while (type->get_kind() == SyntaxKind::NullableType)
		type = static_cast<NullableTypeSymbol*>(type)->get_underlaying_type();

	if (type == nullptr)
		return nullptr;

	// an instantiation declares nothing of its own
	if (type->get_kind() == SyntaxKind::GenericType)
		type = static_cast<GenericTypeSymbol*>(type)->get_underlaying_type();

	if (type == nullptr || !type->is_type())
		return nullptr;

	for (MethodSymbol* method : type->methods)
	{
		if (method != nullptr && method->get_linking() == LINK_INSTANCE && method->get_name() == L"drop")
			return method;
	}

	return nullptr;
}

void ByteCodeEmitter::emit_deferred_drop(std::uint16_t slot)
{
	register_defer();

	std::size_t deferAt = mark_position();
	m_encoder.emit_defer(0);

	std::size_t skipAt = mark_position();
	m_encoder.emit_jump(0);

	patch_jump(deferAt);
	m_encoder.emit_load_local(slot);
	eval_push(sizeof(void*));
	m_encoder.emit_finalize();
	eval_pop();
	m_encoder.emit_defer_break();

	patch_jump(skipAt);
}

void ByteCodeEmitter::register_local_drop(VariableSymbol* symbol, std::uint16_t slot, PlacementVerdict verdict)
{
	if (symbol == nullptr)
		return;

	MethodSymbol* drop = resolve_drop_method(symbol->get_type());
	if (drop == nullptr)
		return;

	// a frame-resident value is this scope's to release, exactly like a defer; a heap
	// one belongs to the collector, and a returned one belongs to the caller
	if (verdict != PlacementVerdict::Stack)
		return;

	emit_deferred_drop(slot);
}

void ByteCodeEmitter::emit_release_before_store(std::uint16_t slot, StructSymbol* type)
{
	// the slot is about to lose its value: release it while it is still reachable
	if (resolve_drop_method(type) == nullptr)
		return;

	// finalize ignores a null and a second visit, so no branch is needed here
	m_encoder.emit_load_local(slot);
	eval_push(sizeof(void*));
	m_encoder.emit_finalize();
	eval_pop();
}

void ByteCodeEmitter::emit_temp_release(std::uint16_t slot, StructSymbol* type)
{
	// a temporary slot is written by the same expression every time it runs, so the
	// value it held a moment ago stops being owned here
	if (resolve_drop_method(type) == nullptr)
		return;

	m_encoder.emit_load_local(slot);
	eval_push(sizeof(void*));
	m_encoder.emit_finalize();
	eval_pop();
}

void ByteCodeEmitter::visit_expression_statement(const ExpressionStatementSyntax* node)
{
	if (node == nullptr || (node->get_expression() == nullptr))
		return;

	const ExpressionSyntax* expressionRef = node->get_expression();
	if (expressionRef != nullptr && expressionRef->get_kind() == SyntaxKind::InvokationExpression)
		m_discardedCalls.insert(expressionRef);

	node->get_expression()->accept(*this);
	StructSymbol* type = expressionRef != nullptr
		? get_model().get_expression_type(expressionRef)
		: nullptr;

	bool discardable = type != nullptr && type != get_symbol_table().get_void_primitive();
	if (discardable)
	{
		m_encoder.emit_pop();
		eval_pop();
	}
}

void ByteCodeEmitter::visit_variable_statement(const VariableStatementSyntax* node)
{
	if (node == nullptr)
		return;

	const VariableStatementSyntax* nodeRef = node;
	VariableSymbol* symbol = nodeRef != nullptr ? lookup_symbol<VariableSymbol>(nodeRef) : nullptr;

	if (symbol == nullptr)
	{
		if (node->get_expression() != nullptr)
		{
			emit_converted(node->get_expression());
			eval_pop();
		}

		return;
	}

	std::optional<std::uint16_t> slot = slot_of(symbol);
	if (!slot.has_value())
		slot = allocate_temporary(symbol->get_type(), PlacementVerdict::Heap);

	if ((node->get_expression() == nullptr))
		return;

	PlacementVerdict verdict = local_verdict(symbol);
	const ExpressionSyntax* initializer = node->get_expression();

	emit_local_initializer(initializer, *slot, verdict);
	register_local_drop(symbol, *slot, verdict);
}

void ByteCodeEmitter::emit_local_initializer(const ExpressionSyntax* initializer, std::uint16_t slot, PlacementVerdict verdict)
{
	bool stackPlaced = is_frame_storage(verdict);
	bool hasConversion = get_model().get_nullable_conversion(initializer).kind != NullableConversionKind::NONE;
	bool specialPlacement = !hasConversion && stackPlaced;

	if (specialPlacement && initializer->get_kind() == SyntaxKind::ObjectExpression)
	{
		emit_object_construction(gmt::as<ObjectExpressionSyntax>(initializer), slot);
		return;
	}

	if (specialPlacement && initializer->get_kind() == SyntaxKind::RangeExpression)
	{
		emit_range_cursor(initializer, slot);
		return;
	}

	// composite-returning calls write straight into the local's slot through
	// the chained return storage instead of bouncing a pointer off the heap
	if (specialPlacement && initializer->get_kind() == SyntaxKind::InvokationExpression)
	{
		MethodSymbol* intoMethod = into_call_method(initializer);
		if (intoMethod != nullptr)
		{
			const InvokationExpressionSyntax* invokation = static_cast<const InvokationExpressionSyntax*>(initializer);
			emit_method_call_into(intoMethod, invokation->get_previous(), invokation->get_arguments(), slot);
			return;
		}
	}

	emit_converted(initializer);
	m_encoder.emit_store_local(slot);
	eval_pop();
}

void ByteCodeEmitter::visit_return_statement(const ReturnStatementSyntax* node)
{
	if (node == nullptr)
		return;

	const ExpressionSyntax* expression = node->get_expression();

	bool hasConversion = expression != nullptr;
	if (hasConversion)
		hasConversion = get_model().get_nullable_conversion(expression).kind != NullableConversionKind::NONE;

	// tail calls forward the current frame's return slot: the callee writes
	// its result straight into the caller's chained return storage
	MethodSymbol* intoMethod = hasConversion ? nullptr : into_call_method(expression);
	if (expression != nullptr && intoMethod != nullptr)
	{
		const InvokationExpressionSyntax* invokation = static_cast<const InvokationExpressionSyntax*>(expression);
		emit_method_call_into(intoMethod, invokation->get_previous(), invokation->get_arguments(), ReturnSlotSentinel);

		emit_all_defers();
		m_encoder.emit_return_placed();
		return;
	}

	if (expression != nullptr)
		emit_converted(expression);

	emit_all_defers();
	m_encoder.emit_return();

	if (expression != nullptr)
		eval_pop();
}

void ByteCodeEmitter::visit_if_statement(const IfStatementSyntax* node)
{
	if (node == nullptr)
		return;

	emit_conditional_chain(node);
}

void ByteCodeEmitter::visit_unless_statement(const UnlessStatementSyntax* node)
{
	if (node == nullptr)
		return;

	emit_conditional_chain(node);
}

void ByteCodeEmitter::emit_conditional_chain(const ConditionalClauseBaseSyntax* head)
{
	gmt::vector<std::size_t> endBacktracks;
	const ConditionalClauseBaseSyntax* clause = head;

	while (clause != nullptr)
	{
		SyntaxKind kind = clause->get_kind();
		if (kind == SyntaxKind::ElseStatement)
		{
			if (!(clause->get_block() == nullptr))
				visit_statements_block(clause->get_block());

			break;
		}

		const ConditionalClauseSyntax* conditional = static_cast<const ConditionalClauseSyntax*>(clause);
		if (!(conditional->get_condition() == nullptr))
		{
			conditional->get_condition()->accept(*this);
			eval_pop();
		}

		std::size_t skipAt = mark_position();
		if (kind == SyntaxKind::UnlessStatement)
			m_encoder.emit_jump_true(0);
		else
			m_encoder.emit_jump_false(0);

		if (!(conditional->get_block() == nullptr))
			visit_statements_block(conditional->get_block());

		std::size_t endAt = mark_position();
		m_encoder.emit_jump(0);
		endBacktracks.push_back(endAt);

		patch_jump(skipAt);

		const ConditionalClauseBaseSyntax* next = conditional->get_next();
		clause = (next == nullptr) ? nullptr : next;
	}

	for (std::size_t at : endBacktracks)
		patch_jump(at);
}

void ByteCodeEmitter::visit_while_statement(const WhileStatementSyntax* node)
{
	if (node == nullptr)
		return;

	loop_scope scope;
	scope.deferScopeDepth = m_deferScopes.size();
	scope.loopStart = mark_position();

	if (!(node->get_condition() == nullptr))
	{
		node->get_condition()->accept(*this);
		eval_pop();
	}

	std::size_t exitAt = mark_position();
	m_encoder.emit_jump_false(0);
	scope.loopEndBacktracks.push_back(exitAt);

	m_loops.push_back(std::move(scope));
	if (!(node->get_block() == nullptr))
		visit_statements_block(node->get_block());

	loop_scope& active = m_loops.back();
	std::size_t blockEnd = mark_position();
	m_encoder.emit_jump(active.loopStart);
	std::size_t loopEnd = mark_position();

	for (std::size_t at : active.blockEndBacktracks)
		patch_target(at, blockEnd);

	for (std::size_t at : active.loopEndBacktracks)
		patch_target(at, loopEnd);

	m_loops.pop_back();
}

void ByteCodeEmitter::visit_until_statement(const UntilStatementSyntax* node)
{
	if (node == nullptr)
		return;

	loop_scope scope;
	scope.deferScopeDepth = m_deferScopes.size();
	scope.loopStart = mark_position();

	if (!(node->get_condition() == nullptr))
	{
		node->get_condition()->accept(*this);
		eval_pop();
	}

	std::size_t exitAt = mark_position();
	m_encoder.emit_jump_true(0);
	scope.loopEndBacktracks.push_back(exitAt);

	m_loops.push_back(std::move(scope));
	if (!(node->get_block() == nullptr))
		visit_statements_block(node->get_block());

	loop_scope& active = m_loops.back();
	std::size_t blockEnd = mark_position();
	m_encoder.emit_jump(active.loopStart);
	std::size_t loopEnd = mark_position();

	for (std::size_t at : active.blockEndBacktracks)
		patch_target(at, blockEnd);

	for (std::size_t at : active.loopEndBacktracks)
		patch_target(at, loopEnd);

	m_loops.pop_back();
}

void ByteCodeEmitter::emit_range_cursor(const ExpressionSyntax* rangeExpression, std::uint16_t slot)
{
	if (rangeExpression->get_kind() != SyntaxKind::RangeExpression)
	{
		// iterate a private copy so the loop never mutates the source value
		rangeExpression->accept(*this);
		m_encoder.emit_store_local(slot);
		eval_pop();
		return;
	}

	SymbolTable& table = get_symbol_table();
	const RangeExpressionSyntax* literal = static_cast<const RangeExpressionSyntax*>(rangeExpression);

	std::uint32_t fromField = field_slot_index(static_cast<FieldSymbol*>(table.get_standard_type(StandardTypes::RangeEnumerable_FromField)));
	std::uint32_t toField = field_slot_index(static_cast<FieldSymbol*>(table.get_standard_type(StandardTypes::RangeEnumerable_ToField)));
	std::uint32_t currentField = field_slot_index(static_cast<FieldSymbol*>(table.get_standard_type(StandardTypes::RangeEnumerable_CurrentField)));

	literal->get_left()->accept(*this);
	std::uint16_t lowerSlot = allocate_temporary(table.get_integer_primitive(), PlacementVerdict::Stack);
	m_encoder.emit_store_local(lowerSlot);
	eval_pop();

	literal->get_right()->accept(*this);
	std::uint16_t upperSlot = allocate_temporary(table.get_integer_primitive(), PlacementVerdict::Stack);
	m_encoder.emit_store_local(upperSlot);
	eval_pop();

	m_encoder.emit_load_slot_addr(slot);
	eval_push(sizeof(void*));
	m_encoder.emit_load_local(lowerSlot);
	eval_push(sizeof(std::int64_t));
	m_encoder.emit_store_field(fromField, ByteCodeEncoder::FieldStoreKind::Scalar);
	eval_pop(2);

	m_encoder.emit_load_slot_addr(slot);
	eval_push(sizeof(void*));
	m_encoder.emit_load_local(upperSlot);
	eval_push(sizeof(std::int64_t));

	bool inclusive = literal->get_operator_token().get_type() == TokenType::RangeInclusiveOperator;
	if (inclusive)
	{
		m_encoder.emit_load_const_int8(1);
		eval_push(sizeof(std::int64_t));
		m_encoder.emit_math_add();
		eval_pop();
	}

	m_encoder.emit_store_field(toField, ByteCodeEncoder::FieldStoreKind::Scalar);
	eval_pop(2);

	m_encoder.emit_load_slot_addr(slot);
	eval_push(sizeof(void*));
	m_encoder.emit_load_local(lowerSlot);
	eval_push(sizeof(std::int64_t));
	m_encoder.emit_load_const_int8(1);
	eval_push(sizeof(std::int64_t));
	m_encoder.emit_math_sub();
	eval_pop();
	m_encoder.emit_store_field(currentField, ByteCodeEncoder::FieldStoreKind::Scalar);
	eval_pop(2);
}

void ByteCodeEmitter::visit_for_in_statement(const ForInStatementSyntax* node)
{
	if (node == nullptr || node->get_range_expression() == nullptr)
		return;

	VariableSymbol* loopVariable = lookup_symbol<VariableSymbol>(node);
	StructSymbol* loopVariableType = (loopVariable == nullptr) ? nullptr : loopVariable->get_type();

	std::optional<std::uint16_t> loopSlot;
	if (loopVariable != nullptr)
		loopSlot = slot_of(loopVariable);

	if (!loopSlot.has_value())
		loopSlot = allocate_temporary(loopVariableType, PlacementVerdict::Heap);

	const ExpressionSyntax* rangeRef = node->get_range_expression();
	StructSymbol* rangeType = get_model().get_expression_type(rangeRef);

	SymbolTable& table = get_symbol_table();
	SemanticModel& model = get_model();

	// the range kinds, in precedence order: an array indexes, a range advances a cursor,
	// an IEnumerable drives MoveNext, and only then does the type index itself
	const bool isArray = rangeType != nullptr && rangeType->get_kind() == SyntaxKind::ArrayType;
	const bool isRange = !isArray && rangeType != nullptr && rangeType == table.get_standard_type(StandardTypes::RangeEnumerable);

	GenericTypeSymbol* enumerableConstruction = (isArray || isRange) ? nullptr : model.resolve_enumerable(rangeType);

	auto standard_method = [&](StandardTypes slot) -> MethodSymbol*
	{
		SyntaxSymbol* symbol = table.get_standard_type(slot);
		return (symbol != nullptr && symbol->is_method()) ? static_cast<MethodSymbol*>(symbol) : nullptr;
	};

	MethodSymbol* getEnumerator = enumerableConstruction != nullptr ? standard_method(StandardTypes::IEnumerable_GetEnumerator) : nullptr;
	MethodSymbol* moveNext = enumerableConstruction != nullptr ? standard_method(StandardTypes::IEnumerator_MoveNext) : nullptr;
	MethodSymbol* currentGetter = enumerableConstruction != nullptr ? standard_method(StandardTypes::IEnumerator_Current_get) : nullptr;
	const bool isEnumerable = getEnumerator != nullptr && moveNext != nullptr && currentGetter != nullptr;

	PropertySymbol* countProperty = nullptr;
	IndexatorSymbol* indexator = nullptr;
	const bool isIndexable = !isArray && !isRange && !isEnumerable
		&& model.resolve_indexable(rangeType, countProperty, indexator);

	StructSymbol* enumeratorType = nullptr;
	if (isEnumerable)
	{
		// the range's own type answers GetEnumerator when it is concrete; an interface
		// range keeps the interface member and resolves through the vtable
		if (rangeType->get_kind() != SyntaxKind::InterfaceDeclaration)
		{
			MethodSymbol* implementation = model.find_interface_implementation(rangeType, getEnumerator, enumerableConstruction);
			if (implementation != nullptr)
				getEnumerator = implementation;
		}

		enumeratorType = model.substitute_type(getEnumerator->get_return_type(), enumerableConstruction);

		// an enumerator whose type is concrete resolves both of its members here, once,
		// instead of dispatching per iteration
		if (enumeratorType != nullptr && enumeratorType->get_kind() != SyntaxKind::InterfaceDeclaration)
		{
			if (MethodSymbol* implementation = model.find_interface_implementation(enumeratorType, moveNext, enumerableConstruction))
				moveNext = implementation;

			if (MethodSymbol* implementation = model.find_interface_implementation(enumeratorType, currentGetter, enumerableConstruction))
				currentGetter = implementation;
		}
	}

	std::uint32_t currentField = 0;
	std::uint32_t toField = 0;
	if (isRange)
	{
		currentField = field_slot_index(static_cast<FieldSymbol*>(table.get_standard_type(StandardTypes::RangeEnumerable_CurrentField)));
		toField = field_slot_index(static_cast<FieldSymbol*>(table.get_standard_type(StandardTypes::RangeEnumerable_ToField)));
	}

	std::uint16_t rangeSlot = 0;
	std::uint16_t indexSlot = 0;

	if (isRange)
	{
		// the cursor never escapes the loop, so it lives inline in the frame
		rangeSlot = allocate_temporary(rangeType, PlacementVerdict::Stack);
		emit_temp_release(rangeSlot, rangeType);
		emit_range_cursor(node->get_range_expression(), rangeSlot);
	}
	else if (isEnumerable)
	{
		// the statement owns its enumerator, so a droppable one is released here
		rangeSlot = allocate_temporary(enumeratorType, PlacementVerdict::Heap);
		emit_temp_release(rangeSlot, enumeratorType);

		node->get_range_expression()->accept(*this);
		emit_call_method(getEnumerator, rangeSlot);
		eval_pop();
		eval_push(sizeof(void*));
		m_encoder.emit_pop();
		eval_pop();
	}
	else
	{
		MethodSymbol* intoMethod = into_call_method(node->get_range_expression());
		if (isIndexable && intoMethod != nullptr)
		{
			// the collection constructs straight into the loop's stack temp
			rangeSlot = allocate_temporary(rangeType, PlacementVerdict::Stack);
			emit_temp_release(rangeSlot, rangeType);
			const InvokationExpressionSyntax* invokation = static_cast<const InvokationExpressionSyntax*>(node->get_range_expression());
			emit_method_call_into(intoMethod, invokation->get_previous(), invokation->get_arguments(), rangeSlot);
		}
		else
		{
			node->get_range_expression()->accept(*this);

			rangeSlot = allocate_temporary(rangeType, PlacementVerdict::Heap);
			m_encoder.emit_store_local(rangeSlot);
			eval_pop();
		}

		indexSlot = allocate_temporary(table.get_integer_primitive(), PlacementVerdict::Stack);
	}

	loop_scope scope;
	scope.deferScopeDepth = m_deferScopes.size();
	scope.loopStart = mark_position();

	if (isRange)
	{
		// the cursor starts at (lower - 1), so the increment lives at the loop
		// head ahead of the bounds check, mirroring MoveNext semantics
		m_encoder.emit_load_local(rangeSlot);
		eval_push(sizeof(void*));
		m_encoder.emit_load_local(rangeSlot);
		eval_push(sizeof(void*));
		m_encoder.emit_load_field(currentField);
		eval_push(sizeof(std::int64_t));
		eval_pop();
		m_encoder.emit_load_const_int8(1);
		eval_push(sizeof(std::int64_t));
		m_encoder.emit_math_add();
		eval_pop();
		m_encoder.emit_store_field(currentField, ByteCodeEncoder::FieldStoreKind::Scalar);
		eval_pop(2);

		m_encoder.emit_load_local(rangeSlot);
		eval_push(sizeof(void*));
		m_encoder.emit_load_field(currentField);
		eval_push(sizeof(std::int64_t));
		eval_pop();
		m_encoder.emit_load_local(rangeSlot);
		eval_push(sizeof(void*));
		m_encoder.emit_load_field(toField);
		eval_push(sizeof(std::int64_t));
		eval_pop();
		m_encoder.emit_compare_less();
		eval_pop();
	}
	else if (isEnumerable)
	{
		m_encoder.emit_load_local(rangeSlot);
		eval_push(sizeof(void*));
		emit_call_method(moveNext);
		eval_pop();
		eval_push_type(get_symbol_table().get_boolean_primitive());
	}
	else if (isIndexable)
	{
		// an interface-typed range dispatches virtually: the abstract accessor
		// carries no body, the runtime resolves the receiver's implementation
		MethodSymbol* countGetter = countProperty->get_getter();

		m_encoder.emit_load_local(indexSlot);
		eval_push(sizeof(std::int64_t));
		m_encoder.emit_load_local(rangeSlot);
		eval_push(sizeof(void*));
		emit_call_method(countGetter);
		eval_pop();
		eval_push(sizeof(std::int64_t));
		m_encoder.emit_compare_less();
		eval_pop();
	}
	else
	{
		m_encoder.emit_load_local(indexSlot);
		eval_push(sizeof(std::int64_t));
		m_encoder.emit_load_local(rangeSlot);
		eval_push(sizeof(void*));
		m_encoder.emit_array_length();
		eval_pop();
		m_encoder.emit_compare_less();
		eval_pop();
	}

	std::size_t exitAt = mark_position();
	m_encoder.emit_jump_false(0);
	scope.loopEndBacktracks.push_back(exitAt);

	if (isRange)
	{
		m_encoder.emit_load_local(rangeSlot);
		eval_push(sizeof(void*));
		m_encoder.emit_load_field(currentField);
		eval_push(sizeof(std::int64_t));
		eval_pop();
	}
	else if (isEnumerable)
	{
		m_encoder.emit_load_local(rangeSlot);
		eval_push(sizeof(void*));
		emit_call_method(currentGetter);
		eval_pop();
		eval_push_type(loopVariableType);
	}
	else if (isIndexable)
	{
		MethodSymbol* indexGetter = indexator->get_getter();

		m_encoder.emit_load_local(indexSlot);
		eval_push(sizeof(std::int64_t));
		m_encoder.emit_load_local(rangeSlot);
		eval_push(sizeof(void*));
		emit_call_method(indexGetter);
		eval_pop(2);
		eval_push_type(loopVariableType);
	}
	else
	{
		m_encoder.emit_load_local(rangeSlot);
		eval_push(sizeof(void*));
		m_encoder.emit_load_local(indexSlot);
		eval_push(sizeof(std::int64_t));
		m_encoder.emit_load_array_element();
		eval_pop();
	}

	// the loop variable borrows each element from the range, so it owns nothing to
	// release here
	m_encoder.emit_store_local(*loopSlot);
	eval_pop();

	m_loops.push_back(std::move(scope));
	if (!(node->get_block() == nullptr))
		visit_statements_block(node->get_block());

	loop_scope& active = m_loops.back();
	std::size_t blockEnd = mark_position();

	// only an index-driven loop advances between iterations
	if (!isRange && !isEnumerable)
	{
		m_encoder.emit_load_local(indexSlot);
		eval_push(sizeof(std::int64_t));
		m_encoder.emit_load_const_int8(1);
		eval_push(sizeof(std::int64_t));
		m_encoder.emit_math_add();
		eval_pop();
		m_encoder.emit_store_local(indexSlot);
		eval_pop();
	}

	m_encoder.emit_jump(active.loopStart);
	std::size_t loopEnd = mark_position();

	for (std::size_t at : active.blockEndBacktracks)
		patch_target(at, blockEnd);

	for (std::size_t at : active.loopEndBacktracks)
		patch_target(at, loopEnd);

	m_loops.pop_back();
}

void ByteCodeEmitter::visit_break_statement(const BreakStatementSyntax* node)
{
	if (node == nullptr)
		return;

	if (m_loops.empty())
		return;

	if (!node->get_tag().is_missing())
	{
		if (node != nullptr)
			unsupported(node, L"labeled break");
		
		return;
	}

	emit_loop_defers();

	std::size_t at = mark_position();
	m_encoder.emit_jump(0);
	m_loops.back().loopEndBacktracks.push_back(at);
}

void ByteCodeEmitter::visit_continue_statement(const ContinueStatementSyntax* node)
{
	if (node == nullptr)
		return;

	if (m_loops.empty())
		return;

	if (!node->get_tag().is_missing())
	{
		if (node != nullptr)
			unsupported(node, L"labeled continue");

		return;
	}

	emit_loop_defers();

	std::size_t at = mark_position();
	m_encoder.emit_jump(0);
	m_loops.back().blockEndBacktracks.push_back(at);
}

void ByteCodeEmitter::visit_throw_statement(const ThrowStatementSyntax* node)
{
	if (node == nullptr)
		return;

	if ((node->get_expression() == nullptr))
	{
		m_encoder.emit_rethrow();
		return;
	}

	node->get_expression()->accept(*this);
	m_encoder.emit_throw();
	eval_pop();
}

void ByteCodeEmitter::visit_try_statement(const TryStatementSyntax* node)
{
	if (node == nullptr)
		return;

	std::size_t enterAt = mark_position();
	m_encoder.emit_enter_try(0);

	if (!(node->get_try_block() == nullptr))
		visit_statements_block(node->get_try_block());

	m_encoder.emit_leave_try();

	gmt::vector<std::size_t> endBacktracks;
	std::size_t endAt = mark_position();
	m_encoder.emit_jump(0);
	endBacktracks.push_back(endAt);

	patch_jump(enterAt);

	std::span<CatchClauseSyntax* const> clauses = node->get_catch_clauses();
	if (!clauses.empty())
		eval_push(sizeof(void*)); // the runtime places the exception on the eval stack

	for (CatchClauseSyntax* clauseRef : clauses)
	{
		const CatchClauseSyntax* clause = clauseRef;

		StructSymbol* exceptionType = nullptr;
		if (!(clause->get_exception_type() == nullptr))
		{
			const TypeSyntax* typeNode = clause->get_exception_type();
			SyntaxSymbol* bound = get_symbol_table().lookup_symbol(typeNode);
			if (bound != nullptr && bound->is_type())
				exceptionType = static_cast<StructSymbol*>(bound);
		}

		std::size_t nextAt = 0;
		bool catchAll = (exceptionType == nullptr);
		if (!catchAll)
		{
			m_encoder.emit_duplicate();
			eval_push(sizeof(void*));
			m_encoder.emit_is_instance(exceptionType);
			eval_push(sizeof(bool));
			eval_pop(2);

			nextAt = mark_position();
			m_encoder.emit_jump_false(0);
			eval_pop();
		}

		VariableSymbol* variable = lookup_symbol<VariableSymbol>(clause);

		std::optional<std::uint16_t> slot;
		if (variable != nullptr)
			slot = slot_of(variable);

		if (slot.has_value())
		{
			m_encoder.emit_store_local(*slot);
			eval_pop();
		}
		else
		{
			m_encoder.emit_pop();
			eval_pop();
		}

		if (!(clause->get_body() == nullptr))
			visit_statements_block(clause->get_body());

		std::size_t clauseEndAt = mark_position();
		m_encoder.emit_jump(0);
		endBacktracks.push_back(clauseEndAt);

		if (!catchAll)
			patch_jump(nextAt);
	}

	m_encoder.emit_throw();
	eval_pop();

	for (std::size_t at : endBacktracks)
		patch_jump(at);

	m_encoder.emit_end_catch();
}

void ByteCodeEmitter::visit_defer_statement(const DeferStatementSyntax* node)
{
	if (node == nullptr || (node->get_expression() == nullptr))
		return;

	register_defer();

	std::size_t deferAt = mark_position();
	m_encoder.emit_defer(0);

	std::size_t skipAt = mark_position();
	m_encoder.emit_jump(0);

	patch_jump(deferAt);
	node->get_expression()->accept(*this);

	const ExpressionSyntax* expressionRef = node->get_expression();
	StructSymbol* type = expressionRef != nullptr
		? get_model().get_expression_type(expressionRef)
		: nullptr;

	bool discardable = type != nullptr && type != get_symbol_table().get_void_primitive();
	if (discardable)
	{
		m_encoder.emit_pop();
		eval_pop();
	}

	m_encoder.emit_defer_break();
	patch_jump(skipAt);
}

void ByteCodeEmitter::visit_defer_block(const DeferBlockSyntax* node)
{
	if (node == nullptr || (node->get_block() == nullptr))
		return;

	emit_defer_region(node->get_block());
}

MethodSymbol* ByteCodeEmitter::resolve_dispose_method(StructSymbol* type)
{
	SymbolTable& table = get_symbol_table();
	InterfaceSymbol* disposable = static_cast<InterfaceSymbol*>(table.get_standard_type(StandardTypes::IDisposable));
	MethodSymbol* interfaceDispose = static_cast<MethodSymbol*>(table.get_standard_type(StandardTypes::IDisposable_Dispose));

	if ((type == nullptr) || (disposable == nullptr) || (interfaceDispose == nullptr))
		return nullptr;

	// a nullable slot holds the value's payload behind a null test the defer emits
	while (type->get_kind() == SyntaxKind::NullableType)
	{
		type = static_cast<NullableTypeSymbol*>(type)->get_underlaying_type();
		if (type == nullptr)
			return nullptr;
	}

	// an interface-typed slot has no concrete implementation to name: the call has to be dispatched through the vtable
	if ((type == disposable) || (type->get_kind() == SyntaxKind::InterfaceDeclaration))
		return interfaceDispose;

	// the same holds for a type parameter whose constraint promises the interface
	if (type->get_kind() == SyntaxKind::TypeParameter)
	{
		for (StructSymbol* constraint : static_cast<TypeParameterSymbol*>(type)->get_constraints())
		{
			if (constraint == disposable)
				return interfaceDispose;
		}

		return nullptr;
	}

	if (!get_model().type_implements_interface(type, disposable))
		return nullptr;

	return get_model().find_interface_implementation(type, interfaceDispose);
}

void ByteCodeEmitter::visit_defer_variable(const DeferVariableSyntax* node)
{
	if (node == nullptr || (node->get_variable() == nullptr))
		return;

	const VariableStatementSyntax* variableRef = node->get_variable();
	VariableSymbol* symbol = lookup_symbol<VariableSymbol>(variableRef);
	if ((symbol == nullptr) || (symbol->get_type() == nullptr))
	{
		visit_variable_statement(variableRef);
		return;
	}

	// a declared drop is the type's own release path; IDisposable is the fallback
	MethodSymbol* drop = resolve_drop_method(symbol->get_type());
	MethodSymbol* dispose = drop != nullptr ? nullptr : resolve_dispose_method(symbol->get_type());

	if (drop == nullptr && dispose == nullptr)
	{
		visit_variable_statement(variableRef);
		get_diagnostics().report_error(node->get_defer_keyword(), L"'defer' on a variable requires a type that declares 'drop' or implements IDisposable");
		return;
	}

	std::optional<std::uint16_t> slot = slot_of(symbol);
	if (!slot.has_value())
	{
		visit_variable_statement(variableRef);
		return;
	}

	// this declaration owns exactly one release, so the initializer runs without the
	// implicit drop a plain declaration registers
	emit_local_initializer(variableRef->get_expression(), *slot, local_verdict(symbol));

	register_defer();

	std::size_t deferAt = mark_position();
	m_encoder.emit_defer(0);

	std::size_t skipAt = mark_position();
	m_encoder.emit_jump(0);

	patch_jump(deferAt);
	m_encoder.emit_load_local(*slot);
	eval_push(sizeof(void*));

	if (drop != nullptr)
	{
		m_encoder.emit_finalize();
		eval_pop();
	}
	else
	{
		// only a non-null value owns anything: probing with a duplicate leaves the
		// value in place to serve as the receiver
		const bool nullable = symbol->get_type()->get_kind() == SyntaxKind::NullableType;
		std::int32_t entryDepth = m_evalDepth;

		if (nullable)
		{
			m_encoder.emit_duplicate();
			eval_push(sizeof(void*));

			std::size_t nullAt = mark_position();
			m_encoder.emit_branch_null(0);
			eval_pop();

			// the same retype emit_receiver applies to a nullable receiver
			m_encoder.emit_assert_nonnull();
			eval_pop();
			eval_push_type(owner_type_of(dispose));

			emit_call_method(dispose);
			eval_pop();

			std::size_t endAt = mark_position();
			m_encoder.emit_jump(0);

			// the null path still holds the value it loaded, and owns nothing
			patch_jump(nullAt);
			m_evalDepth = entryDepth;
			m_encoder.emit_pop();
			eval_pop();

			patch_jump(endAt);
		}
		else
		{
			emit_call_method(dispose);
			eval_pop();
		}
	}

	m_encoder.emit_defer_break();

	patch_jump(skipAt);
}
