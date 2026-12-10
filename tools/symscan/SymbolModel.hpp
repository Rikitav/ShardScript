#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

namespace symscan
{
	using SymbolId = std::uint64_t;

	enum class SymbolKind
	{
		Namespace,
		Struct,
		Interface,
		Delegate,
		Enum,
		Field,
		Method,
		Constructor,
		Operator,
		Property,
		Indexator,
		Accessor,
		TypeParameter,
	};

	const char* symbol_kind_name(SymbolKind kind);

	struct SourceLocInfo
	{
		std::string file;
		unsigned line = 0;
		unsigned column = 0;

		bool valid() const { return !file.empty() && line != 0; }
		bool operator==(const SourceLocInfo& other) const
		{
			return file == other.file && line == other.line && column == other.column;
		}
	};

	struct TypeRef
	{
		enum class Kind
		{
			Empty,
			Primitive,
			Standard,
			Symbol,
			Slot,
			Array,
			Generic,
			Nullable,
			ParamRef,
			UnresolvedExpr,
		};

		Kind kind = Kind::Empty;
		std::string name; // Primitive name, StandardTypes name, Slot key, or UnresolvedExpr text
		SymbolId symbol_id = 0;
		std::size_t param_index = 0;
		std::shared_ptr<TypeRef> inner;
		std::optional<std::uint64_t> array_size;
		std::vector<TypeRef> type_args;

		bool is_empty() const { return kind == Kind::Empty; }

		static TypeRef make_empty() { return TypeRef{}; }
		static TypeRef make_primitive(std::string primName)
		{
			TypeRef r;
			r.kind = Kind::Primitive;
			r.name = std::move(primName);
			return r;
		}
		static TypeRef make_standard(std::string stdName)
		{
			TypeRef r;
			r.kind = Kind::Standard;
			r.name = std::move(stdName);
			return r;
		}
		static TypeRef make_symbol(SymbolId id)
		{
			TypeRef r;
			r.kind = Kind::Symbol;
			r.symbol_id = id;
			return r;
		}
		static TypeRef make_slot(std::string slotKey)
		{
			TypeRef r;
			r.kind = Kind::Slot;
			r.name = std::move(slotKey);
			return r;
		}
		static TypeRef make_array(TypeRef elem, std::optional<std::uint64_t> size = std::nullopt)
		{
			TypeRef r;
			r.kind = Kind::Array;
			r.inner = std::make_shared<TypeRef>(std::move(elem));
			r.array_size = size;
			return r;
		}
		static TypeRef make_generic(TypeRef base, std::vector<TypeRef> args)
		{
			TypeRef r;
			r.kind = Kind::Generic;
			r.inner = std::make_shared<TypeRef>(std::move(base));
			r.type_args = std::move(args);
			return r;
		}
		static TypeRef make_nullable(TypeRef elem)
		{
			TypeRef r;
			r.kind = Kind::Nullable;
			r.inner = std::make_shared<TypeRef>(std::move(elem));
			return r;
		}
		static TypeRef make_param_ref(std::size_t idx)
		{
			TypeRef r;
			r.kind = Kind::ParamRef;
			r.param_index = idx;
			return r;
		}
		static TypeRef make_unresolved(std::string expr)
		{
			TypeRef r;
			r.kind = Kind::UnresolvedExpr;
			r.name = std::move(expr);
			return r;
		}
	};

	struct ParamInfo
	{
		std::string name;
		TypeRef type;
		std::string escape_contract = "GLOBAL";
		std::optional<std::size_t> name_param_index;
		std::optional<std::size_t> escape_param_index;
	};

	struct EnumValueInfo
	{
		std::string name;
		std::int64_t value = 0;
		bool has_value = false;
		std::string raw_expr;
		std::optional<std::size_t> name_param_index;
		std::optional<std::size_t> value_param_index;
		bool conditional = false;
		SourceLocInfo location;
	};

	struct CallbackInfo
	{
		bool is_async = false;
		std::string kind; // "lambda", "function", "member_function", "param_ref", "expr"
		std::string name;
		std::string signature;
		std::optional<std::size_t> param_index;
		SourceLocInfo location;
	};

	struct ImplementsInfo
	{
		TypeRef interface;
		bool conditional = false;
		SourceLocInfo location;
	};

