#pragma once
#include <shard/Definitions.hpp>

#include <shard/pragmatic/EscapeChannels.hpp>
#include <shard/pragmatic/EscapeSummary.hpp>
#include <shard/pragmatic/FrameLayout.hpp>
#include <shard/pragmatic/PlacementVerdict.hpp>
#include <shard/pragmatic/SinkSummary.hpp>
#include <shard/pragmatic/TypeShapeCache.hpp>

#include <shard/semantic/SyntaxSymbol.hpp>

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
	class ExpressionSyntax;
	class MethodSymbol;
	class GenericTypeSymbol;
	class SemanticModel;
	class StructSymbol;

	class SHARD_API PragmaticModel
	{
		// FrameLayout is the intended consumer of the per-method local levels
		gmt::unordered_map<MethodSymbol*, EscapeSummary> m_summaries;

		// inferred retention summaries; a call site substitutes the named sinks
		gmt::unordered_map<MethodSymbol*, SinkSummary> m_sinkSummaries;
		gmt::unordered_map<MethodSymbol*, gmt::unordered_map<SyntaxSymbol*, AllocationSiteVerdict>> m_methodLocals;
		gmt::unordered_map<MethodSymbol*, gmt::vector<SyntaxSymbol*>> m_methodLocalOrder; // declaration order, for frame slot indexing
		gmt::unordered_map<const ExpressionSyntax*, AllocationSiteVerdict> m_allocationSites;

		// per-type memory shapes
		TypeShapeCache m_typeShapeCache;

		// per-method frame metadata
		gmt::unordered_map<MethodSymbol*, FrameLayout> m_frameLayouts;
		gmt::deque<FrameLayout> m_dispatchLayouts;

		// absolute frame slot per local symbol (argument slots included in the numbering)
		gmt::unordered_map<MethodSymbol*, gmt::unordered_map<SyntaxSymbol*, std::uint16_t>> m_localSlots;

		// ordered symbols captured by each lambda method, matching its capture
		// box field order; empty for non-capturing lambdas
		gmt::unordered_map<MethodSymbol*, gmt::vector<SyntaxSymbol*>> m_lambdaCaptures;

		// interface member -> vtable slot
		gmt::unordered_map<MethodSymbol*, std::uint32_t> m_interfaceSlots;
		std::uint32_t m_interfaceSlotCount = 0;

	public:
		PragmaticModel() = default;
		~PragmaticModel() = default;

		PragmaticModel(const PragmaticModel&) = delete;
		PragmaticModel& operator=(const PragmaticModel&) = delete;

		void set_allocation_site_verdict(const ExpressionSyntax* site, const AllocationSiteVerdict& verdict);
		std::optional<AllocationSiteVerdict> get_allocation_site_verdict(const ExpressionSyntax* site) const;

		const gmt::unordered_map<const ExpressionSyntax*, AllocationSiteVerdict>& get_allocation_sites() const;

		void set_local_verdict(MethodSymbol* method, SyntaxSymbol* local, const AllocationSiteVerdict& verdict);
		AllocationSiteVerdict get_local_verdict(MethodSymbol* method, SyntaxSymbol* local) const;

		void set_local_order(MethodSymbol* method, gmt::vector<SyntaxSymbol*> locals);
		const gmt::vector<SyntaxSymbol*>* get_local_order(MethodSymbol* method) const;

		void set_summary(MethodSymbol* method, const EscapeSummary& summary);
		EscapeSummary get_summary(MethodSymbol* method) const;

		const gmt::unordered_map<MethodSymbol*, EscapeSummary>& get_summaries() const;

		void set_sink_summary(MethodSymbol* method, const SinkSummary& summary);
		SinkSummary get_sink_summary(MethodSymbol* method) const;

		TypeShapeCache& get_type_shape_cache();

		TypeShape* find_type_shape(SemanticModel& model, StructSymbol* baseType, std::span<StructSymbol* const> genericArgs = {}) const;
		TypeShape* find_or_create_type_shape(SemanticModel& model, StructSymbol* baseType, std::span<StructSymbol* const> genericArgs = {});

		FrameLayout* find_frame_layout(MethodSymbol* method) const;
		FrameLayout& get_or_create_frame_layout(MethodSymbol* method);
		FrameLayout& get_or_create_frame_layout(SemanticModel& model, MethodSymbol* method);

		// a native method has no body, so its frame holds the arguments only
		FrameLayout& get_or_create_native_layout(SemanticModel& model, MethodSymbol* method);

		// a native invoked by another native has no method symbol: one layout per arity
		FrameLayout& get_or_create_dispatch_layout(std::size_t argumentCount);

		void set_local_slot(MethodSymbol* method, SyntaxSymbol* local, std::uint16_t slot);
		std::optional<std::uint16_t> get_local_slot(MethodSymbol* method, SyntaxSymbol* local) const;

		gmt::vector<SyntaxSymbol*>& lambda_captures_for(MethodSymbol* method);
		const gmt::vector<SyntaxSymbol*>* get_lambda_captures(MethodSymbol* method) const;

		void reserve_interface_slot(MethodSymbol* member);
		std::optional<std::uint32_t> get_interface_slot(MethodSymbol* member) const;
		std::uint32_t get_interface_slot_count() const;

	private:
		void fill_vtable(SemanticModel& model, TypeShape* shape);
		void fill_vtable_for_interfaces(SemanticModel& model, StructSymbol* concrete, StructSymbol* source, gmt::vector<MethodSymbol*>& entries, gmt::unordered_set<StructSymbol*>& visited);
		void fill_vtable_for_interface(SemanticModel& model, StructSymbol* concrete, StructSymbol* interfaceType, GenericTypeSymbol* interfaceWithin, gmt::vector<MethodSymbol*>& entries);
		void assign_vtable_entry(SemanticModel& model, StructSymbol* concrete, MethodSymbol* member, GenericTypeSymbol* interfaceWithin, gmt::vector<MethodSymbol*>& entries);
	};
}
