#include <shard/runtime/GarbageCollector.hpp>

#include <shard/runtime/CallStackFrame.hpp>

#include <shard/parsing/SyntaxKind.hpp>

#include <shard/pragmatic/PragmaticModel.hpp>
#include <shard/pragmatic/TypeShape.hpp>

#include <shard/semantic/SemanticModel.hpp>
#include <shard/semantic/SymbolTable.hpp>
#include <shard/semantic/symbols/ArrayTypeSymbol.hpp>
#include <shard/semantic/symbols/FieldSymbol.hpp>
#include <shard/semantic/symbols/StructSymbol.hpp>

#include <gmt/Allocator.hpp>
#include <gmt/Containers.hpp>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <stdexcept>

using namespace shard;

namespace
{
	std::size_t checked_add(std::size_t left, std::size_t right)
	{
		if (left > (std::numeric_limits<std::size_t>::max)() - right)
			throw std::length_error("allocation size overflow");

		return left + right;
	}

	std::size_t checked_multiply(std::size_t left, std::size_t right)
	{
		if (right != 0 && left > (std::numeric_limits<std::size_t>::max)() / right)
			throw std::length_error("allocation size overflow");

		return left * right;
	}

	// Visits every payload slot of `payload` that can hold a reference, mirroring
	// the layout the allocating paths build: arrays of reference (or nullable)
	// elements hold one pointer per element, an array of inline values holds a
	// single pointer to the block its elements share, and a struct holds one
	// pointer per field. Strings and scalars own nothing.
	template<typename F>
	void for_each_reference_slot(const TypeShape* shape, std::byte* payload, F&& visit)
	{
		if (shape == nullptr)
			return;

		// a native-layout payload is a C struct the binding owns; none of its slots
		// is a managed reference
		if (shape->is_native_layout())
			return;

		if (shape->get_value_kind() == TypeShape::ValueKind::String)
			return;

		if (shape->is_array())
		{
			std::int64_t length = 0;
			std::memcpy(&length, payload, sizeof(std::int64_t));

			const TypeShape* elementShape = shape->get_element_shape();
			if (elementShape == nullptr)
				return;

			if (!elementShape->is_reference() && !shape->has_nullable_elements())
			{
				if (length > 0)
				{
					std::byte* block = nullptr;
					std::memcpy(&block, payload + sizeof(std::int64_t), sizeof(std::byte*));
					visit(block);
				}

				return;
			}

			for (std::int64_t i = 0; i < length; ++i)
			{
				std::byte* element = nullptr;
				std::memcpy(&element, payload + sizeof(std::int64_t) + static_cast<std::size_t>(i) * sizeof(std::byte*), sizeof(std::byte*));
				visit(element);
			}

			return;
		}

		for (std::size_t i = 0; i < shape->get_slot_count(); ++i)
		{
			const TypeShape::SlotInfo& slot = shape->get_slot(static_cast<std::uint32_t>(i));

			// a weak field observes its target: it neither keeps it alive nor counts
			if (slot.isWeak)
				continue;

			std::byte* field = nullptr;
			std::memcpy(&field, payload + slot.offset, sizeof(std::byte*));
			visit(field);
		}
	}
}

SlabAllocator::~SlabAllocator()
{
	release_all();
}

std::size_t SlabAllocator::class_of(std::size_t bytes)
{
	if (bytes == 0)
		return 0;

	return (bytes + Granularity - 1) / Granularity - 1;
}

std::byte* SlabAllocator::refill(std::size_t classIndex)
{
	const std::size_t bytes = (classIndex + 1) * Granularity;
	const std::size_t span = bytes > PageBytes ? bytes : PageBytes;

	auto* page = static_cast<Page*>(gmt::mem_alloc(span));
	if (page == nullptr)
		throw std::bad_alloc();

	page->next = m_pages;
	page->bytes = span;
	m_pages = page;
	++m_pageCount;
	m_mappedBytes += span;

	std::byte* start = reinterpret_cast<std::byte*>(page) + sizeof(Page);
	const std::size_t usable = span - sizeof(Page);
	const std::size_t count = usable / bytes > 0 ? usable / bytes : 1;

	// thread the whole span into the free list before handing out the first slot
	std::byte* head = nullptr;
	for (std::size_t i = 0; i < count; ++i)
	{
		std::byte* block = start + i * bytes;
		std::memcpy(block, &head, sizeof(std::byte*));
		head = block;
	}

	std::byte* first = head;
	std::byte* next = nullptr;
	std::memcpy(&next, first, sizeof(std::byte*));
	m_classes[classIndex].head = next;

	return first;
}

