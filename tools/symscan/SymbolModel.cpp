#include "SymbolModel.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <utility>

namespace symscan
{
	const char* symbol_kind_name(SymbolKind kind)
	{
		switch (kind)
		{
			case SymbolKind::Namespace: return "namespace";
			case SymbolKind::Struct: return "struct";
			case SymbolKind::Interface: return "interface";
			case SymbolKind::Delegate: return "delegate";
			case SymbolKind::Enum: return "enum";
			case SymbolKind::Field: return "field";
			case SymbolKind::Method: return "method";
			case SymbolKind::Constructor: return "constructor";
			case SymbolKind::Operator: return "operator";
			case SymbolKind::Property: return "property";
			case SymbolKind::Indexator: return "indexator";
			case SymbolKind::Accessor: return "accessor";
			case SymbolKind::TypeParameter: return "type_parameter";
		}
		return "unknown";
	}

	void SymbolNode::add_location(const SourceLocInfo& loc)
	{
		if (!loc.valid())
			return;
		for (const auto& existing : locations)
		{
			if (existing == loc)
				return;
		}
		locations.push_back(loc);
	}

	TypeRef PortableValue::as_type_ref() const
	{
		switch (kind)
		{
			case Kind::SymbolRef:
				if (symbol_id != 0)
					return TypeRef::make_symbol(symbol_id);
				break;
			case Kind::TypeRefVal:
				return type_ref;
			case Kind::SlotRef:
				return TypeRef::make_slot(str_val);
			default:
				break;
		}
		if (!type_ref.is_empty())
			return type_ref;
		if (param_index.has_value())
			return TypeRef::make_param_ref(*param_index);
		return TypeRef::make_empty();
	}

	SymbolDatabase::SymbolDatabase()
	{
		// Index 0 is sentinel null symbol.
		m_nodes.emplace_back();
		m_rootNamespaceId = allocate_symbol(SymbolKind::Namespace, "<root>", 0);
		if (auto* root = get_symbol(m_rootNamespaceId))
			root->is_root_namespace = true;
	}

	SymbolId SymbolDatabase::allocate_symbol(SymbolKind kind, std::string name, SymbolId parent_id)
	{
		const SymbolId id = static_cast<SymbolId>(m_nodes.size());
		SymbolNode node;
		node.id = id;
		node.kind = kind;
		node.name = std::move(name);
		node.parent_id = parent_id;
		m_nodes.push_back(std::move(node));

		if (parent_id != 0 && parent_id < m_nodes.size())
			m_nodes[parent_id].children.push_back(id);

		return id;
	}

	SymbolNode* SymbolDatabase::get_symbol(SymbolId id)
	{
		if (id == 0 || id >= m_nodes.size())
			return nullptr;
		return &m_nodes[id];
	}

	const SymbolNode* SymbolDatabase::get_symbol(SymbolId id) const
	{
		if (id == 0 || id >= m_nodes.size())
			return nullptr;
		return &m_nodes[id];
	}

	void SymbolDatabase::record_slot_write(const std::string& slotKey, const PortableValue& val)
	{
		if (slotKey.empty())
			return;
		m_slotWrites[slotKey].push_back(val);
	}

	void SymbolDatabase::record_getter_alias(const std::string& getterKey, const std::string& slotKey)
	{
		if (!getterKey.empty() && !slotKey.empty())
			m_getterToSlot[getterKey] = slotKey;
	}

	void SymbolDatabase::record_setter_alias(const std::string& setterKey, const std::string& slotKey)
	{
		if (!setterKey.empty() && !slotKey.empty())
			m_setterToSlot[setterKey] = slotKey;
	}

	void SymbolDatabase::register_helper_summary(HelperSummary summary)
	{
		if (summary.key.empty())
			return;
		m_helpers[summary.key] = std::move(summary);
	}

	bool SymbolDatabase::has_helper_summary(const std::string& key) const
	{
		return m_helpers.find(key) != m_helpers.end();
	}

	void SymbolDatabase::record_deferred_call(DeferredHelperCall call)
	{
		m_deferredCalls.push_back(std::move(call));
	}

	void SymbolDatabase::record_scanned_file(const std::string& file)
	{
		if (!file.empty())
			m_scannedFiles.insert(file);
	}

	void SymbolDatabase::add_diagnostic(std::string message, SourceLocInfo loc)
	{
		m_diagnostics.push_back(DiagnosticNote{ std::move(message), std::move(loc) });
	}

	std::string SymbolDatabase::resolve_slot_chain(const std::string& key, int depth) const
	{
		if (depth > 16)
			return key;
		auto it = m_getterToSlot.find(key);
		if (it != m_getterToSlot.end() && it->second != key)
			return resolve_slot_chain(it->second, depth + 1);
		return key;
	}

