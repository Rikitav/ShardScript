#pragma once
#include <shard/Definitions.hpp>

#include <shard/pragmatic/PragmaticModel.hpp>
#include <shard/pragmatic/TypeShape.hpp>

#include <shard/runtime/CallStackFrame.hpp>
#include <shard/runtime/ObjectHeader.hpp>
#include <shard/runtime/ObjectInstance.hpp>

#include <shard/semantic/SemanticModel.hpp>
#include <shard/semantic/symbols/FieldSymbol.hpp>
#include <shard/semantic/symbols/StructSymbol.hpp>

#include <gmt/Containers.hpp>
#include <gmt/SmallVector.hpp>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string_view>

namespace shard
{
	/// <summary>
	/// Intrusive size-class pool. Free slots thread a linked list through their own first
	/// bytes, so both directions are O(1) and need no per-slot metadata; requests above the
	/// largest class go straight to the system allocator.
	/// </summary>
	class SHARD_API SlabAllocator
	{
		// ---- types -------------------------------------------------------------

		struct Page
		{
			Page* next;
			std::size_t bytes;
		};

		struct FreeClass
		{
			std::byte* head = nullptr;
		};

		// ---- fields ------------------------------------------------------------

		static constexpr std::size_t Granularity = 16;
		static constexpr std::size_t MaxClassBytes = 512;
		static constexpr std::size_t ClassCount = MaxClassBytes / Granularity;
		static constexpr std::size_t PageBytes = 64 * 1024;

		FreeClass m_classes[ClassCount];
		Page* m_pages = nullptr;
		std::size_t m_pageCount = 0;
		std::size_t m_mappedBytes = 0;

		// ---- methods -----------------------------------------------------------

		std::byte* refill(std::size_t classIndex);

	public:
		// ---- ctors -------------------------------------------------------------

		SlabAllocator() = default;
		~SlabAllocator();

		SlabAllocator(const SlabAllocator&) = delete;
		SlabAllocator& operator=(const SlabAllocator&) = delete;

		// ---- methods -----------------------------------------------------------

		std::byte* allocate(std::size_t bytes);
		void deallocate(std::byte* block, std::size_t bytes);
		void release_all();

		std::size_t get_page_count() const { return m_pageCount; }
		std::size_t get_mapped_bytes() const { return m_mappedBytes; }

		static std::size_t class_of(std::size_t bytes);
	};

	/// <summary>
	/// Owns every runtime object. A release that reaches zero frees it on the spot unless a root still reaches
	/// it; the rest is settled by a pass over the zero count table, so the schedule is not observable. Frame
	/// slots, statics, pinned values and frame-resident storage are roots, not owners; drops run after the walk.
	/// </summary>
	class SHARD_API GarbageCollector
	{
		// ---- types -------------------------------------------------------------

		/// <summary>
		/// A static belongs to a field and to the shape its declared type resolves to, so one
		/// field read through two shapes keeps two slots instead of sharing whatever the first
		/// access created.
		/// </summary>
		struct StaticKey
		{
			const FieldSymbol* field = nullptr;
			const TypeShape* shape = nullptr;
			bool isPointer = true;

			bool operator==(const StaticKey& other) const = default;
		};

		/// <summary>
		/// Mixes the two key addresses rather than concatenating them: a field is usually far
		/// from its shape, and either one alone would otherwise pick the bucket.
		/// </summary>
		struct StaticKeyHash
		{
			std::size_t operator()(const StaticKey& key) const noexcept
			{
				const std::size_t field = std::hash<const void*>{}(key.field);
				const std::size_t shape = std::hash<const void*>{}(key.shape);
				const std::size_t mixed = field ^ (shape + 0x9E3779B97F4A7C15ull + (field << 6) + (field >> 2));
				return mixed ^ (key.isPointer ? 1ull : 0ull);
			}
		};

		/// <summary>
		/// The slot one static field owns: inline value bytes for non-nullable primitives,
		/// or an 8-byte GC-traced pointer slot for references and nullable scalars.
		/// </summary>
		struct StaticStorage
		{
			const TypeShape* shape;
			std::byte* storage;
			bool isPointer = true;
		};

		/// <summary>
		/// What a run reports: the heap it is holding and the work it has done.
		/// </summary>
		struct Stats
		{
			std::size_t liveObjects = 0;
			std::size_t liveBytes = 0;
			std::size_t totalAllocations = 0;
			std::size_t totalAllocatedBytes = 0;
			std::size_t totalCollections = 0;
		};