std::byte* SlabAllocator::allocate(std::size_t bytes)
{
	if (bytes == 0)
		bytes = Granularity;

	if (bytes > MaxClassBytes)
	{
		auto* block = static_cast<std::byte*>(gmt::mem_alloc(bytes));
		if (block == nullptr)
			throw std::bad_alloc();

		return block;
	}

	const std::size_t classIndex = class_of(bytes);
	std::byte* head = m_classes[classIndex].head;
	if (head != nullptr)
	{
		std::byte* next = nullptr;
		std::memcpy(&next, head, sizeof(std::byte*));
		m_classes[classIndex].head = next;
		return head;
	}

	return refill(classIndex);
}

void SlabAllocator::deallocate(std::byte* block, std::size_t bytes)
{
	if (block == nullptr)
		return;

	if (bytes > MaxClassBytes)
	{
		gmt::mem_free(block);
		return;
	}

	const std::size_t classIndex = class_of(bytes);
	std::byte* head = m_classes[classIndex].head;
	std::memcpy(block, &head, sizeof(std::byte*));
	m_classes[classIndex].head = block;
}

void SlabAllocator::release_all()
{
	for (Page* page = m_pages; page != nullptr;)
	{
		Page* next = page->next;
		gmt::mem_free(page);
		page = next;
	}

	m_pages = nullptr;
	m_pageCount = 0;
	m_mappedBytes = 0;

	for (FreeClass& freeClass : m_classes)
		freeClass.head = nullptr;
}

GarbageCollector::GarbageCollector(SemanticModel& model, PragmaticModel& pragmatic)
	: m_model(model)
	, m_pragmatic(pragmatic)
{
}

GarbageCollector::~GarbageCollector()
{
	terminate();
}

GarbageCollector::GcHeader* GarbageCollector::get_header(std::byte* payload)
{
	return header_of(payload);
}

bool GarbageCollector::is_heap_backed(std::byte* payload) const
{
	if (payload == nullptr)
		return false;

	return !header_of(payload)->is_stack_pinned();
}


bool GarbageCollector::counts_field_references(std::byte* payload)
{
	if (payload == nullptr)
		return false;

	return !header_of(payload)->is_stack_pinned();
}

std::byte* ObjectInstance_guard(const TypeShape* shape)
{
	(void)shape;
	return nullptr;
}

ObjectInstance GarbageCollector::allocate_block(const TypeShape* shape, std::size_t payloadBytes)
{
	if (payloadBytes > (std::numeric_limits<std::uint32_t>::max)())
		throw std::length_error("allocation payload exceeds the 4 GiB object limit");

	// reconcile before the new object exists; a pass costs O(live), so run one once the
	// work since the last equals the heap -- by object count or by bytes
	if (m_stressMode
		|| (m_schedule.allocationsSinceReconcile >= m_schedule.liveObjectsAtReconcile)
		|| (m_schedule.bytesSinceReconcile >= m_schedule.liveBytesAtReconcile))
	{
		reconcile();
	}

	const std::size_t totalBytes = object_bytes(payloadBytes);
	std::byte* block = m_slab.allocate(totalBytes);

	auto* header = reinterpret_cast<ObjectHeader*>(block);
	header->shape = shape;
	header->control = 0;
	header->payloadBytes = static_cast<std::uint32_t>(payloadBytes);

	std::byte* payload = payload_of(header);
	std::memset(payload, 0, payloadBytes);

	// a fresh object holds no counts, so nothing adopts it yet. It is marked young
	// rather than queued: the young table is what protects it from the very pass its
	// own construction may trigger, and graduation turns it into a candidate one pass
	// later
	header->control |= ObjectHeader::YOUNG;
	m_youngTable.push_back(payload);

	++m_stats.liveObjects;
	m_stats.liveBytes += totalBytes;
	++m_schedule.allocationsSinceReconcile;
	m_schedule.bytesSinceReconcile += totalBytes;

	++m_stats.totalAllocations;
	m_stats.totalAllocatedBytes += totalBytes;

	return ObjectInstance(shape, payload, this);
}