	PortableValue SymbolDatabase::resolve_slot_value(const std::string& slotKey, std::set<std::string>& visited) const
	{
		const std::string canonicalKey = resolve_slot_chain(slotKey);
		if (!visited.insert(canonicalKey).second)
			return PortableValue::make_slot(canonicalKey);

		auto it = m_slotWrites.find(canonicalKey);
		if (it == m_slotWrites.end() || it->second.empty())
			return PortableValue::make_slot(canonicalKey);

		// Prefer the most concrete written value (later writes win if equally concrete).
		PortableValue best = it->second.back();
		for (auto rit = it->second.rbegin(); rit != it->second.rend(); ++rit)
		{
			if (rit->kind != PortableValue::Kind::Unknown && rit->kind != PortableValue::Kind::SlotRef)
			{
				best = *rit;
				break;
			}
		}

		if (best.kind == PortableValue::Kind::SlotRef)
			return resolve_slot_value(best.str_val, visited);
		if (best.kind == PortableValue::Kind::TypeRefVal && best.type_ref.kind == TypeRef::Kind::Slot)
			return resolve_slot_value(best.type_ref.name, visited);

		return best;
	}

	SymbolId SymbolDatabase::resolve_canonical_id(SymbolId id, const std::map<SymbolId, SymbolId>& remap) const
	{
		std::set<SymbolId> seen;
		SymbolId cur = id;
		while (cur != 0 && seen.insert(cur).second)
		{
			auto it = remap.find(cur);
			if (it == remap.end() || it->second == cur)
				break;
			cur = it->second;
		}
		return cur;
	}

	void SymbolDatabase::resolve_type_ref(
		TypeRef& ref,
		const std::map<SymbolId, SymbolId>& remap,
		std::set<std::string>& visitedSlots) const
	{
		switch (ref.kind)
		{
			case TypeRef::Kind::Slot:
			{
				std::set<std::string> localVisited = visitedSlots;
				PortableValue resolved = resolve_slot_value(ref.name, localVisited);
				TypeRef next = resolved.as_type_ref();
				if (!next.is_empty() && !(next.kind == TypeRef::Kind::Slot && next.name == ref.name))
				{
					ref = std::move(next);
					resolve_type_ref(ref, remap, localVisited);
				}
				break;
			}
			case TypeRef::Kind::Symbol:
			{
				ref.symbol_id = resolve_canonical_id(ref.symbol_id, remap);
				break;
			}
			case TypeRef::Kind::Array:
			{
				if (ref.inner)
					resolve_type_ref(*ref.inner, remap, visitedSlots);
				break;
			}
			case TypeRef::Kind::Generic:
			{
				if (ref.inner)
					resolve_type_ref(*ref.inner, remap, visitedSlots);
				for (auto& arg : ref.type_args)
					resolve_type_ref(arg, remap, visitedSlots);
				break;
			}
			case TypeRef::Kind::Nullable:
			{
				if (ref.inner)
					resolve_type_ref(*ref.inner, remap, visitedSlots);
				break;
			}
			default:
				break;
		}
	}

	void SymbolDatabase::substitute_type_ref(
		TypeRef& ref,
		const DeferredHelperCall& call,
		const std::map<SymbolId, SymbolId>& clonedMap) const
	{
		switch (ref.kind)
		{
			case TypeRef::Kind::ParamRef:
			{
				if (ref.param_index < call.args.size())
				{
					TypeRef replacement = call.args[ref.param_index].as_type_ref();
					if (!replacement.is_empty())
						ref = std::move(replacement);
				}
				break;
			}
			case TypeRef::Kind::Symbol:
			{
				auto it = clonedMap.find(ref.symbol_id);
				if (it != clonedMap.end())
					ref.symbol_id = it->second;
				break;
			}
			case TypeRef::Kind::Array:
			{
				if (ref.inner)
					substitute_type_ref(*ref.inner, call, clonedMap);
				break;
			}
			case TypeRef::Kind::Generic:
			{
				if (ref.inner)
					substitute_type_ref(*ref.inner, call, clonedMap);
				for (auto& arg : ref.type_args)
					substitute_type_ref(arg, call, clonedMap);
				break;
			}
			case TypeRef::Kind::Nullable:
			{
				if (ref.inner)
					substitute_type_ref(*ref.inner, call, clonedMap);
				break;
			}
			default:
				break;
		}
	}

