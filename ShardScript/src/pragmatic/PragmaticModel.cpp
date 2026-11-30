#include <shard/pragmatic/PragmaticModel.hpp>

#include <shard/semantic/SemanticModel.hpp>
#include <shard/semantic/symbols/AccessorSymbol.hpp>
#include <shard/semantic/symbols/GenericMethodSymbol.hpp>
#include <shard/semantic/symbols/GenericTypeSymbol.hpp>
#include <shard/semantic/symbols/IndexatorSymbol.hpp>
#include <shard/semantic/symbols/MethodSymbol.hpp>
#include <shard/semantic/symbols/ParameterSymbol.hpp>
#include <shard/semantic/symbols/PropertySymbol.hpp>
#include <shard/semantic/symbols/StructSymbol.hpp>

#include <gmt/Containers.hpp>
#include <gmt/InlineVector.hpp>

using namespace shard;

void PragmaticModel::set_allocation_site_verdict(const ExpressionSyntax* site, const AllocationSiteVerdict& verdict)
{
	m_allocationSites[site] = verdict;
}

std::optional<AllocationSiteVerdict> PragmaticModel::get_allocation_site_verdict(const ExpressionSyntax* site) const
{
	auto it = m_allocationSites.find(site);
	if (it == m_allocationSites.end())
		return std::nullopt;

	return it->second;
}

const gmt::unordered_map<const ExpressionSyntax*, AllocationSiteVerdict>& PragmaticModel::get_allocation_sites() const
{
	return m_allocationSites;
}

void PragmaticModel::set_local_verdict(MethodSymbol* method, SyntaxSymbol* local, const AllocationSiteVerdict& verdict)
{
	m_methodLocals[method][local] = verdict;
}

AllocationSiteVerdict PragmaticModel::get_local_verdict(MethodSymbol* method, SyntaxSymbol* local) const
{
	AllocationSiteVerdict fallback;
	fallback.verdict = PlacementVerdict::Heap; // conservative default for locals the escape pass did not see

	auto methodIt = m_methodLocals.find(method);
	if (methodIt == m_methodLocals.end())
		return fallback;

	auto localIt = methodIt->second.find(local);
	if (localIt == methodIt->second.end())
		return fallback;

	return localIt->second;
}

void PragmaticModel::set_local_order(MethodSymbol* method, gmt::vector<SyntaxSymbol*> locals)
{
	m_methodLocalOrder[method] = std::move(locals);
}

const gmt::vector<SyntaxSymbol*>* PragmaticModel::get_local_order(MethodSymbol* method) const
{
	auto it = m_methodLocalOrder.find(method);
	if (it == m_methodLocalOrder.end())
		return nullptr;

	return &it->second;
}

void PragmaticModel::set_summary(MethodSymbol* method, const EscapeSummary& summary)
{
	m_summaries[method] = summary;
}

EscapeSummary PragmaticModel::get_summary(MethodSymbol* method) const
{
	auto it = m_summaries.find(method);
	if (it == m_summaries.end())
		return EscapeSummary();

	return it->second;
}

const gmt::unordered_map<MethodSymbol*, EscapeSummary>& PragmaticModel::get_summaries() const
{
	return m_summaries;
}

void PragmaticModel::set_sink_summary(MethodSymbol* method, const SinkSummary& summary)
{
	if (method == nullptr)
		return;

	m_sinkSummaries[method] = summary;
}

SinkSummary PragmaticModel::get_sink_summary(MethodSymbol* method) const
{
	if (method == nullptr)
		return SinkSummary();

	auto existing = m_sinkSummaries.find(method);
	if (existing != m_sinkSummaries.end())
		return existing->second;

	// a generic instantiation shares the body (and therefore the summary) of the
	// open method it was created from
	if (method->get_is_generic_instantiation())
	{
		auto* generic = static_cast<GenericMethodSymbol*>(method);
		MethodSymbol* underlying = generic->get_underlaying_method();
		if (underlying != nullptr)
		{
			auto inherited = m_sinkSummaries.find(underlying);
			if (inherited != m_sinkSummaries.end())
				return inherited->second;
		}
	}

	return SinkSummary();
}

TypeShapeCache& PragmaticModel::get_type_shape_cache()
{
	return m_typeShapeCache;
}