ObjectInstance GarbageCollector::allocate_instance(const TypeShape* shape)
{
	ObjectInstance instance = allocate_block(shape, shape->get_size());
	pin(instance);

	// inline value fields own a cell of their own; the cell is referenced from a
	// field of a heap object, so it is counted like any other field target. A
	// native-layout payload stores its fields inline and owns no cells
	if (!shape->is_native_layout())
	{
		for (std::size_t i = 0; i < shape->get_slot_count(); ++i)
		{
			const TypeShape::SlotInfo& slot = shape->get_slot(static_cast<std::uint32_t>(i));
			if (slot.fieldShape == nullptr || slot.fieldShape->is_reference() || slot.isNullable)
				continue;

			ObjectInstance cell = allocate_instance(slot.fieldShape);
			std::byte* pointer = cell.get_memory();
			store_pointer(instance.get_memory() + slot.offset, pointer, true);
		}
	}

	unpin(1);
	return instance;
}

ObjectInstance GarbageCollector::allocate_instance(const TypeShape* shape, std::size_t payloadBytes)
{
	return allocate_block(shape, payloadBytes);
}

ObjectInstance GarbageCollector::allocate_array(StructSymbol* elementType, std::int64_t length)
{
	SymbolTable& table = m_model.get_table();
	ArrayTypeSymbol* arrayType = table.find_or_create_array_type(elementType);
	const TypeShape* arrayShape = m_pragmatic.find_or_create_type_shape(m_model, arrayType);
	const TypeShape* elementShape = m_pragmatic.find_or_create_type_shape(m_model, elementType);
	return allocate_array(arrayShape, elementShape, length);
}

ObjectInstance GarbageCollector::allocate_byte_array(std::int64_t length)
{
	return allocate_array(m_model.get_table().get_byte_primitive(), length);
}
ObjectInstance GarbageCollector::allocate_array(const TypeShape* arrayShape, const TypeShape* elementShape, std::int64_t length)
{
	if (length < 0)
		throw std::runtime_error("negative array length");

	const std::size_t elementsBytes = checked_multiply(sizeof(void*), static_cast<std::size_t>(length));
	const std::size_t payloadBytes = checked_add(sizeof(std::int64_t), elementsBytes);

	ObjectInstance instance = allocate_block(arrayShape, payloadBytes);
	instance.write_length(length);

	const bool nullableElements = arrayShape->has_nullable_elements();
	if (!elementShape->is_reference() && !nullableElements && length > 0)
	{
		pin(instance);
		const std::size_t valueBytes = checked_multiply(elementShape->get_size(), static_cast<std::size_t>(length));
		ObjectInstance cells = allocate_instance(elementShape, valueBytes);

		// every element slot points into the shared block; the block is a single
		// heap object whose count is owned once, by the first slot
		store_pointer(instance.get_memory() + sizeof(std::int64_t), cells.get_memory(), true);
		for (std::int64_t i = 1; i < length; ++i)
		{
			std::byte* pointer = cells.get_memory() + static_cast<std::size_t>(i) * elementShape->get_size();
			std::memcpy(instance.get_memory() + sizeof(std::int64_t) + static_cast<std::size_t>(i) * sizeof(std::byte*), &pointer, sizeof(std::byte*));
		}

		unpin(1);
	}

	return instance;
}

