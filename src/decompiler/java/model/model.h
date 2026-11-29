#pragma once

#include "base/list/list.h"
#include "base/writer/writer.h"
#include "decompiler/output/output.h"

namespace decompiler::java {

	enum class type_kind : uint8_t {

		UNKNOWN,
		VOID,
		BOOLEAN,
		BYTE,
		CHAR,
		SHORT,
		INT,
		LONG,
		FLOAT,
		DOUBLE,
		OBJECT,
		NULL_TYPE,

	};

	struct java_type {

		type_kind kind = type_kind::UNKNOWN;
		uint8_t dims = 0;
		int32_t name = -1;
		int32_t generic = -1;

	};

	enum class node_kind : uint8_t {

		INT,
		LONG,
		FLOAT,
		DOUBLE,
		STRING,
		CLASS_LITERAL,
		NULL_REF,
		SELF,
		STORAGE,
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
		ARRAY_LITERAL,
		FIELD,
		STATIC_FIELD,
		ELEMENT,
		LENGTH,
		CAST,
		INSTANCE_OF,
		CAUGHT,
		UNINIT,
		LAMBDA,
		METHOD_REFERENCE,
		CONCAT,
		ASSIGN,
		INCREMENT,
		DYNAMIC,
		METHOD_TYPE,
		METHOD_HANDLE,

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
		USHR,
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

	enum class call_kind : uint8_t {

		STATIC,
		VIRTUAL,
		INTERFACE,
		SPECIAL,
		SUPER,
		CONSTRUCT_SUPER,
		CONSTRUCT_THIS,

	};

	constexpr uint8_t node_postfix = 1;
	constexpr uint8_t node_decrement = 2;
	constexpr uint8_t node_widening = 4;
	constexpr uint8_t node_spilled = 8;
	constexpr uint8_t node_compound = 16;
	constexpr uint8_t node_char = 32;
	constexpr uint8_t node_raw = 64;

	struct member_info {

		int32_t owner = -1;
		int32_t name = -1;
		java_type type;
		int32_t first_param = 0;
		int32_t param_count = 0;
		uint64_t target = 0;
		bool own = false;

	};

	struct node {

		node_kind kind = node_kind::INT;
		op_kind op = op_kind::NONE;
		call_kind call = call_kind::STATIC;
		uint8_t flags = 0;
		int32_t a = -1;
		int32_t b = -1;
		int32_t c = -1;
		int32_t first = 0;
		int32_t count = 0;
		int32_t text = -1;
		int64_t value = 0;
		double real = 0.0;
		int32_t variable = -1;
		java_type type;
		member_info member;

	};

	enum class step_kind : uint8_t {

		EXPRESSION,
		STORE,
		RETURN,
		THROW,
		MONITOR_ENTER,
		MONITOR_EXIT,
		COMMENT,

	};

	struct step {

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
		NONE,

	};

	struct block {

		uint32_t start = 0;
		uint32_t end = 0;
		uint64_t address = 0;
		uint64_t last_address = 0;
		exit_kind exit = exit_kind::NONE;
		int32_t condition = -1;
		int32_t value = -1;
		int32_t taken = -1;
		int32_t fall = -1;
		base::list < int32_t > cases;
		base::list < int64_t > keys;
		base::list < step > steps;
		int32_t scope = 0;
		int32_t entry_depth = -1;
		bool reachable = false;
		bool absorbed = false;
		bool simulated = false;
		bool handler = false;

	};

	struct catch_entry {

		uint32_t start = 0;
		uint32_t end = 0;
		uint32_t target = 0;
		int32_t block = -1;
		java_type type;
		bool any = false;

	};

	enum class scope_kind : uint8_t {

		METHOD,
		TRY,
		CATCH,
		FINALLY,

	};

	struct scope_info {

		scope_kind kind = scope_kind::METHOD;
		int32_t parent = -1;
		int32_t region = -1;
		int32_t entry = -1;
		int32_t continuation = -1;
		int32_t depth = 0;
		int32_t size = 0;
		int32_t exception = -1;
		base::list < java_type > types;
		base::list < uint8_t > member;

	};

	struct region_info {

		int32_t try_scope = -1;
		int32_t finally_scope = -1;
		int32_t finally_block = -1;
		bool finally_ok = false;
		uint32_t start = 0;
		uint32_t end = 0;
		base::list < int32_t > handlers;

	};

	struct loop_info {

		int32_t header = -1;
		int32_t follow = -1;
		int32_t scope = 0;
		int32_t latch = -1;
		bool update = false;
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
		SYNCHRONIZED,

	};

	struct statement {

		statement_kind kind = statement_kind::STEP;
		step item;
		int32_t condition = -1;
		int32_t body = -1;
		int32_t other = -1;
		int32_t init = -1;
		int32_t update = -1;
		int32_t block = -1;
		int32_t label = -1;
		int32_t first_section = 0;
		int32_t section_count = 0;
		int32_t first_catch = 0;
		int32_t catch_count = 0;
		int32_t finally_body = -1;
		int32_t variable = -1;
		uint64_t address = 0;

	};

	struct statement_list {

		base::list < int32_t > items;

	};

	struct switch_section {

		base::list < int64_t > keys;
		bool fallback = false;
		int32_t body = -1;

	};