		/// <summary>
		/// When the next pass is due: the heap size it is measured against, and the work done
		/// since the last one, so the two ratios stay scale free.
		/// </summary>
		struct Schedule
		{
			std::size_t liveObjectsAtReconcile = 0;
			std::size_t liveBytesAtReconcile = 0;
			std::size_t allocationsSinceReconcile = 0;
			std::size_t bytesSinceReconcile = 0;
		};

		/// <summary>
		/// Every payload a pass treats as a root. A walk touches a handful in the common case,
		/// so the buffer stays inline and only spills to the heap for a deep call stack.
		/// </summary>
		using RootBuffer = gmt::small_vector<std::byte*, 64>;

		// ---- fields ------------------------------------------------------------

		// ---- dependencies and the pool -----------------------------------------

		SemanticModel& m_model;
		PragmaticModel& m_pragmatic;
		SlabAllocator m_slab;

		// ---- bookkeeping -------------------------------------------------------

		Stats m_stats;
		Schedule m_schedule;

		/// <summary>
		/// Count reached zero and awaits a pass, reconciled against the frame slots before
		/// anything is reclaimed.
		/// </summary>
		gmt::vector<std::byte*> m_zeroCountTable;

		/// <summary>
		/// Born since the last pass. One full pass of grace is what makes "allocate, then fill"
		/// safe even though the store may allocate and reconcile.
		/// </summary>
		gmt::vector<std::byte*> m_youngTable;

		/// <summary>
		/// One walk's reachability marks, cleared when the walk ends.
		/// </summary>
		gmt::vector<std::byte*> m_markedHeap;
		gmt::vector<std::byte*> m_markedStack;

		// ---- pass state --------------------------------------------------------

		bool m_reconciling = false;
		bool m_stressMode = false;
		bool m_drainingEager = false;

		gmt::vector<std::byte*> m_finalizers;

		/// <summary>
		/// The drop runner and the context it receives. The collector cannot run script code
		/// itself, so it keeps the doomed instance alive and hands it over once the walk has
		/// finished; the public alias names the same signature.
		/// </summary>
		void (*m_finalizerRunner)(void* context, std::byte* payload) = nullptr;
		void* m_finalizerContext = nullptr;

		gmt::vector<std::byte*> m_eager;

		// ---- roots -------------------------------------------------------------
		CallStackFrame* m_frameHead = nullptr;

		/// <summary>
		/// Weak slots by target: when a target is reclaimed, every slot that observes it is
		/// cleared, which is what keeps a graph cycle collectable.
		/// </summary>
		gmt::unordered_map<std::byte*, gmt::vector<std::byte**>> m_weakSlots;
		gmt::unordered_map<std::byte**, std::byte*> m_weakOwners;

		gmt::unordered_map<StaticKey, StaticStorage, StaticKeyHash> m_statics;
		gmt::map<gmt::wstring, ObjectInstance, std::less<>> m_internedStrings;
		gmt::vector<ObjectInstance> m_pinned;
		gmt::vector<ObjectInstance> m_roots;

		// ---- methods -----------------------------------------------------------

		ObjectInstance allocate_block(const TypeShape* shape, std::size_t payloadBytes);
		void destroy_object(std::byte* payload);

		void collect_root_payloads(RootBuffer& roots) const;
		bool is_reachable(std::byte* payload);
		void drain_eager();

		void mark_stack_value(std::byte* payload);
		void mark_roots();
		void clear_marks();

		void release_children(std::byte* payload, const TypeShape* shape);

	public:
		// ---- types -------------------------------------------------------------

		/// <summary>
		/// The unified object header, kept under its historical name for the generated C surface.
		/// </summary>
		using GcHeader = ObjectHeader;

		/// <summary>
		/// The signature of a drop runner, handed to <see cref="set_finalizer_runner"/>.
		/// </summary>
		using FinalizerRunner = void (*)(void* context, std::byte* payload);

		// ---- ctors -------------------------------------------------------------

		GarbageCollector(SemanticModel& model, PragmaticModel& pragmatic);
		~GarbageCollector();

		GarbageCollector(const GarbageCollector&) = delete;
		GarbageCollector& operator=(const GarbageCollector&) = delete;

		// ---- methods -----------------------------------------------------------

		// ---- lifetime ----------------------------------------------------------

		/// <summary>
		/// Frees every slot the collector owns and drops the tables. The slab takes the object
		/// storage with it, so no drop runs here.
		/// </summary>
		void terminate();

		// ---- allocation --------------------------------------------------------