	SymbolId SymbolDatabase::clone_placeholder_child(
		SymbolId srcChildId,
		SymbolId newParentId,
		const DeferredHelperCall& call,
		std::map<SymbolId, SymbolId>& clonedMap)
	{
		const SymbolNode* srcPtr = get_symbol(srcChildId);
		if (!srcPtr)
			return 0;

		// Copy snapshot before allocate_symbol potentially reallocates m_nodes.
		SymbolNode src = *srcPtr;

		std::string clonedName = src.name;
		const SymbolId newId = allocate_symbol(src.kind, std::move(clonedName), newParentId);
		clonedMap[srcChildId] = newId;

		{
			SymbolNode* dst = get_symbol(newId);
			dst->is_global = src.is_global;
			dst->conditional = src.conditional || call.conditional;
			dst->is_helper_placeholder = false;
			dst->accessibility = src.accessibility;
			dst->linking = src.linking;
			dst->type = src.type;
			dst->return_type = src.return_type;
			dst->operator_token = src.operator_token;
			dst->is_cast_operator = src.is_cast_operator;
			dst->is_flags = src.is_flags;
			dst->is_async = src.is_async;
			dst->is_getter = src.is_getter;
			dst->is_backing_field = src.is_backing_field;
			dst->opaque_bytes = src.opaque_bytes;
			dst->opaque_bytes_param_index = src.opaque_bytes_param_index;
			dst->implements = src.implements;
			dst->parameters = src.parameters;
			dst->enum_values = src.enum_values;
			dst->constraints = src.constraints;
			dst->callback = src.callback;
			dst->effects = src.effects;
			dst->locations = src.locations;
			if (call.call_location.valid())
				dst->add_location(call.call_location);

			if (dst->opaque_bytes_param_index.has_value() && *dst->opaque_bytes_param_index < call.args.size())
			{
				const auto& arg = call.args[*dst->opaque_bytes_param_index];
				if (arg.kind == PortableValue::Kind::IntVal)
					dst->opaque_bytes = static_cast<std::uint32_t>(arg.int_val);
			}

			if (dst->callback.has_value() && dst->callback->param_index.has_value()
				&& *dst->callback->param_index < call.args.size())
			{
				const auto& arg = call.args[*dst->callback->param_index];
				if (arg.kind == PortableValue::Kind::CallbackVal)
					dst->callback = arg.callback;
			}

			for (auto& p : dst->parameters)
			{
				if (p.name_param_index.has_value() && *p.name_param_index < call.args.size())
				{
					const auto& arg = call.args[*p.name_param_index];
					if (arg.kind == PortableValue::Kind::StringVal)
						p.name = arg.str_val;
				}
			}

			for (auto& ev : dst->enum_values)
			{
				if (ev.name_param_index.has_value() && *ev.name_param_index < call.args.size())
				{
					const auto& arg = call.args[*ev.name_param_index];
					if (arg.kind == PortableValue::Kind::StringVal)
						ev.name = arg.str_val;
				}
				if (ev.value_param_index.has_value() && *ev.value_param_index < call.args.size())
				{
					const auto& arg = call.args[*ev.value_param_index];
					if (arg.kind == PortableValue::Kind::IntVal)
					{
						ev.value = arg.int_val;
						ev.has_value = true;
					}
				}
				if (call.conditional)
					ev.conditional = true;
			}

			for (auto& imp : dst->implements)
			{
				if (call.conditional)
					imp.conditional = true;
			}
		}

		// Clone children first so clonedMap has all TypeParameterIds before type substitution.
		std::vector<SymbolId> srcChildren = src.children;
		for (SymbolId c : srcChildren)
			clone_placeholder_child(c, newId, call, clonedMap);

		SymbolNode* dst = get_symbol(newId);
		if (dst->type)
			substitute_type_ref(*dst->type, call, clonedMap);
		if (dst->return_type)
			substitute_type_ref(*dst->return_type, call, clonedMap);
		for (auto& imp : dst->implements)
			substitute_type_ref(imp.interface, call, clonedMap);
		for (auto& p : dst->parameters)
			substitute_type_ref(p.type, call, clonedMap);
		for (auto& c : dst->constraints)
			substitute_type_ref(c, call, clonedMap);
		for (auto& tt : dst->effects.throws_types)
			substitute_type_ref(tt, call, clonedMap);

		return newId;
	}

