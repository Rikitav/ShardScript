#pragma once
#include <shard/Definitions.hpp>

#include <shard/pragmatic/FrameLayout.hpp>
#include <shard/pragmatic/PragmaticModel.hpp>
#include <shard/pragmatic/TypeShape.hpp>

#include <shard/runtime/ObjectHeader.hpp>
#include <shard/runtime/ObjectInstance.hpp>

#include <shard/semantic/SemanticModel.hpp>
#include <shard/semantic/symbols/MethodSymbol.hpp>

#include <gmt/Containers.hpp>
#include <gmt/Ref.hpp>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace shard
{
	// ---- forward declarations --------------------------------------------------

	/// <summary>
	/// The collector keeps frames in an intrusive list and reads their slots, so it needs this
	/// header; the declaration stays here because that is a genuine cycle.
	/// </summary>
	class GarbageCollector;

	// ---- frame value types -----------------------------------------------------

	/// <summary>
	/// Why a frame stopped running: it returned, it raised, or it is waiting on a task.
	/// </summary>
	enum class InterruptionReason
	{
		None,
		ValueReturned,
		ExceptionRaised,
		Awaiting
	};

	/// <summary>
	/// One catch region: where its handler starts, and the stack depths to restore when unwinding
	/// enters it.
	/// </summary>
	struct ExceptionHandlerRecord
	{
		std::size_t handlerOffset;
		std::size_t deferStackBase;
		std::size_t evalDepthBase;
	};

	/// <summary>
	/// How one eval entry is stored: either the value itself sits in the entry, or the entry holds
	/// a pointer to it.
	/// </summary>
	struct FrameEntryView
	{
		const TypeShape* shape;
		bool isReferenceStorage;
		std::byte* payloadAddress;
	};

	/// <summary>
	/// Free lists of frame blocks, one per size class, so a call and its locals are carved from
	/// recycled storage instead of the heap.
	/// </summary>
	class SHARD_API FrameBlockPool
	{
		// ---- fields ------------------------------------------------------------

		static constexpr std::size_t MaxClasses = 32;
		std::byte* m_heads[MaxClasses] = {};

		// ---- methods -----------------------------------------------------------

		static std::size_t class_of(std::size_t bytes);

	public:
		// ---- ctors -------------------------------------------------------------

		FrameBlockPool() = default;
		~FrameBlockPool();

		FrameBlockPool(const FrameBlockPool&) = delete;
		FrameBlockPool& operator=(const FrameBlockPool&) = delete;

		// ---- methods -----------------------------------------------------------

		std::byte* acquire(std::size_t bytes);
		void release(std::byte* block, std::size_t bytes);
		void release_all();
	};

	/// <summary>
	/// One call in flight: the method it runs, the block it was given, its eval stack, its locals,
	/// its return storage and its unwinding state. Frames are chained twice, along the call stack
	/// and along the collector's list of active frames.
	/// </summary>
	class SHARD_API CallStackFrame
	{
		// ---- types -------------------------------------------------------------

		/// <summary>
		/// One local or argument slot, and the storage behind it.
		/// </summary>
		struct LocalSlot
		{
			const TypeShape* shape = nullptr;
			std::byte* dataAddress = nullptr;
			bool isNullable = false;
			bool isOpen = false; // names a type parameter: the stored value owns the shape
		};

		// ---- fields ------------------------------------------------------------

		// ---- links -------------------------------------------------------------

		MethodSymbol* m_method = nullptr;
		CallStackFrame* m_previous = nullptr;
		GarbageCollector* m_collector = nullptr;

		CallStackFrame* m_activePrevious = nullptr;
		CallStackFrame* m_activeNext = nullptr;

		// ---- eval stack --------------------------------------------------------

		std::byte* m_evalRegion = nullptr;
		std::size_t m_evalStride = 0;
		std::uint32_t m_evalCapacity = 0;
		std::uint32_t m_evalDepth = 0;

		// ---- locals ------------------------------------------------------------

		LocalSlot* m_localSlots = nullptr;
		std::byte** m_variableSlots = nullptr;
		std::uint16_t m_localCount = 0;
		std::uint16_t m_argumentCount = 0;
		std::uint16_t m_variableCount = 0;
		std::byte* m_localsRegion = nullptr;

		// ---- return ------------------------------------------------------------

		const TypeShape* m_returnShape = nullptr;
		std::byte* m_returnEntry = nullptr;
		ObjectInstance m_returnSlot;

		// ---- code --------------------------------------------------------------

		const FrameLayout* m_layout = nullptr;
		std::size_t m_blockBytes = 0;
		std::size_t m_instructionPointer = 0;
		InterruptionReason m_interruption = InterruptionReason::None;

		// ---- unwinding ---------------------------------------------------------

		ObjectInstance m_currentException;
		gmt::vector<std::size_t> m_deferStack;
		gmt::vector<ExceptionHandlerRecord> m_exceptionHandlers;

		// ---- async -------------------------------------------------------------

		std::uint32_t m_pendingChildren = 0;
		std::byte* m_asyncState = nullptr;
		std::byte* m_awaitedState = nullptr;
		bool m_suspendedAtReturn = false;
		bool m_runnable = false;

		// ---- ctors -------------------------------------------------------------

		CallStackFrame() = default;

		// ---- methods -----------------------------------------------------------

		SHARD_FORCE_INLINE FrameEntryView entry_view(std::byte* entry) const
		{
			return peek_entry(entry);
		}

		SHARD_FORCE_INLINE std::byte* entry_at(std::size_t depth) const
		{
			return m_evalRegion + m_evalStride * depth;
		}

		/// <summary>
		/// Materializes a slot whose storage has to come from the collector.
		/// </summary>
		std::byte* allocate_local_cell(std::uint16_t slot);

	public:
		// ---- fields ------------------------------------------------------------

		/// <summary>
		/// The eval region reserves one ObjectHeader per entry, so the entry header and the header
		/// of the value it holds are the same bytes.
		/// </summary>
		static constexpr std::size_t EntryHeaderSize = OBJECT_HEADER_BYTES;

		// ---- ctors -------------------------------------------------------------

		CallStackFrame(const CallStackFrame&) = delete;
		CallStackFrame& operator=(const CallStackFrame&) = delete;

		// ---- methods -----------------------------------------------------------

		// ---- lifetime ----------------------------------------------------------

		static CallStackFrame* create(MethodSymbol* method, const FrameLayout* layout, SemanticModel& model, PragmaticModel& pragmatic, CallStackFrame* previous, GarbageCollector* collector = nullptr, std::byte* externalReturnDestination = nullptr, std::size_t externalReturnPayload = 0, FrameBlockPool* pool = nullptr);
		static void destroy(CallStackFrame* frame, FrameBlockPool* pool = nullptr);

		// ---- links -------------------------------------------------------------

		SHARD_FORCE_INLINE MethodSymbol* get_method() const { return m_method; }
		SHARD_FORCE_INLINE CallStackFrame* get_previous() const { return m_previous; }

		SHARD_FORCE_INLINE CallStackFrame* get_active_previous() const { return m_activePrevious; }
		SHARD_FORCE_INLINE CallStackFrame* get_active_next() const { return m_activeNext; }
		SHARD_FORCE_INLINE void set_active_previous(CallStackFrame* frame) { m_activePrevious = frame; }
		SHARD_FORCE_INLINE void set_active_next(CallStackFrame* frame) { m_activeNext = frame; }

		// ---- code --------------------------------------------------------------

		SHARD_FORCE_INLINE std::size_t get_instruction_pointer() const { return m_instructionPointer; }
		SHARD_FORCE_INLINE void set_instruction_pointer(std::size_t offset) { m_instructionPointer = offset; }

		SHARD_FORCE_INLINE InterruptionReason get_interruption() const { return m_interruption; }
		SHARD_FORCE_INLINE void set_interruption(InterruptionReason reason) { m_interruption = reason; }

		// ---- unwinding ---------------------------------------------------------

		SHARD_FORCE_INLINE ObjectInstance get_current_exception() const { return m_currentException; }
		SHARD_FORCE_INLINE void set_current_exception(ObjectInstance value) { m_currentException = value; }

		SHARD_FORCE_INLINE gmt::vector<std::size_t>& get_defer_stack() { return m_deferStack; }
		SHARD_FORCE_INLINE gmt::vector<ExceptionHandlerRecord>& get_exception_handlers() { return m_exceptionHandlers; }

		// ---- eval stack --------------------------------------------------------

		SHARD_FORCE_INLINE static FrameEntryView peek_entry(std::byte* entry)
		{
			const auto* objectHeader = reinterpret_cast<const ObjectHeader*>(entry);

			FrameEntryView view{};
			view.shape = objectHeader->shape;
			view.isReferenceStorage = (objectHeader->control & ObjectHeader::ENTRY_TAG) != 0;
			view.payloadAddress = entry + EntryHeaderSize;
			return view;
		}

		SHARD_FORCE_INLINE void push_entry(const TypeShape* shape, bool isReferenceStorage, const void* payload, std::size_t payloadBytes)
		{
			if (m_evalDepth >= m_evalCapacity)
				throw std::overflow_error("eval stack overflow");

			std::byte* entry = entry_at(m_evalDepth);

			// the entry header doubles as the header of the value it holds; the region is frame
			// storage, so nothing here is ever reference counted
			auto* objectHeader = reinterpret_cast<ObjectHeader*>(entry);
			objectHeader->shape = shape;
			objectHeader->control = ObjectHeader::STACK_PINNED
				| (isReferenceStorage ? ObjectHeader::ENTRY_TAG : 0u);
			objectHeader->payloadBytes = static_cast<std::uint32_t>(payloadBytes);

			if (payloadBytes > 0)
				std::memcpy(entry + EntryHeaderSize, payload, payloadBytes);

			++m_evalDepth;
		}

		SHARD_FORCE_INLINE ObjectInstance pop_entry()
		{
			if (m_evalDepth == 0)
				throw std::underflow_error("eval stack underflow");

			--m_evalDepth;
			FrameEntryView view = entry_view(entry_at(m_evalDepth));
			if (view.isReferenceStorage)
			{
				std::byte* pointer;
				std::memcpy(&pointer, view.payloadAddress, sizeof(std::byte*));
				return ObjectInstance(view.shape, pointer, m_collector);
			}

			return ObjectInstance(view.shape, view.payloadAddress, m_collector);
		}

		SHARD_FORCE_INLINE ObjectInstance peek_entry() const
		{
			if (m_evalDepth == 0)
				throw std::underflow_error("eval stack underflow");

			FrameEntryView view = entry_view(entry_at(static_cast<std::size_t>(m_evalDepth) - 1));
			if (view.isReferenceStorage)
			{
				std::byte* pointer;
				std::memcpy(&pointer, view.payloadAddress, sizeof(std::byte*));
				return ObjectInstance(view.shape, pointer, m_collector);
			}

			return ObjectInstance(view.shape, view.payloadAddress, m_collector);
		}

		SHARD_FORCE_INLINE ObjectInstance peek_entry_at(std::size_t depthFromTop) const
		{
			if (depthFromTop >= m_evalDepth)
				throw std::underflow_error("eval stack underflow");

			FrameEntryView view = entry_view(entry_at(static_cast<std::size_t>(m_evalDepth) - 1 - depthFromTop));
			if (view.isReferenceStorage)
			{
				std::byte* pointer;
				std::memcpy(&pointer, view.payloadAddress, sizeof(std::byte*));
				return ObjectInstance(view.shape, pointer, m_collector);
			}

			return ObjectInstance(view.shape, view.payloadAddress, m_collector);
		}

		SHARD_FORCE_INLINE std::size_t get_eval_depth() const
		{
			return m_evalDepth;
		}

		SHARD_FORCE_INLINE void reset_eval_depth(std::size_t depth)
		{
			m_evalDepth = static_cast<std::uint32_t>(depth);
		}

		// ---- locals ------------------------------------------------------------

		SHARD_FORCE_INLINE std::uint16_t get_argument_count() const { return m_argumentCount; }
		SHARD_FORCE_INLINE std::uint16_t get_variable_count() const { return m_variableCount; }
		SHARD_FORCE_INLINE std::uint16_t get_local_count() const { return m_localCount; }

		SHARD_FORCE_INLINE ObjectInstance get_local(std::uint16_t slot) const
		{
			return ObjectInstance(m_localSlots[slot].shape, m_variableSlots[slot], m_collector);
		}

		SHARD_FORCE_INLINE void set_local(std::uint16_t slot, ObjectInstance value)
		{
			if (slot >= m_localCount)
				throw std::runtime_error("local slot index is out of range");

			LocalSlot& local = m_localSlots[slot];
			if (value.get_shape() != nullptr && (local.shape == nullptr || local.isOpen))
				local.shape = value.get_shape();

			if (local.shape == nullptr || local.shape->is_reference())
			{
				m_variableSlots[slot] = value.get_memory();
				return;
			}

			if (value == nullptr)
			{
				m_variableSlots[slot] = nullptr;
				return;
			}

			std::byte* destination = local.dataAddress;
			if (destination == nullptr)
				destination = m_variableSlots[slot];

			if (destination == nullptr)
				destination = allocate_local_cell(slot);

			m_variableSlots[slot] = destination;
			std::memcpy(destination, value.get_memory(), local.shape->get_size());
		}

		/// <summary>
		/// An argument slot keeps the shape of the value the caller passed: the declared parameter
		/// type is only a static view, and native code reads the argument as the object it truly is.
		/// </summary>
		SHARD_FORCE_INLINE void set_argument(std::uint16_t slot, ObjectInstance value)
		{
			if (slot >= m_localCount)
				throw std::runtime_error("local slot index is out of range");

			LocalSlot& local = m_localSlots[slot];
			if (local.shape == nullptr || local.shape->is_reference())
			{
				const TypeShape* concrete = value.get_concrete_shape();
				if (concrete != nullptr)
					local.shape = concrete;

				m_variableSlots[slot] = value.get_memory();
				return;
			}

			// a value argument with no storage of its own stays in the caller's
			if (value == nullptr || local.dataAddress == nullptr)
			{
				m_variableSlots[slot] = value.get_memory();
				return;
			}

			std::memcpy(local.dataAddress, value.get_memory(), local.shape->get_size());
			m_variableSlots[slot] = local.dataAddress;
		}

		SHARD_FORCE_INLINE void push_local(std::uint16_t slot)
		{
			const LocalSlot& local = m_localSlots[slot];
			std::byte* pointer = m_variableSlots[slot];
			if (pointer == nullptr || local.shape == nullptr || local.shape->is_reference())
			{
				push_entry(local.shape, true, &pointer, sizeof(std::byte*));
				return;
			}

			push_entry(local.shape, false, pointer, local.shape->get_size());
		}

		ObjectInstance get_local_address(std::uint16_t slot);
		ObjectInstance ensure_local_storage(std::uint16_t slot);
		FrameEntryView get_local_view(std::uint16_t slot) const;
		std::byte* get_local_entry(std::uint16_t slot) const;

		// ---- return ------------------------------------------------------------

		void complete_return(ObjectInstance value);
		void set_return_result(ObjectInstance value);

		/// <summary>
		/// Writes a scalar result: straight into the frame's storage, or into a cell when the
		/// declared return type is open and carries no storage.
		/// </summary>
		void write_return(const TypeShape* shape, const void* payload, std::size_t bytes);

		FrameEntryView get_return_view() const;

		SHARD_FORCE_INLINE ObjectInstance get_return_slot() const { return m_returnSlot; }
		SHARD_FORCE_INLINE ObjectInstance get_return_destination() const { return ObjectInstance(m_returnShape, m_returnEntry, m_collector); }
		SHARD_FORCE_INLINE std::byte* get_return_entry() const { return m_returnEntry; }
		SHARD_FORCE_INLINE std::size_t get_return_payload_bytes() const { return m_returnShape != nullptr ? m_returnShape->get_size() : 0; }

		// ---- async -------------------------------------------------------------

		SHARD_FORCE_INLINE std::uint32_t get_pending_children() const { return m_pendingChildren; }
		SHARD_FORCE_INLINE void increment_pending_children() { ++m_pendingChildren; }
		SHARD_FORCE_INLINE void decrement_pending_children() { if (m_pendingChildren > 0) --m_pendingChildren; }

		SHARD_FORCE_INLINE std::byte* get_async_state() const { return m_asyncState; }
		SHARD_FORCE_INLINE void set_async_state(std::byte* state) { m_asyncState = state; }

		SHARD_FORCE_INLINE std::byte* get_awaited_state() const { return m_awaitedState; }
		SHARD_FORCE_INLINE void set_awaited_state(std::byte* state) { m_awaitedState = state; }

		SHARD_FORCE_INLINE bool get_suspended_at_return() const { return m_suspendedAtReturn; }
		SHARD_FORCE_INLINE void set_suspended_at_return(bool value) { m_suspendedAtReturn = value; }

		SHARD_FORCE_INLINE bool get_is_runnable() const { return m_runnable; }
		SHARD_FORCE_INLINE void set_is_runnable(bool value) { m_runnable = value; }

		// ---- traversal ---------------------------------------------------------

		template<typename F>
		void for_each_live_entry(F&& visitor)
		{
			for (std::uint32_t i = 0; i < m_evalDepth; ++i)
			{
				FrameEntryView view = entry_view(entry_at(i));
				if (view.shape != nullptr)
					visitor(view);
			}
		}

		template<typename F>
		void for_each_local(F&& visitor) const
		{
			for (std::size_t i = 0; i < m_localCount; ++i)
				visitor(get_local(static_cast<std::uint16_t>(i)));
		}
	};
}