		ObjectInstance allocate_instance(const TypeShape* shape);
		ObjectInstance allocate_instance(const TypeShape* shape, std::size_t payloadBytes);
		ObjectInstance allocate_array(const TypeShape* arrayShape, const TypeShape* elementShape, std::int64_t length);
		ObjectInstance allocate_array(StructSymbol* elementType, std::int64_t length);
		ObjectInstance allocate_byte_array(std::int64_t length);
		ObjectInstance allocate_string(std::wstring_view value);
		ObjectInstance intern_string(std::wstring_view value);

		/// <summary>
		/// Returns the slot the field reads and writes through, creating it on first use. The
		/// shape comes from the access site already substituted, so it is part of the key.
		/// </summary>
		ObjectInstance get_static_storage(FieldSymbol* field, const TypeShape* shape, bool isNullable = false);

		// ---- frames ------------------------------------------------------------

		void register_frame(CallStackFrame* frame);
		void unregister_frame(CallStackFrame* frame);

		// ---- roots -------------------------------------------------------------

		void pin(ObjectInstance instance);
		void unpin(std::size_t count);

		/// <summary>
		/// A persistent root for an object whose lifetime the VM tracks outside any frame or
		/// static slot: a pending task state, a continuation.
		/// </summary>
		void add_root(ObjectInstance instance);
		void remove_root(ObjectInstance instance);

		// ---- counting ----------------------------------------------------------

		/// <summary>
		/// The write barrier. It counts the new value and drops the old one, but only when the
		/// container is heap-resident: a frame slot holds its object without a count and stays
		/// alive through the root scan instead.
		/// </summary>
		void store_pointer(std::byte* address, std::byte* value, bool counted);

		void retain(std::byte* payload);

		/// <summary>
		/// Drops one count. The release that reaches zero frees the object on the spot unless a
		/// root still reaches it, in which case a pass decides its fate.
		/// </summary>
		void release(std::byte* payload);

		// ---- weak slots --------------------------------------------------------

		/// <summary>
		/// Writes the pointer without counting it and registers the slot, so the target's
		/// reclamation can clear it.
		/// </summary>
		void store_weak_pointer(std::byte* address, std::byte* value);
		void forget_weak_slot(std::byte** address);
		void register_weak_slot(std::byte* address, std::byte* target);

		// ---- payload movement --------------------------------------------------

		/// <summary>
		/// Copies one object body into another storage, which is how a callee returns a value it
		/// built in its own frame: the destination keeps its own header, while the targets of
		/// the copied reference fields are counted again.
		/// </summary>
		void copy_payload(std::byte* destination, std::byte* source, const TypeShape* shape, bool counted);

		// ---- reclamation -------------------------------------------------------

		/// <summary>
		/// Reconciles the zero count table against the frame slots of every active frame. A pass
		/// only decides which queued entries are unreachable; its schedule is not observable.
		/// </summary>
		void reconcile();

		/// <summary>
		/// The historical name of <see cref="reconcile"/>, kept for the generated C surface. An
		/// explicit collect is expected to be complete, and the youngest generation only becomes
		/// a free candidate on the following pass, so it runs twice.
		/// </summary>
		void collect()
		{
			reconcile();

			if (!m_youngTable.empty() || !m_zeroCountTable.empty())
				reconcile();
		}

		/// <summary>
		/// Reconciles before every allocation. A test switch, not a policy: it exists so a native
		/// that keeps a freshly allocated object in a C++ local across an allocating call fails
		/// immediately instead of surviving on luck.
		/// </summary>
		void set_stress_mode(bool enabled) { m_stressMode = enabled; }

		void set_finalizer_runner(FinalizerRunner runner, void* context);

		// ---- queries -----------------------------------------------------------

		std::size_t get_instance_count() const;
		std::size_t get_total_allocations() const;
		std::size_t get_total_allocated_bytes() const;
		std::size_t get_total_collections() const;
		std::size_t get_zero_count_size() const;
		std::size_t get_live_object_bytes() const;

		/// <summary>
		/// The bytes currently mapped for the object pool: the direct measure of how much storage
		/// the recycling policy is holding.
		/// </summary>
		std::size_t get_mapped_bytes() const { return m_slab.get_mapped_bytes(); }

		bool is_heap_backed(std::byte* payload) const;

		/// <summary>
		/// True when the object holding <paramref name="payload"/> is heap-resident, so the slots
		/// it owns hold reference counts. Frame-resident storage and eval entries are pinned and
		/// stay alive through the frame scan instead.
		/// </summary>
		static bool counts_field_references(std::byte* payload);

		static ObjectHeader* get_header(std::byte* payload);
	};
}