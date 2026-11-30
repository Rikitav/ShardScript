#pragma once
#include <shard/Definitions.hpp>

#include <shard/runtime/ObjectHeader.hpp>
#include <shard/runtime/ObjectInstance.hpp>

#include <gmt/Containers.hpp>
#include <gmt/Ref.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace shard
{
	class TypeShape;
	class FieldSymbol;
	class SemanticModel;
	class PragmaticModel;
	class CallStackFrame;
	class StructSymbol;

	// Intrusive size-class pool. Free slots thread a linked list through their own
	// first bytes, so both directions are O(1) and need no per-slot metadata;
	// requests above the largest class go straight to the system allocator.
	class SHARD_API SlabAllocator
	{
	public:
		static constexpr std::size_t Granularity = 16;
		static constexpr std::size_t MaxClassBytes = 512;
		static constexpr std::size_t ClassCount = MaxClassBytes / Granularity;
		static constexpr std::size_t PageBytes = 64 * 1024;

		SlabAllocator() = default;
		~SlabAllocator();

		SlabAllocator(const SlabAllocator&) = delete;
		SlabAllocator& operator=(const SlabAllocator&) = delete;

		std::byte* allocate(std::size_t bytes);
		void deallocate(std::byte* block, std::size_t bytes);
		void release_all();

		std::size_t get_page_count() const { return m_pageCount; }
		std::size_t get_mapped_bytes() const { return m_mappedBytes; }

		static std::size_t class_of(std::size_t bytes);

	private:
		struct Page
		{
			Page* next;
			std::size_t bytes;
		};

		struct FreeClass
		{
			std::byte* head = nullptr;
		};

		FreeClass m_classes[ClassCount];
		Page* m_pages = nullptr;
		std::size_t m_pageCount = 0;
		std::size_t m_mappedBytes = 0;

		std::byte* refill(std::size_t classIndex);
	};

	class SHARD_API GarbageCollector
	{
	public:
		// the unified object header; kept under its historical name for the
		// generated C surface
		using GcHeader = ObjectHeader;

	private:
		struct StaticStorage
		{
			const TypeShape* shape;
			std::byte* storage;
		};

		SemanticModel& m_model;
		PragmaticModel& m_pragmatic;

		SlabAllocator m_slab;

		// zero count table: every object whose heap-field reference count reached
		// zero, reconciled against the frame slots before anything is reclaimed
		gmt::vector<std::byte*> m_zeroCountTable;

		// Objects born since the last reconcile: they survive one full pass, which is what
		// makes "allocate, then fill" safe even though the store may reconcile.
		gmt::vector<std::byte*> m_youngTable;

		// a re-entrant pass would walk a table this one is still compacting
		bool m_reconciling = false;

		// objects whose type declares a drop: retained with FINALIZED set, then handed
		// to the runner once the sweep is done
		gmt::vector<std::byte*> m_finalizers;
		void (*m_finalizerRunner)(void* context, std::byte* payload) = nullptr;
		void* m_finalizerContext = nullptr;

		bool m_stressMode = false;

		// active VM frames as an intrusive list, so activation and unwind are O(1)
		CallStackFrame* m_frameHead = nullptr;

		// weak slots by target: when the target is reclaimed, every slot that
		// observes it is cleared, which is what keeps a graph cycle collectable
		gmt::unordered_map<std::byte*, gmt::vector<std::byte**>> m_weakSlots;
		gmt::unordered_map<std::byte**, std::byte*> m_weakOwners;

		gmt::unordered_map<std::size_t, StaticStorage> m_statics;
		gmt::map<gmt::wstring, ObjectInstance, std::less<>> m_internedStrings;
		gmt::vector<ObjectInstance> m_pinned;
		gmt::vector<ObjectInstance> m_roots;

		// reachability marks collected during a reconcile and cleared once it ends
		gmt::vector<std::byte*> m_markedHeap;
		gmt::vector<std::byte*> m_markedStack;

		std::size_t m_liveObjects = 0;
		std::size_t m_liveBytes = 0;

		// the heap size the schedule is measured against, and the work done since the
		// last pass; both are settled after a pass, so the two ratios are scale free
		std::size_t m_liveObjectsAtReconcile = 0;
		std::size_t m_liveBytesAtReconcile = 0;
		std::size_t m_allocationsSinceReconcile = 0;
		std::size_t m_bytesSinceReconcile = 0;

		std::size_t m_totalAllocations = 0;
		std::size_t m_totalAllocatedBytes = 0;
		std::size_t m_totalCollections = 0;

		ObjectInstance allocate_block(const TypeShape* shape, std::size_t payloadBytes);
		void destroy_object(std::byte* payload);
		void mark_stack_value(std::byte* payload);
		void mark_roots();
		void clear_marks();
		void release_children(std::byte* payload, const TypeShape* shape);

	public:
		GarbageCollector(SemanticModel& model, PragmaticModel& pragmatic);
		~GarbageCollector();

		GarbageCollector(const GarbageCollector&) = delete;
		GarbageCollector& operator=(const GarbageCollector&) = delete;

		ObjectInstance allocate_instance(const TypeShape* shape);
		ObjectInstance allocate_instance(const TypeShape* shape, std::size_t payloadBytes);
		ObjectInstance allocate_array(const TypeShape* arrayShape, const TypeShape* elementShape, std::int64_t length);
		ObjectInstance allocate_array(StructSymbol* elementType, std::int64_t length);
		ObjectInstance allocate_byte_array(std::int64_t length);
		ObjectInstance allocate_string(std::wstring_view value);
		ObjectInstance intern_string(std::wstring_view value);

		ObjectInstance get_static_storage(FieldSymbol* field);

		void register_frame(CallStackFrame* frame);
		void unregister_frame(CallStackFrame* frame);

		void pin(ObjectInstance instance);
		void unpin(std::size_t count);

		// persistent roots for objects whose lifetime the VM tracks outside
		// any frame or static slot (pending task states, continuations)
		void add_root(ObjectInstance instance);
		void remove_root(ObjectInstance instance);

		// Reference counting surface. `store_pointer` is the write barrier: it
		// counts the new value and drops the old one, but only when the container
		// is heap-resident (`counted`), because a stack slot never owns a count.
		void retain(std::byte* payload);
		void release(std::byte* payload);
		void store_pointer(std::byte* address, std::byte* value, bool counted);

		// a weak store writes the pointer without counting it and registers the slot
		// so the target's reclamation can clear it
		void store_weak_pointer(std::byte* address, std::byte* value);
		void forget_weak_slot(std::byte** address);
		void register_weak_slot(std::byte* address, std::byte* target);

		// Copies one object body into another storage, which is how a callee returns
		// a value it built in its own frame: the destination keeps its own header,
		// while the targets of the copied reference fields are counted again.
		void copy_payload(std::byte* destination, std::byte* source, const TypeShape* shape, bool counted);

		// Reconciles the zero count table against the frame slots of every active
		// frame. A pass only decides which queued entries are unreachable; nothing
		// runs on the reclaimed objects, so its schedule is not observable.
		void reconcile();

		// historical name of reconcile, kept for the generated C surface. An explicit
		// collect is expected to be complete, and the youngest generation only becomes a
		// free candidate on the following pass
		void collect()
		{
			reconcile();

			if (!m_youngTable.empty() || !m_zeroCountTable.empty())
				reconcile();
		}

		void terminate();

		std::size_t get_instance_count() const;
		std::size_t get_total_allocations() const;

		// bytes currently mapped for the object pool: the direct measure of how much
		// storage the recycling policy is holding
		std::size_t get_mapped_bytes() const { return m_slab.get_mapped_bytes(); }
		std::size_t get_total_allocated_bytes() const;
		std::size_t get_total_collections() const;
		std::size_t get_zero_count_size() const;
		std::size_t get_live_object_bytes() const;
		bool is_heap_backed(std::byte* payload) const;

		// Reconcile before every allocation. A test switch, not a policy: it exists so
		// a native that keeps a freshly allocated object in a C++ local across an
		// allocating call fails immediately instead of surviving on luck. Nothing an
		// ordinary run can tune, and no effect on what a correct program prints.
		void set_stress_mode(bool enabled) { m_stressMode = enabled; }

		// The drop runner: the collector cannot run script code itself, so it retains
		// the doomed instance and hands it over once the sweep has finished. A drop
		// therefore runs outside the table walk, may allocate, and must not raise.
		using FinalizerRunner = void (*)(void* context, std::byte* payload);
		void set_finalizer_runner(FinalizerRunner runner, void* context);

		// True when the object holding `payload` is heap-resident, so the slots it
		// owns hold reference counts. Frame-resident storage and eval entries are
		// pinned and stay alive through the frame scan instead.
		static bool counts_field_references(std::byte* payload);

		static GcHeader* get_header(std::byte* payload);	};
}