	void SymbolDatabase::apply_helper_placeholder_to_target(
		SymbolId placeholderId,
		SymbolId targetId,
		const DeferredHelperCall& call,
		std::map<SymbolId, SymbolId>& clonedMap)
	{
		const SymbolNode* phPtr = get_symbol(placeholderId);
		if (!phPtr || targetId == 0)
			return;

		SymbolNode ph = *phPtr; // copy before cloning children modifies m_nodes
		clonedMap[placeholderId] = targetId;

		// Clone children into target
		std::vector<SymbolId> clonedChildren;
		for (SymbolId c : ph.children)
		{
			SymbolId clonedId = clone_placeholder_child(c, targetId, call, clonedMap);
			if (clonedId != 0)
				clonedChildren.push_back(clonedId);
		}

		SymbolNode* target = get_symbol(targetId);
		if (!target)
			return;

		if (call.call_location.valid())
			target->add_location(call.call_location);

		if (ph.is_global)
			target->is_global = true;

		if (ph.opaque_bytes_param_index.has_value() && *ph.opaque_bytes_param_index < call.args.size())
		{
			const auto& arg = call.args[*ph.opaque_bytes_param_index];
			if (arg.kind == PortableValue::Kind::IntVal)
				target->opaque_bytes = static_cast<std::uint32_t>(arg.int_val);
		}
		else if (ph.opaque_bytes.has_value())
		{
			target->opaque_bytes = ph.opaque_bytes;
		}

		for (auto imp : ph.implements)
		{
			substitute_type_ref(imp.interface, call, clonedMap);
			if (call.conditional)
				imp.conditional = true;
			if (call.call_location.valid() && !imp.location.valid())
				imp.location = call.call_location;
			target->implements.push_back(std::move(imp));
		}

		for (auto p : ph.parameters)
		{
			substitute_type_ref(p.type, call, clonedMap);
			target->parameters.push_back(std::move(p));
		}

		for (auto ev : ph.enum_values)
		{
			if (ev.name_param_index.has_value() && *ev.name_param_index < call.args.size())
			{
				if (call.args[*ev.name_param_index].kind == PortableValue::Kind::StringVal)
					ev.name = call.args[*ev.name_param_index].str_val;
			}
			if (ev.value_param_index.has_value() && *ev.value_param_index < call.args.size())
			{
				if (call.args[*ev.value_param_index].kind == PortableValue::Kind::IntVal)
				{
					ev.value = call.args[*ev.value_param_index].int_val;
					ev.has_value = true;
				}
			}
			if (call.conditional)
				ev.conditional = true;
			target->enum_values.push_back(std::move(ev));
		}

		for (auto c : ph.constraints)
		{
			substitute_type_ref(c, call, clonedMap);
			target->constraints.push_back(std::move(c));
		}

		if (ph.callback.has_value())
		{
			CallbackInfo cb = *ph.callback;
			if (cb.param_index.has_value() && *cb.param_index < call.args.size())
			{
				if (call.args[*cb.param_index].kind == PortableValue::Kind::CallbackVal)
					cb = call.args[*cb.param_index].callback;
			}
			target->callback = std::move(cb);
		}

		if (ph.type.has_value())
		{
			TypeRef tr = *ph.type;
			substitute_type_ref(tr, call, clonedMap);
			target->type = std::move(tr);
		}
		if (ph.return_type.has_value())
		{
			TypeRef tr = *ph.return_type;
			substitute_type_ref(tr, call, clonedMap);
			target->return_type = std::move(tr);
		}

		// Merge effects
		if (ph.effects.may_throw.has_value()) target->effects.may_throw = ph.effects.may_throw;
		if (ph.effects.mutates_instance.has_value()) target->effects.mutates_instance = ph.effects.mutates_instance;
		if (ph.effects.mutates_static.has_value()) target->effects.mutates_static = ph.effects.mutates_static;
		if (ph.effects.mutates_arguments.has_value()) target->effects.mutates_arguments = ph.effects.mutates_arguments;
		if (ph.effects.has_unknown_side_effects.has_value()) target->effects.has_unknown_side_effects = ph.effects.has_unknown_side_effects;
		if (ph.effects.pure.has_value()) target->effects.pure = ph.effects.pure;
		if (ph.effects.instance_escape.has_value()) target->effects.instance_escape = ph.effects.instance_escape;
		for (auto tt : ph.effects.throws_types)
		{
			substitute_type_ref(tt, call, clonedMap);
			target->effects.throws_types.push_back(std::move(tt));
		}
	}

	void SymbolDatabase::replay_deferred_calls()
	{
		for (const DeferredHelperCall& call : m_deferredCalls)
		{
			auto it = m_helpers.find(call.helper_key);
			if (it == m_helpers.end())
				continue;

			const HelperSummary& summary = it->second;
			std::map<SymbolId, SymbolId> clonedMap;

			const std::size_t n = std::min(summary.param_placeholders.size(), call.args.size());
			for (std::size_t i = 0; i < n; ++i)
			{
				const SymbolId phId = summary.param_placeholders[i];
				if (phId == 0)
					continue;

				SymbolId targetId = 0;
				const PortableValue& arg = call.args[i];
				if (arg.kind == PortableValue::Kind::SymbolRef)
					targetId = arg.symbol_id;
				else if (arg.kind == PortableValue::Kind::TypeRefVal && arg.type_ref.kind == TypeRef::Kind::Symbol)
					targetId = arg.type_ref.symbol_id;
				else if (arg.kind == PortableValue::Kind::SlotRef ||
					(arg.kind == PortableValue::Kind::TypeRefVal && arg.type_ref.kind == TypeRef::Kind::Slot))
				{
					std::string key = (arg.kind == PortableValue::Kind::SlotRef) ? arg.str_val : arg.type_ref.name;
					std::set<std::string> visited;
					PortableValue resolved = resolve_slot_value(key, visited);
					if (resolved.kind == PortableValue::Kind::SymbolRef)
						targetId = resolved.symbol_id;
					else if (resolved.kind == PortableValue::Kind::TypeRefVal && resolved.type_ref.kind == TypeRef::Kind::Symbol)
						targetId = resolved.type_ref.symbol_id;
				}

				if (targetId != 0)
					apply_helper_placeholder_to_target(phId, targetId, call, clonedMap);
			}
		}
	}

