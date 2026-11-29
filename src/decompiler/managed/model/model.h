#pragma once

#include "base/list/list.h"
#include "loader/clr/metadata/metadata.h"
#include "cil/instruction/instruction.h"
#include "decompiler/namer/namer.h"

namespace loader {

	class binary;

}

namespace decompiler::managed {

	enum class value_kind : uint8_t {

		UNKNOWN,
		NOTHING,
		BOOL,
		CHAR,
		INT8,
		UINT8,
		INT16,
		UINT16,
		INT32,
		UINT32,
		INT64,
		UINT64,
		FLOAT32,
		FLOAT64,
		NATIVE,
		UNATIVE,
		STRING,
		OBJECT,
		CLASS,
		VALUE,
		ARRAY,
		POINTER,
		BYREF,
		GENERIC,
		NULL_VALUE,
		TYPED_REFERENCE,

	};

	struct sig_type {

		const uint8_t* at = nullptr;
		const uint8_t* end = nullptr;
		int32_t context = -1;
		uint32_t token = 0;
		value_kind kind = value_kind::UNKNOWN;

	};

	struct generic_args {

		const uint8_t* type_args [ 16 ] = { };
		const uint8_t* type_ends [ 16 ] = { };
		const uint8_t* method_args [ 16 ] = { };
		const uint8_t* method_ends [ 16 ] = { };
		int32_t type_count = 0;
		int32_t method_count = 0;
		int32_t parent = -1;

	};

	struct method_shape {

		bool ok = false;
		bool has_this = false;
		bool explicit_this = false;
		bool vararg = false;
		uint32_t generic_count = 0;
		sig_type result;
		sig_type params [ 64 ];
		int32_t count = 0;

	};

	struct member_ref {

		const char* name = "";
		uint32_t token = 0;
		uint32_t owner = 0;
		int32_t method = -1;
		int32_t field = -1;
		uint32_t signature = 0;
		int32_t context = -1;
		uint32_t flags = 0;
		bool is_field = false;

	};

	enum class node_kind : uint8_t {

		INT,
		LONG,
		REAL,
		FLOAT,
		STRING,
		NULL_REF,
		BOOL,
		CHAR,
		SELF,
		BASE,
		ARG,
		LOCAL,
		SLOT,
		TEMP,
		CATCH_VALUE,
		UNARY,
		BINARY,
		COMPARE,
		LOGIC_NOT,
		AND_ALSO,
		OR_ELSE,
		TERNARY,
		CALL,
		NEW_OBJECT,
		NEW_ARRAY,
		FIELD,
		STATIC_FIELD,
		ELEMENT,
		LENGTH,
		CAST,
		AS,
		IS,
		CONVERT,
		BOX,
		ADDRESS,
		DEREF,
		TYPE_OF,
		TOKEN,
		SIZE_OF,
		FUNCTION,
		DEFAULT,
		STACK_ALLOC,
		ARG_LIST,
		CALL_INDIRECT,
		INTRINSIC,
		AWAIT,
		CAPTURED,
		LAMBDA,

	};

	enum class op_kind : uint8_t {

		ADD,
		SUB,
		MUL,
		DIV,
		REM,
		AND,
		OR,
		XOR,
		SHL,
		SHR,
		NEG,
		NOT,
		EQ,
		NE,
		LT,
		LE,
		GT,
		GE,
		NONE,

	};

	enum class call_shape : uint8_t {

		PLAIN,
		GETTER,
		SETTER,
		INDEX_GET,
		INDEX_SET,
		EVENT_ADD,
		EVENT_REMOVE,
		OPERATOR,
		IMPLICIT,
		EXPLICIT,
		CONCAT,
		BASE_CTOR,
		THIS_CTOR,
		DELEGATE,
		INVOKE,

	};

	constexpr uint8_t node_unsigned = 1;
	constexpr uint8_t node_virtual = 2;
	constexpr uint8_t node_shared = 4;
	constexpr uint8_t node_out = 8;
	constexpr uint8_t node_initialized = 16;
	constexpr uint8_t node_checked = 32;

	struct il_node {

		node_kind kind = node_kind::INT;
		op_kind op = op_kind::NONE;
		call_shape shape = call_shape::PLAIN;
		uint8_t flags = 0;
		int32_t a = -1;
		int32_t b = -1;
		int32_t c = -1;
		int32_t first = 0;
		int32_t count = 0;
		uint32_t token = 0;
		int64_t value = 0;
		double real = 0.0;
		const char* name = nullptr;
		int32_t skip = 0;
		uint64_t target = 0;
		sig_type type;
		member_ref member;

	};

	enum class step_kind : uint8_t {

		EXPRESSION,
		STORE,
		RETURN,
		THROW,
		RETHROW,
		COMMENT,
		YIELD_RETURN,
		YIELD_BREAK,

	};

	struct il_step {

		step_kind kind = step_kind::EXPRESSION;
		int32_t target = -1;
		int32_t value = -1;
		uint64_t address = 0;

	};

	enum class exit_kind : uint8_t {

		FALL,
		JUMP,
		BRANCH,
		SWITCH,
		RETURN,
		THROW,
		RETHROW,
		LEAVE,
		END_FINALLY,
		END_FILTER,
		NONE,

	};

	struct il_block {

		uint32_t start = 0;
		uint32_t end = 0;
		uint64_t address = 0;
		uint64_t last_address = 0;
		int32_t first_instruction = 0;
		int32_t instruction_count = 0;
		exit_kind exit = exit_kind::NONE;
		int32_t condition = -1;
		int32_t value = -1;
		int32_t taken = -1;
		int32_t fall = -1;
		base::list < int32_t > cases;
		base::list < uint32_t > strings;
		bool string_switch = false;
		base::list < il_step > steps;
		int32_t scope = 0;
		int32_t entry_depth = -1;
		int32_t first_slot = 0;
		int32_t entry_value = -1;
		bool simulated = false;
		bool absorbed = false;
		bool reachable = false;

	};