ObjectInstance GarbageCollector::allocate_string(std::wstring_view value)
{
	if (value.size() > static_cast<std::size_t>((std::numeric_limits<std::int64_t>::max)()))
		throw std::length_error("string is too long");

	const TypeShape* stringShape = m_pragmatic.find_or_create_type_shape(m_model, m_model.get_table().get_string_primitive());

	const std::size_t characterCount = checked_add(value.size(), 1);
	const std::size_t characterBytes = checked_multiply(characterCount, sizeof(wchar_t));
	const std::size_t payloadBytes = checked_add(sizeof(std::int64_t), characterBytes);
	ObjectInstance instance = allocate_block(stringShape, payloadBytes);

	instance.write_length(static_cast<std::int64_t>(value.size()));
	std::memcpy(instance.get_memory() + sizeof(std::int64_t), value.data(), value.size() * sizeof(wchar_t));

	return instance;
}

ObjectInstance GarbageCollector::intern_string(std::wstring_view value)
{
	auto existing = m_internedStrings.find(value);
	if (existing != m_internedStrings.end())
		return existing->second;

	ObjectInstance instance = allocate_string(value);
	m_internedStrings.emplace(gmt::wstring(value), instance);
	return instance;
}

ObjectInstance GarbageCollector::get_static_storage(FieldSymbol* field, const TypeShape* shape)
{
	if (field == nullptr)
		return ObjectInstance::null();

	// the access site names the shape whenever the emission context could resolve it,
	// which is every instantiation body. A body emitted against an open type names
	// nothing, so the shape is resolved here instead: for the declared type that is
	// still concrete this is the same slot the instantiated body would use.
	if (shape == nullptr)
		shape = m_pragmatic.find_or_create_type_shape(m_model, field->get_return_type());

	if (shape == nullptr)
		return ObjectInstance::null();

	const StaticKey key{ field, shape };

	auto existing = m_statics.find(key);
	if (existing != m_statics.end())
		return ObjectInstance(existing->second.shape, existing->second.storage, this);

	StaticStorage storage{};
	storage.shape = shape;
	storage.storage = static_cast<std::byte*>(gmt::mem_alloc(sizeof(void*)));
	std::memset(storage.storage, 0, sizeof(void*));
	m_statics.emplace(key, storage);

	if (!shape->is_reference() && field->get_return_type()->get_kind() != SyntaxKind::NullableType)
	{
		ObjectInstance cell = allocate_instance(shape);
		std::byte* pointer = cell.get_memory();
		std::memcpy(storage.storage, &pointer, sizeof(std::byte*));
	}

	return ObjectInstance(shape, storage.storage, this);
}

void GarbageCollector::register_frame(CallStackFrame* frame)
{
	if (frame == nullptr)
		return;

	frame->set_active_previous(nullptr);
	frame->set_active_next(m_frameHead);
	if (m_frameHead != nullptr)
		m_frameHead->set_active_previous(frame);

	m_frameHead = frame;
}

void GarbageCollector::unregister_frame(CallStackFrame* frame)
{
	if (frame == nullptr)
		return;

	CallStackFrame* previous = frame->get_active_previous();
	CallStackFrame* next = frame->get_active_next();

	if (previous != nullptr)
		previous->set_active_next(next);
	else if (m_frameHead == frame)
		m_frameHead = next;

	if (next != nullptr)
		next->set_active_previous(previous);

	frame->set_active_previous(nullptr);
	frame->set_active_next(nullptr);
}

void GarbageCollector::pin(ObjectInstance instance)
{
	m_pinned.push_back(instance);
}

void GarbageCollector::unpin(std::size_t count)
{
	if (count > m_pinned.size())
	{
		m_pinned.clear();
		return;
	}

	m_pinned.resize(m_pinned.size() - count);
}

void GarbageCollector::add_root(ObjectInstance instance)
{
	if (instance == nullptr)
		return;

	for (const ObjectInstance& existing : m_roots)
	{
		if (existing.get_memory() == instance.get_memory())
			return;
	}

	m_roots.push_back(instance);
}

void GarbageCollector::remove_root(ObjectInstance instance)
{
	if (instance == nullptr)
		return;

	for (std::size_t i = 0; i < m_roots.size(); ++i)
	{
		if (m_roots[i].get_memory() != instance.get_memory())
			continue;

		m_roots[i] = m_roots.back();
		m_roots.pop_back();
		return;
	}
}