	void SymbolDatabase::merge_node_into(SymbolId srcId, SymbolId dstId, std::map<SymbolId, SymbolId>& remap)
	{
		if (srcId == 0 || dstId == 0 || srcId == dstId)
			return;
		SymbolNode* src = get_symbol(srcId);
		SymbolNode* dst = get_symbol(dstId);
		if (!src || !dst || src->merged_away || dst->merged_away)
			return;

		// Remove src from its old parent's children list.
		if (src->parent_id != 0)
		{
			if (SymbolNode* oldParent = get_symbol(src->parent_id))
			{
				auto& ch = oldParent->children;
				ch.erase(std::remove(ch.begin(), ch.end(), srcId), ch.end());
			}
		}

		for (const auto& loc : src->locations)
			dst->add_location(loc);

		if (src->is_global) dst->is_global = true;
		if (dst->accessibility.empty() && !src->accessibility.empty()) dst->accessibility = src->accessibility;
		if (dst->linking.empty() && !src->linking.empty()) dst->linking = src->linking;
		if (!dst->type.has_value() && src->type.has_value()) dst->type = src->type;
		if (!dst->return_type.has_value() && src->return_type.has_value()) dst->return_type = src->return_type;
		if (!dst->is_flags.has_value() && src->is_flags.has_value()) dst->is_flags = src->is_flags;
		if (!dst->is_async.has_value() && src->is_async.has_value()) dst->is_async = src->is_async;
		if (!dst->opaque_bytes.has_value() && src->opaque_bytes.has_value()) dst->opaque_bytes = src->opaque_bytes;

		for (auto& imp : src->implements)
			dst->implements.push_back(std::move(imp));
		for (auto& p : src->parameters)
			dst->parameters.push_back(std::move(p));
		for (auto& ev : src->enum_values)
			dst->enum_values.push_back(std::move(ev));
		for (auto& c : src->constraints)
			dst->constraints.push_back(std::move(c));
		if (!dst->callback.has_value() && src->callback.has_value())
			dst->callback = std::move(src->callback);

		if (src->effects.may_throw.has_value()) dst->effects.may_throw = src->effects.may_throw;
		if (src->effects.mutates_instance.has_value()) dst->effects.mutates_instance = src->effects.mutates_instance;
		if (src->effects.mutates_static.has_value()) dst->effects.mutates_static = src->effects.mutates_static;
		if (src->effects.mutates_arguments.has_value()) dst->effects.mutates_arguments = src->effects.mutates_arguments;
		if (src->effects.has_unknown_side_effects.has_value()) dst->effects.has_unknown_side_effects = src->effects.has_unknown_side_effects;
		if (src->effects.pure.has_value()) dst->effects.pure = src->effects.pure;
		if (src->effects.instance_escape.has_value()) dst->effects.instance_escape = src->effects.instance_escape;
		for (auto& tt : src->effects.throws_types)
			dst->effects.throws_types.push_back(std::move(tt));

		// Transfer children.
		for (SymbolId childId : src->children)
		{
			if (SymbolNode* child = get_symbol(childId))
			{
				child->parent_id = dstId;
				dst->children.push_back(childId);
			}
		}
		src->children.clear();
		src->merged_away = true;
		remap[srcId] = dstId;
	}

	void SymbolDatabase::merge_attached_and_namespaces()
	{
		std::map<SymbolId, SymbolId> remap;

		bool changed = true;
		while (changed)
		{
			changed = false;

			// 1. Merge attachment stubs pointing to slots or explicit target IDs.
			for (SymbolId id = 1; id < m_nodes.size(); ++id)
			{
				SymbolNode& node = m_nodes[id];
				if (node.merged_away || node.is_helper_placeholder)
					continue;

				SymbolId targetId = 0;
				if (!node.attached_to_slot.empty())
				{
					std::set<std::string> visited;
					PortableValue resolved = resolve_slot_value(node.attached_to_slot, visited);
					if (resolved.kind == PortableValue::Kind::SymbolRef)
						targetId = resolve_canonical_id(resolved.symbol_id, remap);
					else if (resolved.kind == PortableValue::Kind::TypeRefVal && resolved.type_ref.kind == TypeRef::Kind::Symbol)
						targetId = resolve_canonical_id(resolved.type_ref.symbol_id, remap);
				}
				else if (node.attached_to_id != 0)
				{
					targetId = resolve_canonical_id(node.attached_to_id, remap);
				}

				if (targetId != 0 && targetId != id)
				{
					if (SymbolNode* targetNode = get_symbol(targetId))
					{
						if (!targetNode->merged_away && !targetNode->is_helper_placeholder)
						{
							merge_node_into(id, targetId, remap);
							changed = true;
						}
					}
				}
			}

			// 2. Merge namespaces sharing the same (canonical_parent_id, name).
			std::map<std::pair<SymbolId, std::string>, SymbolId> nsMap;
			for (SymbolId id = 1; id < m_nodes.size(); ++id)
			{
				SymbolNode& node = m_nodes[id];
				if (node.merged_away || node.is_helper_placeholder || node.kind != SymbolKind::Namespace)
					continue;
				if (node.is_root_namespace)
					continue;

				SymbolId canonParent = resolve_canonical_id(node.parent_id, remap);
				node.parent_id = canonParent;
				auto key = std::make_pair(canonParent, node.name);
				auto it = nsMap.find(key);
				if (it == nsMap.end())
				{
					nsMap.emplace(std::move(key), id);
				}
				else if (it->second != id)
				{
					merge_node_into(id, it->second, remap);
					changed = true;
				}
			}
		}

		// Clean any remaining attached stubs that couldn't resolve (keep them visible so user sees unresolved attachments if any,
		// or mark parent under root if parent_id == 0).
		for (SymbolId id = 1; id < m_nodes.size(); ++id)
		{
			SymbolNode& node = m_nodes[id];
			if (node.merged_away || node.is_helper_placeholder || node.is_root_namespace)
				continue;
			if (node.parent_id != 0)
				node.parent_id = resolve_canonical_id(node.parent_id, remap);
		}

		finalize_all_type_refs(remap);
	}