	struct catch_clause {

		base::list < java_type > types;
		int32_t variable = -1;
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
		int32_t latch = -1;
		int32_t label = -1;
		int32_t statement = -1;

	};

	struct variable_info {

		int32_t name = -1;
		java_type type;
		int32_t storage = -1;
		int32_t param_index = -1;
		int32_t defs = 0;
		int32_t uses = 0;
		uint64_t address = 0;
		bool parameter = false;
		bool self = false;
		bool temporary = false;
		bool named = false;
		bool declared = false;
		bool typed = false;

	};

	struct debug_local {

		int32_t storage = -1;
		uint64_t start = 0;
		uint64_t end = 0;
		int32_t name = -1;
		java_type type;

	};

	struct def_site {

		int32_t block = -1;
		int32_t step = -1;
		int32_t storage = -1;
		int32_t parent = -1;

	};

	struct method_state {

		~method_state ( );

		base::list < wchar_t > names;
		base::list < node > nodes;
		base::list < int32_t > arguments;
		base::list < base::list < int32_t > > groups;
		base::list < java_type > param_types;
		base::list < block > blocks;
		base::list < catch_entry > handlers;
		base::list < scope_info > scopes;
		base::list < region_info > regions;
		base::list < base::list < int32_t > > succs;
		base::list < base::list < int32_t > > preds;
		base::list < base::list < int32_t > > normal_succs;
		base::list < base::list < int32_t > > guards;
		base::list < int32_t > order;
		base::list < int32_t > rank;
		base::list < int32_t > idom;
		base::list < int32_t > ipdom;
		base::list < int32_t > loop_of;
		base::list < loop_info > loops;
		base::list < uint8_t > loop_open;
		base::list < uint8_t > emitted;
		base::list < uint8_t > labeled;
		base::list < flow_context > open;
		base::list < statement > statements;
		base::list < statement_list > lists;
		base::list < switch_section > sections;
		base::list < catch_clause > catches;
		base::list < variable_info > variables;
		base::list < debug_local > debug;
		base::list < def_site > defs;
		base::list < uint8_t > temporary;
		base::list < method_state* > children;
		base::list < int32_t > param_storage;
		base::list < java_type > params;
		base::list < int32_t > param_names;
		base::list < int32_t > capture_names;
		int32_t owner = -1;
		int32_t package = -1;
		int32_t method_name = -1;
		java_type result;
		java_type self_type;
		int32_t self_storage = -1;
		int32_t storage_count = 0;
		int32_t body = -1;
		int32_t label_count = 0;
		int32_t gotos = 0;
		int32_t instruction_count = 0;
		uint64_t code = 0;
		uint64_t key = 0;
		bool is_static = false;
		bool is_ctor = false;
		bool is_init = false;
		bool is_lambda = false;
		bool failed = false;
		const wchar_t* problem = nullptr;
		const method_state* outer = nullptr;
		int32_t outer_first = 0;
		int32_t outer_shift = 0;
		int32_t captured = 0;
		int32_t nesting = 0;

	};

	int32_t add_text ( method_state& state, const wchar_t* text, int32_t length = -1 );

	const wchar_t* text_at ( const method_state& state, int32_t offset );

	bool same_text_at ( const method_state& state, int32_t a, int32_t b );

	bool text_is ( const method_state& state, int32_t offset, const wchar_t* text );

	node& node_at ( method_state& state, int32_t index );

	const node& node_at ( const method_state& state, int32_t index );

	block& block_at ( method_state& state, int32_t index );

	const block& block_at ( const method_state& state, int32_t index );

	int32_t add_node ( method_state& state, node_kind kind );

	int32_t add_int ( method_state& state, int64_t value, type_kind kind );

	int32_t add_binary ( method_state& state, op_kind op, int32_t a, int32_t b, java_type type );

	int32_t add_storage ( method_state& state, int32_t storage, java_type type );

	int32_t copy_node ( method_state& state, int32_t index );

	int32_t add_list ( method_state& state );

	int32_t add_statement ( method_state& state, statement_kind kind );

	void append ( method_state& state, int32_t list, int32_t item );

	java_type kind_type ( type_kind kind );

	java_type object_type ( method_state& state, const wchar_t* name );

	bool is_constant ( const node& item );

	bool is_reference ( const java_type& type );

	bool is_integral ( const java_type& type );

	bool is_wide ( const java_type& type );

	bool same_type ( const method_state& state, const java_type& a, const java_type& b );

	bool same_node ( const method_state& state, int32_t a, int32_t b, bool storage = false );

	bool same_list ( const method_state& state, const base::list < int32_t >& a, const base::list < int32_t >& b, bool storage );

	bool same_step ( const method_state& state, const step& a, const step& b, bool storage );

	bool uses_variable ( const method_state& state, int32_t tree, int32_t variable );

	int32_t count_variable ( const method_state& state, int32_t tree, int32_t variable );

	bool has_effects ( const method_state& state, int32_t tree );

	bool reads_memory ( const method_state& state, int32_t tree );

	bool is_stable ( const method_state& state, int32_t tree );

	bool is_comparison ( op_kind op );

	op_kind flip_comparison ( op_kind op );

	op_kind swap_comparison ( op_kind op );

}