void GarbageCollector::retain(std::byte* payload)
{
	if (payload == nullptr)
		return;

	ObjectHeader* header = header_of(payload);
	if (header->is_stack_pinned())
		return;

	header->add_reference_count(1);
}

void GarbageCollector::release(std::byte* payload)
{
	if (payload == nullptr)
		return;

	ObjectHeader* header = header_of(payload);
	if (header->is_stack_pinned())
		return;

	header->subtract_reference_count();
	if (header->get_reference_count() != 0)
		return;

	// already queued: the pass owns its fate, and enqueuing it twice would put the
	// same payload in the table twice
	if (header->is_listed_in_zct())
		return;

	if (m_reconciling || header->shape == nullptr)
	{
		header->control |= ObjectHeader::LISTED_IN_ZCT;
		m_zeroCountTable.push_back(payload);
		return;
	}

	m_eager.push_back(payload);
	drain_eager();
}

void GarbageCollector::collect_root_payloads(RootBuffer& roots) const
{
	for (CallStackFrame* frame = m_frameHead; frame != nullptr; frame = frame->get_active_next())
	{
		// only the frame's own slots are roots: they hold the objects the running
		// code reaches without a heap field in between
		frame->for_each_local([&roots](ObjectInstance value)
		{
			if (value.get_memory() != nullptr)
				roots.push_back(value.get_memory());
		});

		frame->for_each_live_entry([&roots](const FrameEntryView& view)
		{
			if (view.isReferenceStorage)
			{
				std::byte* pointer = nullptr;
				std::memcpy(&pointer, view.payloadAddress, sizeof(std::byte*));
				if (pointer != nullptr)
					roots.push_back(pointer);
				return;
			}

			// an inline entry is the object itself and carries its own header
			roots.push_back(view.payloadAddress);
		});

		if (frame->get_return_entry() != nullptr)
			roots.push_back(frame->get_return_entry());

		if (frame->get_return_slot().get_memory() != nullptr)
			roots.push_back(frame->get_return_slot().get_memory());

		if (frame->get_current_exception().get_memory() != nullptr)
			roots.push_back(frame->get_current_exception().get_memory());
	}

	for (const auto& [key, storage] : m_statics)
	{
		if (storage.shape == nullptr)
			continue;

		std::byte* pointer = nullptr;
		std::memcpy(&pointer, storage.storage, sizeof(std::byte*));
		if (pointer != nullptr)
			roots.push_back(pointer);
	}

	for (const auto& [key, instance] : m_internedStrings)
	{
		if (instance.get_memory() != nullptr)
			roots.push_back(instance.get_memory());
	}

	for (const ObjectInstance& pinned : m_pinned)
	{
		if (pinned.get_memory() != nullptr)
			roots.push_back(pinned.get_memory());
	}

	for (const ObjectInstance& root : m_roots)
	{
		if (root.get_memory() != nullptr)
			roots.push_back(root.get_memory());
	}
}

bool GarbageCollector::is_reachable(std::byte* payload)
{
	if (payload == nullptr)
		return false;

	// the same roots and the same expansion the pass performs, for one object: a heap
	// object stops the walk because its children are held by their own counts, while
	// frame-resident storage owns nothing and has to be followed. The walk is a
	// breadth-first cursor over one inline buffer, so nothing recurses and the common
	// case never touches the heap
	RootBuffer work;
	RootBuffer marks;
	collect_root_payloads(work);

	bool found = false;
	for (std::size_t cursor = 0; (cursor < work.size()) && !found; ++cursor)
	{
		std::byte* current = work[cursor];
		if (current == nullptr)
			continue;

		if (current == payload)
		{
			found = true;
			break;
		}

		ObjectHeader* header = header_of(current);
		if (header->is_marked())
			continue;

		header->control |= ObjectHeader::MARKED;
		marks.push_back(current);

		if (!header->is_stack_pinned())
			continue;

		for_each_reference_slot(header->shape, current, [&work](std::byte* child)
		{
			if (child != nullptr)
				work.push_back(child);
		});
	}

	for (std::size_t i = 0; i < marks.size(); ++i)
		header_of(marks[i])->control &= ~ObjectHeader::MARKED;

	return found;
}