	void SymbolDatabase::finalize_all_type_refs(const std::map<SymbolId, SymbolId>& remap)
	{
		for (SymbolId id = 1; id < m_nodes.size(); ++id)
		{
			SymbolNode& node = m_nodes[id];
			if (node.merged_away || node.is_helper_placeholder)
				continue;

			std::set<std::string> visited;
			if (node.type)
				resolve_type_ref(*node.type, remap, visited);
			if (node.return_type)
				resolve_type_ref(*node.return_type, remap, visited);
			for (auto& imp : node.implements)
			{
				std::set<std::string> v;
				resolve_type_ref(imp.interface, remap, v);
			}
			for (auto& p : node.parameters)
			{
				std::set<std::string> v;
				resolve_type_ref(p.type, remap, v);
			}
			for (auto& c : node.constraints)
			{
				std::set<std::string> v;
				resolve_type_ref(c, remap, v);
			}
			for (auto& tt : node.effects.throws_types)
			{
				std::set<std::string> v;
				resolve_type_ref(tt, remap, v);
			}
		}
	}

	void SymbolDatabase::finalize()
	{
		replay_deferred_calls();
		merge_attached_and_namespaces();
	}

	std::string SymbolDatabase::compute_qualified_name(SymbolId id) const
	{
		std::vector<std::string> parts;
		std::set<SymbolId> visited;
		SymbolId cur = id;
		while (cur != 0 && visited.insert(cur).second)
		{
			const SymbolNode* node = get_symbol(cur);
			if (!node)
				break;
			if (node->is_root_namespace)
				break;
			parts.push_back(node->name);
			cur = node->parent_id;
		}
		std::reverse(parts.begin(), parts.end());
		std::string result;
		for (std::size_t i = 0; i < parts.size(); ++i)
		{
			if (i != 0)
				result += ".";
			result += parts[i];
		}
		return result;
	}

	static nlohmann::json serialize_loc(const SourceLocInfo& loc)
	{
		return nlohmann::json{
			{ "file", loc.file },
			{ "line", loc.line },
			{ "column", loc.column }
		};
	}

	nlohmann::json SymbolDatabase::serialize_type_ref(const TypeRef& ref) const
	{
		switch (ref.kind)
		{
			case TypeRef::Kind::Empty:
				return nullptr;
			case TypeRef::Kind::Primitive:
				return nlohmann::json{
					{ "kind", "primitive" },
					{ "name", ref.name }
				};
			case TypeRef::Kind::Standard:
				return nlohmann::json{
					{ "kind", "standard" },
					{ "name", ref.name }
				};
			case TypeRef::Kind::Symbol:
			{
				nlohmann::json j{
					{ "kind", "symbol" },
					{ "symbol_id", ref.symbol_id }
				};
				std::string qname = compute_qualified_name(ref.symbol_id);
				if (!qname.empty())
					j["qualified_name"] = qname;
				return j;
			}
			case TypeRef::Kind::Slot:
				return nlohmann::json{
					{ "kind", "unresolved_slot" },
					{ "slot", ref.name }
				};
			case TypeRef::Kind::Array:
			{
				nlohmann::json j{
					{ "kind", "array" },
					{ "element_type", ref.inner ? serialize_type_ref(*ref.inner) : nlohmann::json(nullptr) }
				};
				if (ref.array_size.has_value())
					j["size"] = *ref.array_size;
				return j;
			}
			case TypeRef::Kind::Generic:
			{
				nlohmann::json args = nlohmann::json::array();
				for (const auto& a : ref.type_args)
					args.push_back(serialize_type_ref(a));
				return nlohmann::json{
					{ "kind", "generic" },
					{ "base_type", ref.inner ? serialize_type_ref(*ref.inner) : nlohmann::json(nullptr) },
					{ "type_arguments", std::move(args) }
				};
			}
			case TypeRef::Kind::Nullable:
				return nlohmann::json{
					{ "kind", "nullable" },
					{ "inner_type", ref.inner ? serialize_type_ref(*ref.inner) : nlohmann::json(nullptr) }
				};
			case TypeRef::Kind::ParamRef:
				return nlohmann::json{
					{ "kind", "param_ref" },
					{ "param_index", ref.param_index }
				};
			case TypeRef::Kind::UnresolvedExpr:
				return nlohmann::json{
					{ "kind", "unresolved_expr" },
					{ "expr", ref.name }
				};
		}
		return nullptr;
	}