	enum class scope_kind : uint8_t {

		METHOD,
		TRY,
		CATCH,
		FINALLY,
		FAULT,
		FILTER,
		FILTER_HANDLER,

	};

	struct il_scope {

		scope_kind kind = scope_kind::METHOD;
		int32_t parent = -1;
		uint32_t start = 0;
		uint32_t end = 0;
		int32_t region = -1;
		uint32_t catch_type = 0;
		int32_t filter = -1;
		int32_t entry = -1;
		int32_t continuation = -1;
		int32_t depth = 0;

	};

	struct il_region {

		uint32_t try_start = 0;
		uint32_t try_end = 0;
		int32_t try_scope = -1;
		base::list < int32_t > handlers;

	};

	struct loop_info {

		int32_t header = -1;
		int32_t follow = -1;
		int32_t scope = 0;
		base::list < uint8_t > body;

	};

	enum class statement_kind : uint8_t {

		STEP,
		LABEL,
		GOTO,
		BREAK,
		CONTINUE,
		IF,
		WHILE,
		DO_WHILE,
		FOR,
		SWITCH,
		TRY,
		DECLARE,
		FOREACH,
		USING,
		LOCK,

	};

	struct cs_statement {

		statement_kind kind = statement_kind::STEP;
		il_step step;
		int32_t condition = -1;
		int32_t body = -1;
		int32_t other = -1;
		int32_t init = -1;
		int32_t next = -1;
		int32_t block = -1;
		int32_t first_section = 0;
		int32_t section_count = 0;
		int32_t first_catch = 0;
		int32_t catch_count = 0;
		int64_t shift = 0;
		uint64_t address = 0;

	};

	struct cs_list {

		base::list < int32_t > items;

	};

	struct cs_section {

		base::list < int64_t > labels;
		base::list < uint32_t > strings;
		bool fallback = false;
		int32_t body = -1;

	};

	struct cs_catch {

		scope_kind kind = scope_kind::CATCH;
		uint32_t type = 0;
		int32_t variable = -1;
		bool named = false;
		int32_t filter = -1;
		int32_t body = -1;
		uint64_t address = 0;

	};

	enum class context_kind : uint8_t {

		LOOP,
		SWITCH,

	};

	struct flow_context {

		context_kind kind = context_kind::LOOP;
		int32_t header = -1;
		int32_t follow = -1;

	};

	enum class machine_kind : uint8_t {

		NONE,
		ASYNC,
		ITERATOR,

	};

	struct captured_var {

		int32_t field = -1;
		const char* name = "";
		sig_type type;
		int32_t mapped = -1;
		bool parameter = false;
		bool self = false;
		bool declare = false;

	};

	struct method_state {

		const loader::clr::model* source = nullptr;
		const loader::binary* file = nullptr;
		decompiler::namer* names = nullptr;
		uint64_t rename_key = 0;
		int32_t method = -1;
		int32_t owner = -1;
		int32_t shown_method = -1;
		int32_t depth = 0;
		machine_kind machine = machine_kind::NONE;
		bool display_self = false;
		base::list < captured_var > captured;
		base::list < int32_t > field_inits;
		int32_t chained = -1;
		uint64_t code = 0;
		uint32_t code_size = 0;
		const uint8_t* bytes = nullptr;
		base::list < cil::instruction > code_items;
		base::list < uint32_t > offsets;
		base::list < int32_t > block_at;
		base::list < il_block > blocks;
		base::list < il_node > nodes;
		base::list < int32_t > arguments;
		base::list < sig_type > locals;
		base::list < sig_type > params;
		base::list < sig_type > slots;
		base::list < sig_type > temps;
		sig_type result;
		bool has_this = false;
		bool is_ctor = false;
		base::list < il_scope > scopes;
		base::list < il_region > regions;
		base::list < generic_args > contexts;
		base::list < base::list < int32_t > > succs;
		base::list < base::list < int32_t > > preds;
		base::list < int32_t > order;
		base::list < int32_t > idom;
		base::list < int32_t > ipdom;
		base::list < int32_t > rank;
		base::list < loop_info > loops;
		base::list < int32_t > loop_of;
		base::list < uint8_t > loop_open;
		base::list < uint8_t > emitted;
		base::list < uint8_t > labeled;
		base::list < flow_context > contexts_open;
		base::list < cs_statement > statements;
		base::list < cs_list > lists;
		base::list < cs_section > sections;
		base::list < cs_catch > catches;
		int32_t body = -1;
		int32_t emit_scope = 0;
		int32_t leave_list = -1;
		int32_t exception_name = 0;
		bool failed = false;

	};

	int32_t add_node ( method_state& state, node_kind kind );

	int32_t add_constant ( method_state& state, int64_t value, value_kind kind );

	int32_t add_list ( method_state& state );

	int32_t add_statement ( method_state& state, statement_kind kind );

	void append ( method_state& state, int32_t list, int32_t statement );

	sig_type kind_type ( value_kind kind );

	bool is_constant ( const il_node& item );

	bool is_reference ( value_kind kind );

	bool is_integer ( value_kind kind );

	bool same_node ( const method_state& state, int32_t a, int32_t b );

	bool uses_node ( const method_state& state, int32_t tree, int32_t wanted );

	bool pure_node ( const method_state& state, int32_t index );

}
