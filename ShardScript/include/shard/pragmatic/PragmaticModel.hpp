#pragma once
#include <shard/Definitions.hpp>

#include <shard/pragmatic/FrameLayout.hpp>
#include <shard/pragmatic/PlacementVerdict.hpp>
#include <shard/pragmatic/SinkSummary.hpp>
#include <shard/pragmatic/TypeShapeCache.hpp>

#include <shard/parsing/nodes/ExpressionSyntax.hpp>

#include <shard/semantic/SemanticModel.hpp>
#include <shard/semantic/SyntaxSymbol.hpp>
#include <shard/semantic/symbols/GenericTypeSymbol.hpp>
#include <shard/semantic/symbols/MethodSymbol.hpp>
#include <shard/semantic/symbols/StructSymbol.hpp>

#include <gmt/Arena.hpp>
#include <gmt/Containers.hpp>
#include <gmt/Ref.hpp>

#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <span>
#include <vector>

namespace shard
{
	/// <summary>
	/// Everything the pragmatic passes settle and the runtime then reads: what each call site
	/// retains, where each local lives, what one frame of each method looks like, and the shapes and
	/// vtables every type ends up with.
	/// </summary>
	class SHARD_API PragmaticModel
	{
		// ---- fields ------------------------------------------------------------

		/// <summary>
		/// Inferred retention summaries; a call site substitutes the named sinks.
		/// </summary>
		gmt::unordered_map<MethodSymbol*, SinkSummary> m_sinkSummaries;

		gmt::unordered_map<MethodSymbol*, gmt::unordered_map<SyntaxSymbol*, PlacementVerdict>> m_methodLocals;

		/// <summary>
		/// Where each local sits in its frame, in declaration order, which is what frame slot
		/// indexing follows.
		/// </summary>
		gmt::unordered_map<MethodSymbol*, gmt::vector<SyntaxSymbol*>> m_methodLocalOrder;

		gmt::unordered_map<const ExpressionSyntax*, PlacementVerdict> m_allocationSites;

		/// <summary>
		/// Per-type memory shapes.
		/// </summary>
		TypeShapeCache m_typeShapeCache;

		/// <summary>
		/// Per-method frame metadata.
		/// </summary>
		gmt::unordered_map<MethodSymbol*, FrameLayout> m_frameLayouts;
		gmt::deque<FrameLayout> m_dispatchLayouts;

		/// <summary>
		/// The absolute frame slot per local symbol; argument slots are part of the numbering.
		/// </summary>
		gmt::unordered_map<MethodSymbol*, gmt::unordered_map<SyntaxSymbol*, std::uint16_t>> m_localSlots;

		/// <summary>
		/// The ordered symbols each lambda captures, matching its capture box field order; empty for
		/// non-capturing lambdas.
		/// </summary>
		gmt::unordered_map<MethodSymbol*, gmt::vector<SyntaxSymbol*>> m_lambdaCaptures;

		/// <summary>
		/// Interface member to vtable slot.
		/// </summary>
		gmt::unordered_map<MethodSymbol*, std::uint32_t> m_interfaceSlots;
		std::uint32_t m_interfaceSlotCount = 0;

		// ---- methods -----------------------------------------------------------

		void fill_vtable(SemanticModel& model, TypeShape* shape);
		void fill_vtable_for_interfaces(SemanticModel& model, StructSymbol* concrete, StructSymbol* source, gmt::vector<MethodSymbol*>& entries, gmt::unordered_set<StructSymbol*>& visited);
		void fill_vtable_for_interface(SemanticModel& model, StructSymbol* concrete, StructSymbol* interfaceType, GenericTypeSymbol* interfaceWithin, gmt::vector<MethodSymbol*>& entries);
		void assign_vtable_entry(SemanticModel& model, StructSymbol* concrete, MethodSymbol* member, GenericTypeSymbol* interfaceWithin, gmt::vector<MethodSymbol*>& entries);

	public:
		// ---- ctors -------------------------------------------------------------

		PragmaticModel() = default;
		~PragmaticModel() = default;

		PragmaticModel(const PragmaticModel&) = delete;
		PragmaticModel& operator=(const PragmaticModel&) = delete;

		// ---- methods -----------------------------------------------------------

		// ---- native layout -----------------------------------------------------

		/// <summary>
		/// Declares that a type payload is the C value itself, not a set of slots. This is a layout
		/// fact, so it is stated here rather than on the symbol the semantic layer owns.
		/// </summary>
		void declare_native_layout(StructSymbol* type, std::uint32_t declaredBytes = 0);

		bool is_native_layout(const StructSymbol* type) const;

		// ---- allocation sites --------------------------------------------------

		void set_allocation_site_verdict(const ExpressionSyntax* site, PlacementVerdict verdict);
		std::optional<PlacementVerdict> get_allocation_site_verdict(const ExpressionSyntax* site) const;

		// ---- locals ------------------------------------------------------------

		void set_local_verdict(MethodSymbol* method, SyntaxSymbol* local, PlacementVerdict verdict);
		PlacementVerdict get_local_verdict(MethodSymbol* method, SyntaxSymbol* local) const;

		void set_local_order(MethodSymbol* method, gmt::vector<SyntaxSymbol*> locals);
		const gmt::vector<SyntaxSymbol*>* get_local_order(MethodSymbol* method) const;

		void set_local_slot(MethodSymbol* method, SyntaxSymbol* local, std::uint16_t slot);
		std::optional<std::uint16_t> get_local_slot(MethodSymbol* method, SyntaxSymbol* local) const;

		// ---- summaries ---------------------------------------------------------

		void set_sink_summary(MethodSymbol* method, const SinkSummary& summary);
		SinkSummary get_sink_summary(MethodSymbol* method) const;

		// ---- shapes ------------------------------------------------------------

		TypeShapeCache& get_type_shape_cache();

		TypeShape* find_type_shape(SemanticModel& model, StructSymbol* baseType, std::span<StructSymbol* const> genericArgs = {}) const;
		TypeShape* find_or_create_type_shape(SemanticModel& model, StructSymbol* baseType, std::span<StructSymbol* const> genericArgs = {});

		// ---- frames ------------------------------------------------------------

		FrameLayout* find_frame_layout(MethodSymbol* method) const;
		FrameLayout& get_or_create_frame_layout(MethodSymbol* method);
		FrameLayout& get_or_create_frame_layout(SemanticModel& model, MethodSymbol* method);

		/// <summary>
		/// A native method has no body, so its frame holds the arguments only.
		/// </summary>
		FrameLayout& get_or_create_native_layout(SemanticModel& model, MethodSymbol* method);

		/// <summary>
		/// A native invoked by another native has no method symbol: one layout per arity.
		/// </summary>
		FrameLayout& get_or_create_dispatch_layout(std::size_t argumentCount);

		// ---- lambdas -----------------------------------------------------------

		gmt::vector<SyntaxSymbol*>& lambda_captures_for(MethodSymbol* method);
		const gmt::vector<SyntaxSymbol*>* get_lambda_captures(MethodSymbol* method) const;

		// ---- vtables -----------------------------------------------------------

		void reserve_interface_slot(MethodSymbol* member);
		std::optional<std::uint32_t> get_interface_slot(MethodSymbol* member) const;
		std::uint32_t get_interface_slot_count() const;
	};
}