void GarbageCollector::drain_eager()
{
	if (m_drainingEager)
		return;

	m_drainingEager = true;

	while (!m_eager.empty())
	{
		std::byte* payload = m_eager.back();
		m_eager.pop_back();

		ObjectHeader* header = header_of(payload);
		if (header->get_reference_count() != 0 || header->is_stack_pinned() || header->is_listed_in_zct())
			continue;

		// a frame slot or a frame-resident field keeps it alive without a count, so the
		// object is not garbage yet and nothing may run on it
		if (is_reachable(payload))
			continue;

		const TypeShape* shape = header->shape;
		MethodSymbol* dropMethod = shape != nullptr ? shape->get_drop_method() : nullptr;
		if (dropMethod != nullptr && !header->is_finalized() && m_finalizerRunner != nullptr)
		{
			// the run has to see the object alive and may store it somewhere, so the
			// checks are repeated afterwards; m_reconciling keeps an allocation made by
			// the run from starting a pass over a half-freed set
			const bool wasReconciling = m_reconciling;
			m_reconciling = true;
			m_finalizerRunner(m_finalizerContext, payload);
			m_reconciling = wasReconciling;

			if (header->get_reference_count() != 0 || header->is_listed_in_zct())
				continue;

			// storing it from the run is resurrection, and an uncounted slot can hold it
			// too: either way it is not ours to free
			if (is_reachable(payload))
				continue;
		}

		if (header->is_young())
		{
			// the young table still names this block and the graduation step is what
			// frees what it names, so the storage is handed to that pass while the drop
			// above has already run
			header->control |= ObjectHeader::LISTED_IN_ZCT;
			m_zeroCountTable.push_back(payload);
			continue;
		}

		release_children(payload, shape);
		destroy_object(payload);
	}

	m_drainingEager = false;
}

void GarbageCollector::register_weak_slot(std::byte* address, std::byte* target)
{
	if (address == nullptr)
		return;

	forget_weak_slot(reinterpret_cast<std::byte**>(address));

	if (target == nullptr)
		return;

	m_weakSlots[target].push_back(reinterpret_cast<std::byte**>(address));
	m_weakOwners.emplace(reinterpret_cast<std::byte**>(address), target);
}

void GarbageCollector::forget_weak_slot(std::byte** address)
{
	if (address == nullptr)
		return;

	auto owner = m_weakOwners.find(address);
	if (owner == m_weakOwners.end())
		return;

	auto slots = m_weakSlots.find(owner->second);
	if (slots != m_weakSlots.end())
	{
		gmt::vector<std::byte**>& registered = slots->second;
		registered.erase(std::remove(registered.begin(), registered.end(), address), registered.end());
		if (registered.empty())
			m_weakSlots.erase(slots);
	}

	m_weakOwners.erase(owner);
}

void GarbageCollector::store_weak_pointer(std::byte* address, std::byte* value)
{
	if (address == nullptr)
		return;

	std::byte* previous = nullptr;
	std::memcpy(&previous, address, sizeof(std::byte*));
	if (previous == value)
		return;

	// the target is not counted; the registration is what lets its reclamation
	// clear this slot, so the two must move together
	register_weak_slot(address, value);
	std::memcpy(address, &value, sizeof(std::byte*));
}

void GarbageCollector::store_pointer(std::byte* address, std::byte* value, bool counted)
{
	std::byte* previous = nullptr;
	std::memcpy(&previous, address, sizeof(std::byte*));
	if (previous == value)
		return;

	// the slot is written before the old value is released: a release can free the
	// object on the spot now, and nothing may still point at it when that happens
	if (counted)
		retain(value);

	std::memcpy(address, &value, sizeof(std::byte*));

	if (counted)
		release(previous);
}