TypeShape* PragmaticModel::find_type_shape(SemanticModel& model, StructSymbol* baseType, std::span<StructSymbol* const> genericArgs) const
{
	return m_typeShapeCache.find_type_shape(model, baseType, genericArgs);
}

TypeShape* PragmaticModel::find_or_create_type_shape(SemanticModel& model, StructSymbol* baseType, std::span<StructSymbol* const> genericArgs)
{
	TypeShape* shape = m_typeShapeCache.find_or_create_type_shape(model, baseType, genericArgs);
	fill_vtable(model, shape);
	return shape;
}

void PragmaticModel::reserve_interface_slot(MethodSymbol* member)
{
	if (member == nullptr)
		return;

	if (m_interfaceSlots.find(member) != m_interfaceSlots.end())
		return;

	m_interfaceSlots[member] = m_interfaceSlotCount;
	++m_interfaceSlotCount;
}

std::optional<std::uint32_t> PragmaticModel::get_interface_slot(MethodSymbol* member) const
{
	auto choice = m_interfaceSlots.find(member);
	if (choice == m_interfaceSlots.end())
		return std::nullopt;

	return choice->second;
}

std::uint32_t PragmaticModel::get_interface_slot_count() const
{
	return m_interfaceSlotCount;
}

void PragmaticModel::fill_vtable(SemanticModel& model, TypeShape* shape)
{
	if ((shape == nullptr) || shape->has_vtable() || (m_interfaceSlotCount == 0))
		return;

	StructSymbol* baseType = shape->get_base_type();
	if ((baseType == nullptr) || baseType->get_kind() == SyntaxKind::InterfaceDeclaration)
		return;

	StructSymbol* definition = baseType;
	if (baseType->get_kind() == SyntaxKind::GenericType)
		definition = static_cast<GenericTypeSymbol*>(baseType)->get_underlaying_type();

	if ((definition == nullptr) || definition->interfaces.empty())
		return;

	gmt::vector<MethodSymbol*> entries(m_interfaceSlotCount, nullptr);
	gmt::unordered_set<StructSymbol*> visited;

	fill_vtable_for_interfaces(model, baseType, definition, entries, visited);
	shape->set_vtable(std::move(entries));
}

void PragmaticModel::fill_vtable_for_interfaces(SemanticModel& model, StructSymbol* concrete, StructSymbol* source, gmt::vector<MethodSymbol*>& entries, gmt::unordered_set<StructSymbol*>& visited)
{
	GenericTypeSymbol* concreteGeneric = nullptr;
	if (concrete != nullptr && concrete->get_kind() == SyntaxKind::GenericType)
		concreteGeneric = static_cast<GenericTypeSymbol*>(concrete);

	for (StructSymbol* interfaceType : source->interfaces)
	{
		if (interfaceType == nullptr)
			continue;

		// a constructed interface keeps its members on the definition, but its
		// arguments still substitute the contract when matching a member
		GenericTypeSymbol* constructed = nullptr;
		if (interfaceType->get_kind() == SyntaxKind::GenericType)
			constructed = static_cast<GenericTypeSymbol*>(interfaceType);

		if (constructed != nullptr && concreteGeneric != nullptr)
		{
			StructSymbol* substituted = model.substitute_type(constructed, concreteGeneric);
			if (substituted != nullptr && substituted->get_kind() == SyntaxKind::GenericType)
				constructed = static_cast<GenericTypeSymbol*>(substituted);
		}

		StructSymbol* definition = constructed != nullptr ? constructed->get_underlaying_type() : interfaceType;
		if ((definition == nullptr) || !visited.insert(definition).second)
			continue;

		fill_vtable_for_interface(model, concrete, definition, constructed, entries);
		fill_vtable_for_interfaces(model, concrete, definition, entries, visited);
	}
}