	struct EffectInfo
	{
		std::optional<bool> may_throw;
		std::optional<bool> mutates_instance;
		std::optional<bool> mutates_static;
		std::optional<bool> mutates_arguments;
		std::optional<bool> has_unknown_side_effects;
		std::optional<bool> pure;
		std::vector<TypeRef> throws_types;
		std::optional<std::string> instance_escape;

		bool has_any() const
		{
			return may_throw.has_value()
				|| mutates_instance.has_value()
				|| mutates_static.has_value()
				|| mutates_arguments.has_value()
				|| has_unknown_side_effects.has_value()
				|| pure.has_value()
				|| !throws_types.empty()
				|| instance_escape.has_value();
		}
	};

	struct SymbolNode
	{
		SymbolId id = 0;
		SymbolKind kind = SymbolKind::Struct;
		std::string name;
		SymbolId parent_id = 0;

		// Attachment/merging metadata:
		// If created via SymbolBuilder<T>(ctx, existingPtr), this holds the slot or target id
		// so Phase 2 merges all members/effects onto the canonical symbol.
		std::string attached_to_slot;
		SymbolId attached_to_id = 0;

		bool is_root_namespace = false;
		bool is_global = false;
		bool conditional = false;
		bool is_helper_placeholder = false;
		bool merged_away = false;

		std::string accessibility;
		std::string linking;

		std::optional<TypeRef> type;
		std::optional<TypeRef> return_type;
		std::string operator_token;
		std::optional<bool> is_cast_operator;
		std::optional<bool> is_flags;
		std::optional<bool> is_async;
		std::optional<bool> is_getter;
		std::optional<bool> is_backing_field;
		std::optional<std::uint32_t> opaque_bytes;
		std::optional<std::size_t> opaque_bytes_param_index;

		std::vector<ImplementsInfo> implements;
		std::vector<ParamInfo> parameters;
		std::vector<EnumValueInfo> enum_values;
		std::vector<TypeRef> constraints;
		std::optional<CallbackInfo> callback;
		EffectInfo effects;

		std::vector<SymbolId> children;
		std::vector<SourceLocInfo> locations;

		void add_location(const SourceLocInfo& loc);
	};

	// Portable representation of evaluated expressions/arguments stored in slots or helper calls.
	struct PortableValue
	{
		enum class Kind
		{
			Unknown,
			SymbolRef,   // references a SymbolId (e.g. from SymbolBuilder or get_root_namespace)
			TypeRefVal,  // a resolved/deferred TypeRef (primitive, standard, composite, slot, symbol)
			SlotRef,     // reference to a StorageSlot key
			StringVal,
			IntVal,
			BoolVal,
			CallbackVal,
		};

		Kind kind = Kind::Unknown;
		SymbolId symbol_id = 0;
		TypeRef type_ref;
		std::string str_val; // SlotRef key or StringVal
		std::int64_t int_val = 0;
		bool bool_val = false;
		CallbackInfo callback;
		std::optional<std::size_t> param_index; // set when this value came from a helper parameter

		static PortableValue make_unknown() { return PortableValue{}; }
		static PortableValue make_symbol(SymbolId id)
		{
			PortableValue v;
			v.kind = Kind::SymbolRef;
			v.symbol_id = id;
			v.type_ref = TypeRef::make_symbol(id);
			return v;
		}
		static PortableValue make_type(TypeRef tr)
		{
			PortableValue v;
			v.kind = Kind::TypeRefVal;
			v.type_ref = std::move(tr);
			if (v.type_ref.kind == TypeRef::Kind::Symbol)
				v.symbol_id = v.type_ref.symbol_id;
			else if (v.type_ref.kind == TypeRef::Kind::Slot)
				v.str_val = v.type_ref.name;
			return v;
		}
		static PortableValue make_slot(std::string slotKey)
		{
			PortableValue v;
			v.kind = Kind::SlotRef;
			v.str_val = slotKey;
			v.type_ref = TypeRef::make_slot(std::move(slotKey));
			return v;
		}
		static PortableValue make_string(std::string s)
		{
			PortableValue v;
			v.kind = Kind::StringVal;
			v.str_val = std::move(s);
			return v;
		}
		static PortableValue make_int(std::int64_t i)
		{
			PortableValue v;
			v.kind = Kind::IntVal;
			v.int_val = i;
			return v;
		}
		static PortableValue make_bool(bool b)
		{
			PortableValue v;
			v.kind = Kind::BoolVal;
			v.bool_val = b;
			return v;
		}
		static PortableValue make_callback(CallbackInfo cb)
		{
			PortableValue v;
			v.kind = Kind::CallbackVal;
			v.callback = std::move(cb);
			return v;
		}