void GarbageCollector::copy_payload(std::byte* destination, std::byte* source, const TypeShape* shape, bool counted)
{
	if (destination == nullptr || source == nullptr || shape == nullptr || destination == source)
		return;

	// what the destination held is captured first, then the source's slots are counted,
	// then the body is copied, and only then are the old values released: a release can
	// now free an object on the spot, and the destination must not still point at it
	// a copied body rarely holds more than a couple of references, so the old values
	// stay in an inline buffer
	gmt::small_vector<std::byte*, 8> previous;
	if (counted)
	{
		for_each_reference_slot(shape, destination, [&previous](std::byte* child)
		{
			if (child != nullptr)
				previous.push_back(child);
		});

		for_each_reference_slot(shape, source, [this](std::byte* child) { retain(child); });
	}

	std::memcpy(destination, source, shape->get_size());

	for (std::size_t i = 0; i < previous.size(); ++i)
		release(previous[i]);

	// a copied weak field observes the same target from its new address
	for (std::size_t i = 0; i < shape->get_slot_count(); ++i)
	{
		const TypeShape::SlotInfo& slot = shape->get_slot(static_cast<std::uint32_t>(i));
		if (!slot.isWeak)
			continue;

		std::byte* target = nullptr;
		std::memcpy(&target, destination + slot.offset, sizeof(std::byte*));
		register_weak_slot(destination + slot.offset, target);
	}
}

void GarbageCollector::mark_stack_value(std::byte* payload)
{
	if (payload == nullptr)
		return;

	ObjectHeader* header = header_of(payload);
	if (header->is_marked())
		return;

	header->control |= ObjectHeader::MARKED;

	if (!header->is_stack_pinned())
	{
		// a heap object keeps its children alive through their own counts, so the
		// walk stops here; the mark only decides which table entries survive
		m_markedHeap.push_back(payload);
		return;
	}

	// a frame-resident object owns no counts: its fields are kept alive by this
	// very scan, so the walk follows them
	m_markedStack.push_back(payload);
	for_each_reference_slot(header->shape, payload, [this](std::byte* child) { mark_stack_value(child); });
}

void GarbageCollector::mark_roots()
{
	RootBuffer roots;
	collect_root_payloads(roots);

	for (std::size_t i = 0; i < roots.size(); ++i)
		mark_stack_value(roots[i]);
}

void GarbageCollector::clear_marks()
{
	for (std::byte* payload : m_markedHeap)
		header_of(payload)->control &= ~ObjectHeader::MARKED;

	for (std::byte* payload : m_markedStack)
		header_of(payload)->control &= ~ObjectHeader::MARKED;

	m_markedHeap.clear();
	m_markedStack.clear();
}

void GarbageCollector::release_children(std::byte* payload, const TypeShape* shape)
{
	for_each_reference_slot(shape, payload, [this](std::byte* child) { release(child); });
}

void GarbageCollector::destroy_object(std::byte* payload)
{
	ObjectHeader* header = header_of(payload);
	const std::size_t totalBytes = object_bytes(header->payloadBytes);

	// every weak field that observes this object is cleared first: the storage is
	// about to be reused, so a stale pointer would silently become a live one
	auto observers = m_weakSlots.find(payload);
	if (observers != m_weakSlots.end())
	{
		gmt::vector<std::byte**> addresses = std::move(observers->second);
		m_weakSlots.erase(observers);

		for (std::byte** address : addresses)
		{
			m_weakOwners.erase(address);
			std::byte* cleared = nullptr;
			std::memcpy(address, &cleared, sizeof(std::byte*));
		}
	}

	if (m_stats.liveObjects > 0)
		--m_stats.liveObjects;

	m_stats.liveBytes = totalBytes <= m_stats.liveBytes ? m_stats.liveBytes - totalBytes : 0;

	m_slab.deallocate(reinterpret_cast<std::byte*>(header), totalBytes);
}

void GarbageCollector::set_finalizer_runner(FinalizerRunner runner, void* context)
{
	m_finalizerRunner = runner;
	m_finalizerContext = context;
}