void PragmaticModel::fill_vtable_for_interface(SemanticModel& model, StructSymbol* concrete, StructSymbol* interfaceType, GenericTypeSymbol* interfaceWithin, gmt::vector<MethodSymbol*>& entries)
{
	for (MethodSymbol* member : interfaceType->methods)
		assign_vtable_entry(model, concrete, member, interfaceWithin, entries);

	for (PropertySymbol* property : interfaceType->properties)
	{
		if (property == nullptr)
			continue;

		assign_vtable_entry(model, concrete, property->get_getter(), interfaceWithin, entries);
		assign_vtable_entry(model, concrete, property->get_setter(), interfaceWithin, entries);
	}

	for (IndexatorSymbol* indexator : interfaceType->indexators)
	{
		if (indexator == nullptr)
			continue;

		assign_vtable_entry(model, concrete, indexator->get_getter(), interfaceWithin, entries);
		assign_vtable_entry(model, concrete, indexator->get_setter(), interfaceWithin, entries);
	}
}

void PragmaticModel::assign_vtable_entry(SemanticModel& model, StructSymbol* concrete, MethodSymbol* member, GenericTypeSymbol* interfaceWithin, gmt::vector<MethodSymbol*>& entries)
{
	if (member == nullptr)
		return;

	std::optional<std::uint32_t> slot = get_interface_slot(member);
	if (!slot.has_value() || *slot >= entries.size())
		return;

	entries[*slot] = model.find_interface_implementation(concrete, member, interfaceWithin);
}

FrameLayout* PragmaticModel::find_frame_layout(MethodSymbol* method) const
{
	auto choice = m_frameLayouts.find(method);
	if (choice == m_frameLayouts.end())
		return nullptr;

	return const_cast<FrameLayout*>(&choice->second);
}

FrameLayout& PragmaticModel::get_or_create_frame_layout(MethodSymbol* method)
{
	return m_frameLayouts[method];
}

FrameLayout& PragmaticModel::get_or_create_frame_layout(SemanticModel& model, MethodSymbol* method)
{
	auto choice = m_frameLayouts.find(method);
	if (choice != m_frameLayouts.end())
		return choice->second;

	if (!method->get_is_generic_instantiation())
		return m_frameLayouts[method];

	GenericMethodSymbol* instantiation = static_cast<GenericMethodSymbol*>(method);
	FrameLayout* open = find_frame_layout(instantiation->get_underlaying_method());
	if (open == nullptr)
		return m_frameLayouts[method];

	const gmt::vector<StructSymbol*>& arguments = instantiation->get_type_arguments();
	FrameLayout& layout = m_frameLayouts[method];

	layout.set_argument_count(open->get_argument_count());
	for (StructSymbol* argumentType : open->get_argument_types())
		layout.add_argument(model.substitute_type(argumentType, arguments));

	gmt::inline_vector<const TypeShape*, 8> argumentShapes;
	for (StructSymbol* argumentType : layout.get_argument_types())
		argumentShapes.push_back((argumentType == nullptr || model.contains_type_parameter(argumentType)) ? nullptr : find_or_create_type_shape(model, argumentType));

	gmt::inline_vector<const TypeShape*, 8> variableShapes;
	for (const FrameSlotRecipe& recipe : open->get_variable_slots())
	{
		StructSymbol* slotType = recipe.concreteType;
		if (recipe.typeParameterIndex >= 0)
		{
			const std::size_t index = static_cast<std::size_t>(recipe.typeParameterIndex);
			if (index < arguments.size())
				slotType = arguments[index];
		}
		else if (slotType != nullptr)
		{
			slotType = model.substitute_type(slotType, arguments);
		}

		layout.add_variable(slotType, recipe.verdict);
		variableShapes.push_back((slotType == nullptr || model.contains_type_parameter(slotType)) ? nullptr : find_or_create_type_shape(model, slotType));
	}

	layout.set_argument_shapes(gmt::vector<const TypeShape*>(argumentShapes.get_vector().begin(), argumentShapes.get_vector().end()));
	layout.set_variable_shapes(gmt::vector<const TypeShape*>(variableShapes.get_vector().begin(), variableShapes.get_vector().end()));
	layout.set_locals_bytes(layout.compute_locals_bytes(argumentShapes.get_vector(), variableShapes.get_vector()));
	return layout;
}