	static nlohmann::json serialize_node_common(
		const SymbolDatabase& db,
		const SymbolNode& node,
		const std::string& qname,
		const std::function<nlohmann::json(const TypeRef&)>& serType)
	{
		nlohmann::json j;
		j["id"] = node.id;
		j["kind"] = symbol_kind_name(node.kind);
		j["name"] = node.name;
		if (!qname.empty())
			j["qualified_name"] = qname;

		if (!node.attached_to_slot.empty())
			j["unresolved_attached_slot"] = node.attached_to_slot;
		if (node.is_root_namespace)
			j["is_root"] = true;
		if (node.is_global)
			j["is_global"] = true;
		if (node.conditional)
			j["conditional"] = true;
		if (!node.accessibility.empty())
			j["accessibility"] = node.accessibility;
		if (!node.linking.empty())
			j["linking"] = node.linking;
		if (node.type.has_value())
			j["type"] = serType(*node.type);
		if (node.return_type.has_value())
			j["return_type"] = serType(*node.return_type);
		if (!node.operator_token.empty())
			j["operator_token"] = node.operator_token;
		if (node.is_cast_operator.has_value())
			j["is_cast_operator"] = *node.is_cast_operator;
		if (node.is_flags.has_value())
			j["is_flags"] = *node.is_flags;
		if (node.is_async.has_value())
			j["is_async"] = *node.is_async;
		if (node.is_getter.has_value())
			j["is_getter"] = *node.is_getter;
		if (node.is_backing_field.has_value())
			j["is_backing_field"] = *node.is_backing_field;
		if (node.opaque_bytes.has_value())
			j["opaque_bytes"] = *node.opaque_bytes;

		if (!node.implements.empty())
		{
			nlohmann::json imps = nlohmann::json::array();
			for (const auto& imp : node.implements)
			{
				nlohmann::json item;
				item["interface"] = serType(imp.interface);
				if (imp.conditional)
					item["conditional"] = true;
				if (imp.location.valid())
					item["location"] = serialize_loc(imp.location);
				imps.push_back(std::move(item));
			}
			j["implements"] = std::move(imps);
		}

		if (!node.parameters.empty())
		{
			nlohmann::json params = nlohmann::json::array();
			for (const auto& p : node.parameters)
			{
				params.push_back({
					{ "name", p.name },
					{ "type", serType(p.type) },
					{ "escape_contract", p.escape_contract }
				});
			}
			j["parameters"] = std::move(params);
		}

		if (!node.enum_values.empty())
		{
			nlohmann::json vals = nlohmann::json::array();
			for (const auto& ev : node.enum_values)
			{
				nlohmann::json item{
					{ "name", ev.name }
				};
				if (ev.has_value)
					item["value"] = ev.value;
				if (!ev.raw_expr.empty())
					item["raw_expr"] = ev.raw_expr;
				if (ev.conditional)
					item["conditional"] = true;
				if (ev.location.valid())
					item["location"] = serialize_loc(ev.location);
				vals.push_back(std::move(item));
			}
			j["enum_values"] = std::move(vals);
		}

		if (!node.constraints.empty())
		{
			nlohmann::json cs = nlohmann::json::array();
			for (const auto& c : node.constraints)
				cs.push_back(serType(c));
			j["constraints"] = std::move(cs);
		}

		if (node.callback.has_value())
		{
			nlohmann::json cb{
				{ "kind", node.callback->kind },
				{ "is_async", node.callback->is_async }
			};
			if (!node.callback->name.empty())
				cb["name"] = node.callback->name;
			if (!node.callback->signature.empty())
				cb["signature"] = node.callback->signature;
			if (node.callback->location.valid())
				cb["location"] = serialize_loc(node.callback->location);
			j["callback"] = std::move(cb);
		}

		if (node.effects.has_any())
		{
			nlohmann::json eff;
			if (node.effects.may_throw.has_value())
				eff["may_throw"] = *node.effects.may_throw;
			if (node.effects.mutates_instance.has_value())
				eff["mutates_instance"] = *node.effects.mutates_instance;
			if (node.effects.mutates_static.has_value())
				eff["mutates_static"] = *node.effects.mutates_static;
			if (node.effects.mutates_arguments.has_value())
				eff["mutates_arguments"] = *node.effects.mutates_arguments;
			if (node.effects.has_unknown_side_effects.has_value())
				eff["has_unknown_side_effects"] = *node.effects.has_unknown_side_effects;
			if (node.effects.pure.has_value())
				eff["pure"] = *node.effects.pure;
			if (node.effects.instance_escape.has_value())
				eff["instance_escape"] = *node.effects.instance_escape;
			if (!node.effects.throws_types.empty())
			{
				nlohmann::json tt = nlohmann::json::array();
				for (const auto& t : node.effects.throws_types)
					tt.push_back(serType(t));
				eff["throws_types"] = std::move(tt);
			}
			j["effects"] = std::move(eff);
		}

		if (!node.locations.empty())
		{
			nlohmann::json locs = nlohmann::json::array();
			for (const auto& loc : node.locations)
				locs.push_back(serialize_loc(loc));
			j["locations"] = std::move(locs);
		}

		(void)db;
		return j;
	}