void GarbageCollector::reconcile()
{
	if (m_reconciling)
		return;

	m_reconciling = true;
	++m_stats.totalCollections;

	mark_roots();

	// the table is walked as a growing queue: freeing an object can drop its
	// children to zero, and those entries join the tail of the same pass
	std::size_t write = 0;
	for (std::size_t read = 0; read < m_zeroCountTable.size(); ++read)
	{
		std::byte* payload = m_zeroCountTable[read];
		ObjectHeader* header = header_of(payload);

		if (header->get_reference_count() > 0)
		{
			// a field adopted it again before this pass reached it: it leaves the
			// table, but its mark must survive the rest of the pass in case the
			// same cascade drops it back to zero and re-queues it below
			header->control &= ~ObjectHeader::LISTED_IN_ZCT;
			continue;
		}

		if (header->is_marked())
		{
			// a frame slot still holds it: it stays queued for the next pass
			header->control &= ~ObjectHeader::MARKED;
			m_zeroCountTable[write++] = payload;
			continue;
		}

		// a type that declares a drop is finalized before its storage is reused; the
		// object stays in the table so the run itself keeps it alive
		const MethodSymbol* dropMethod = nullptr;
		if (header->shape != nullptr)
			dropMethod = header->shape->get_drop_method();

		if (dropMethod != nullptr && !header->is_finalized())
		{
			m_finalizers.push_back(payload);
			m_zeroCountTable[write++] = payload;
			continue;
		}

		release_children(payload, header->shape);
		destroy_object(payload);
	}

	m_zeroCountTable.resize(write);

	// the objects born during this pass graduate to free candidates: they survived a
	// full pass, so anything that was going to store them had the chance to. One that
	// an eager release already queued keeps its entry
	for (std::byte* payload : m_youngTable)
	{
		ObjectHeader* header = header_of(payload);
		header->clear_young();

		if (header->is_listed_in_zct())
			continue;

		header->control |= ObjectHeader::LISTED_IN_ZCT;
		m_zeroCountTable.push_back(payload);
	}

	m_youngTable.clear();
	clear_marks();

	m_schedule.liveObjectsAtReconcile = m_stats.liveObjects;
	m_schedule.liveBytesAtReconcile = m_stats.liveBytes;
	m_schedule.allocationsSinceReconcile = 0;
	m_schedule.bytesSinceReconcile = 0;

	// the walk is over, so a drop may allocate and store freely; m_reconciling stays
	// set, which turns such a collection request into a no-op instead of a nested pass
	if (!m_finalizers.empty())
	{
		gmt::vector<std::byte*> pending = std::move(m_finalizers);
		m_finalizers.clear();

		if (m_finalizerRunner != nullptr)
		{
			for (std::byte* payload : pending)
				m_finalizerRunner(m_finalizerContext, payload);
		}
	}

	m_reconciling = false;
}

void GarbageCollector::terminate()
{
	m_zeroCountTable.clear();
	m_youngTable.clear();
	m_markedHeap.clear();
	m_markedStack.clear();
	m_eager.clear();

	m_slab.release_all();

	for (auto& [key, storage] : m_statics)
		gmt::mem_free(storage.storage);

	m_weakSlots.clear();
	m_weakOwners.clear();
	m_statics.clear();
	m_internedStrings.clear();
	m_pinned.clear();
	m_roots.clear();
	m_stats.liveObjects = 0;
	m_stats.liveBytes = 0;
	m_frameHead = nullptr;
}

std::size_t GarbageCollector::get_instance_count() const
{
	return m_stats.liveObjects;
}

std::size_t GarbageCollector::get_total_allocations() const
{
	return m_stats.totalAllocations;
}

std::size_t GarbageCollector::get_total_allocated_bytes() const
{
	return m_stats.totalAllocatedBytes;
}

std::size_t GarbageCollector::get_total_collections() const
{
	return m_stats.totalCollections;
}

std::size_t GarbageCollector::get_zero_count_size() const
{
	return m_zeroCountTable.size() + m_youngTable.size();
}

std::size_t GarbageCollector::get_live_object_bytes() const
{
	return m_stats.liveBytes;
}