FrameLayout& PragmaticModel::get_or_create_native_layout(SemanticModel& model, MethodSymbol* method)
{
	FrameLayout& layout = m_frameLayouts[method];
	if (layout.is_complete())
		return layout;

	// an instantiation owns no parameters of its own: they come from the open declaration
	const bool instantiation = method->get_is_generic_instantiation();
	MethodSymbol* declaration = instantiation
		? static_cast<GenericMethodSymbol*>(method)->get_underlaying_method()
		: method;

	const gmt::vector<StructSymbol*>* typeArguments = instantiation
		? &static_cast<GenericMethodSymbol*>(method)->get_type_arguments()
		: nullptr;

	auto substitute = [&](StructSymbol* type) -> StructSymbol*
	{
		if (type == nullptr || typeArguments == nullptr)
			return type;

		return model.substitute_type(type, *typeArguments);
	};

	gmt::inline_vector<const TypeShape*, 8> argumentShapes;
	auto add_argument = [&](StructSymbol* type)
	{
		type = substitute(type);
		layout.add_argument(type);

		const bool open = type == nullptr || model.contains_type_parameter(type);
		argumentShapes.push_back(open ? nullptr : find_or_create_type_shape(model, type));
	};

	if (declaration->get_linking() == LINK_INSTANCE)
	{
		StructSymbol* owner = nullptr;
		for (const SyntaxSymbol* parent = declaration->get_parent(); parent != nullptr; parent = parent->get_parent())
		{
			if (!parent->is_type())
				continue;

			owner = gmt::as<StructSymbol>(parent);
			break;
		}

		add_argument(owner);
	}

	for (ParameterSymbol* parameter : declaration->get_parameters())
		add_argument(parameter != nullptr ? parameter->get_type() : nullptr);

	layout.set_argument_count(static_cast<std::uint16_t>(argumentShapes.get_vector().size()));
	layout.set_argument_shapes(gmt::vector<const TypeShape*>(argumentShapes.get_vector().begin(), argumentShapes.get_vector().end()));
	layout.set_variable_shapes({});
	layout.set_locals_bytes(layout.compute_locals_bytes(argumentShapes.get_vector(), {}));

	// an open return type carries its shape in the value, so the layout publishes none
	SymbolTable& table = model.get_table();
	StructSymbol* returnType = substitute(declaration->get_return_type());
	const bool openReturn = returnType == nullptr || returnType == table.get_void_primitive()
		|| model.contains_type_parameter(returnType);
	layout.set_return_shape(openReturn ? nullptr : find_or_create_type_shape(model, returnType));

	// a native body never evaluates bytecode on its own frame
	layout.publish_eval_layout(0, 0, false);
	return layout;
}

FrameLayout& PragmaticModel::get_or_create_dispatch_layout(std::size_t argumentCount)
{
	while (m_dispatchLayouts.size() <= argumentCount)
		m_dispatchLayouts.emplace_back();

	FrameLayout& layout = m_dispatchLayouts[argumentCount];
	if (layout.is_complete())
		return layout;

	// the slots carry no declared type: every argument keeps the shape of the value
	gmt::vector<const TypeShape*> argumentShapes;
	for (std::size_t i = 0; i < argumentCount; ++i)
	{
		layout.add_argument(nullptr);
		argumentShapes.push_back(nullptr);
	}

	layout.set_argument_count(static_cast<std::uint16_t>(argumentCount));
	layout.set_argument_shapes(std::move(argumentShapes));
	layout.set_variable_shapes({});
	layout.set_locals_bytes(0);
	layout.publish_eval_layout(0, 0, false);
	return layout;
}

void PragmaticModel::set_local_slot(MethodSymbol* method, SyntaxSymbol* local, std::uint16_t slot)
{
	m_localSlots[method][local] = slot;
}

std::optional<std::uint16_t> PragmaticModel::get_local_slot(MethodSymbol* method, SyntaxSymbol* local) const
{
	auto methodChoice = m_localSlots.find(method);
	if (methodChoice == m_localSlots.end())
		return std::nullopt;

	auto slotChoice = methodChoice->second.find(local);
	if (slotChoice == methodChoice->second.end())
		return std::nullopt;

	return slotChoice->second;
}

gmt::vector<SyntaxSymbol*>& PragmaticModel::lambda_captures_for(MethodSymbol* method)
{
	return m_lambdaCaptures[method];
}

const gmt::vector<SyntaxSymbol*>* PragmaticModel::get_lambda_captures(MethodSymbol* method) const
{
	auto choice = m_lambdaCaptures.find(method);
	if (choice == m_lambdaCaptures.end())
		return nullptr;

	return &choice->second;
}