	nlohmann::json SymbolDatabase::serialize_node_hierarchical(SymbolId id) const
	{
		const SymbolNode* node = get_symbol(id);
		if (!node || node->merged_away || node->is_helper_placeholder)
			return nullptr;

		auto serType = [this](const TypeRef& r) { return serialize_type_ref(r); };
		nlohmann::json j = serialize_node_common(*this, *node, compute_qualified_name(id), serType);

		nlohmann::json children = nlohmann::json::array();
		for (SymbolId childId : node->children)
		{
			const SymbolNode* child = get_symbol(childId);
			if (!child || child->merged_away || child->is_helper_placeholder)
				continue;
			children.push_back(serialize_node_hierarchical(childId));
		}
		if (!children.empty() || node->kind == SymbolKind::Namespace)
			j["children"] = std::move(children);

		return j;
	}

	nlohmann::json SymbolDatabase::serialize_node_flat(SymbolId id) const
	{
		const SymbolNode* node = get_symbol(id);
		if (!node || node->merged_away || node->is_helper_placeholder)
			return nullptr;

		auto serType = [this](const TypeRef& r) { return serialize_type_ref(r); };
		nlohmann::json j = serialize_node_common(*this, *node, compute_qualified_name(id), serType);
		j["parent_id"] = node->parent_id;

		nlohmann::json childIds = nlohmann::json::array();
		for (SymbolId childId : node->children)
		{
			const SymbolNode* child = get_symbol(childId);
			if (child && !child->merged_away && !child->is_helper_placeholder)
				childIds.push_back(childId);
		}
		j["children_ids"] = std::move(childIds);
		return j;
	}

	nlohmann::json SymbolDatabase::to_json(bool flat) const
	{
		std::map<std::string, std::size_t> counts;
		std::size_t total = 0;

		for (SymbolId id = 1; id < m_nodes.size(); ++id)
		{
			const SymbolNode& node = m_nodes[id];
			if (node.merged_away || node.is_helper_placeholder || node.is_root_namespace)
				continue;
			++counts[symbol_kind_name(node.kind)];
			++total;
		}

		nlohmann::json summary = nlohmann::json::object();
		for (const auto& [k, v] : counts)
			summary[k] = v;
		summary["total_symbols"] = total;

		nlohmann::json rootJson;
		rootJson["schema_version"] = 1;
		rootJson["scanned_files"] = m_scannedFiles;
		rootJson["summary"] = std::move(summary);

		if (!m_diagnostics.empty())
		{
			nlohmann::json diags = nlohmann::json::array();
			for (const auto& d : m_diagnostics)
			{
				nlohmann::json dj{ { "message", d.message } };
				if (d.location.valid())
					dj["location"] = serialize_loc(d.location);
				diags.push_back(std::move(dj));
			}
			rootJson["diagnostics"] = std::move(diags);
		}

		if (flat)
		{
			nlohmann::json syms = nlohmann::json::array();
			for (SymbolId id = 1; id < m_nodes.size(); ++id)
			{
				const SymbolNode& node = m_nodes[id];
				if (node.merged_away || node.is_helper_placeholder)
					continue;
				syms.push_back(serialize_node_flat(id));
			}
			rootJson["symbols"] = std::move(syms);
		}
		else
		{
			rootJson["root"] = serialize_node_hierarchical(m_rootNamespaceId);

			// Include any orphan/detached symbols whose parent_id == 0 (besides root)
			nlohmann::json orphans = nlohmann::json::array();
			for (SymbolId id = 1; id < m_nodes.size(); ++id)
			{
				const SymbolNode& node = m_nodes[id];
				if (node.merged_away || node.is_helper_placeholder || node.is_root_namespace)
					continue;
				if (node.parent_id == 0)
					orphans.push_back(serialize_node_hierarchical(id));
			}
			if (!orphans.empty())
				rootJson["detached"] = std::move(orphans);
		}

		return rootJson;
	}
}