		TypeRef as_type_ref() const;
	};

	struct HelperSummary
	{
		std::string key;
		std::string qualified_name;
		std::size_t param_count = 0;
		// Index -> placeholder SymbolId (non-zero for SymbolBuilder/SyntaxSymbol params)
		std::vector<SymbolId> param_placeholders;
		std::vector<std::string> param_type_names;
		SourceLocInfo definition_location;
	};

	struct DeferredHelperCall
	{
		std::string helper_key;
		std::vector<PortableValue> args;
		bool conditional = false;
		SourceLocInfo call_location;
	};

	struct DiagnosticNote
	{
		std::string message;
		SourceLocInfo location;
	};

	class SymbolDatabase
	{
	public:
		SymbolDatabase();

		SymbolId root_namespace_id() const { return m_rootNamespaceId; }

		SymbolId allocate_symbol(SymbolKind kind, std::string name, SymbolId parent_id);
		SymbolNode* get_symbol(SymbolId id);
		const SymbolNode* get_symbol(SymbolId id) const;

		// Storage slots & getters (Phase 1 -> Phase 2)
		void record_slot_write(const std::string& slotKey, const PortableValue& val);
		void record_getter_alias(const std::string& getterKey, const std::string& slotKey);
		void record_setter_alias(const std::string& setterKey, const std::string& slotKey);

		// Cross-TU helper summaries & deferred call sites
		void register_helper_summary(HelperSummary summary);
		bool has_helper_summary(const std::string& key) const;
		void record_deferred_call(DeferredHelperCall call);

		void record_scanned_file(const std::string& file);
		void add_diagnostic(std::string message, SourceLocInfo loc = {});

		// Phase 2: resolve slots, replay deferred helpers, merge namespaces & re-attached builders
		void finalize();

		// Emit final JSON model
		nlohmann::json to_json(bool flat = false) const;

		const std::vector<DiagnosticNote>& diagnostics() const { return m_diagnostics; }
		const std::set<std::string>& scanned_files() const { return m_scannedFiles; }

	private:
		std::vector<SymbolNode> m_nodes; // index 0 unused; id == index
		SymbolId m_rootNamespaceId = 0;

		std::map<std::string, std::vector<PortableValue>> m_slotWrites;
		std::map<std::string, std::string> m_getterToSlot;
		std::map<std::string, std::string> m_setterToSlot;

		std::map<std::string, HelperSummary> m_helpers;
		std::vector<DeferredHelperCall> m_deferredCalls;

		std::set<std::string> m_scannedFiles;
		std::vector<DiagnosticNote> m_diagnostics;

		// Resolution helpers
		std::string resolve_slot_chain(const std::string& key, int depth = 0) const;
		PortableValue resolve_slot_value(const std::string& slotKey, std::set<std::string>& visited) const;
		void resolve_type_ref(TypeRef& ref, const std::map<SymbolId, SymbolId>& remap, std::set<std::string>& visitedSlots) const;
		SymbolId resolve_canonical_id(SymbolId id, const std::map<SymbolId, SymbolId>& remap) const;

		void replay_deferred_calls();
		void apply_helper_placeholder_to_target(
			SymbolId placeholderId,
			SymbolId targetId,
			const DeferredHelperCall& call,
			std::map<SymbolId, SymbolId>& clonedMap);
		SymbolId clone_placeholder_child(
			SymbolId srcChildId,
			SymbolId newParentId,
			const DeferredHelperCall& call,
			std::map<SymbolId, SymbolId>& clonedMap);
		void substitute_type_ref(
			TypeRef& ref,
			const DeferredHelperCall& call,
			const std::map<SymbolId, SymbolId>& clonedMap) const;

		void merge_attached_and_namespaces();
		void merge_node_into(SymbolId srcId, SymbolId dstId, std::map<SymbolId, SymbolId>& remap);
		void finalize_all_type_refs(const std::map<SymbolId, SymbolId>& remap);

		std::string compute_qualified_name(SymbolId id) const;
		nlohmann::json serialize_type_ref(const TypeRef& ref) const;
		nlohmann::json serialize_node_hierarchical(SymbolId id) const;
		nlohmann::json serialize_node_flat(SymbolId id) const;
	};
}
