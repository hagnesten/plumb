#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "python/tokens/tokens.h"
#include "python/values/values.h"

namespace python {

	class interpreter;

	struct frame;

	typedef bool ( *compiled_entry ) ( interpreter& owner, frame& at, value& result );

	struct problem {

		bool set = false;
		int32_t line = 0;
		int32_t column = 0;
		wchar_t message [ 400 ] = { };

	};

	enum class node_kind : uint8_t {

		MODULE,
		BLOCK,
		EXPR_STMT,
		ASSIGN,
		AUG_ASSIGN,
		IF,
		WHILE,
		FOR,
		BREAK,
		CONTINUE,
		PASS,
		RETURN,
		RAISE,
		TRY,
		EXCEPT,
		WITH,
		WITH_ITEM,
		DEF,
		CLASS,
		GLOBAL,
		NONLOCAL,
		IMPORT,
		IMPORT_FROM,
		ALIAS,
		ASSERT,
		DEL,
		YIELD_STMT,
		YIELD_ASSIGN,
		YIELD_FROM_STMT,
		CONSTANT,
		NAME,
		TUPLE,
		LIST,
		SET,
		DICT,
		ATTRIBUTE,
		SUBSCRIPT,
		SLICE,
		CALL,
		KEYWORD,
		STAR,
		DOUBLE_STAR,
		UNARY,
		BINARY,
		AND,
		OR,
		NOT,
		COMPARE,
		IF_EXP,
		LAMBDA,
		LIST_COMP,
		SET_COMP,
		DICT_COMP,
		GEN_EXP,
		COMP_FOR,
		FSTRING,
		FORMATTED,
		YIELD,
		YIELD_FROM,

	};

	enum class binding : uint8_t {

		UNRESOLVED,
		LOCAL,
		GLOBAL,
		CLASS_NAME,

	};

	enum node_flag : uint8_t {

		NODE_STORE = 1,
		NODE_PARENS = 2,

	};

	struct node {

		node_kind type = node_kind::PASS;
		op mark = op::NONE;
		uint8_t flags = 0;
		binding bound = binding::UNRESOLVED;
		int32_t a = -1;
		int32_t b = -1;
		int32_t c = -1;
		int32_t d = -1;
		int32_t first = 0;
		int32_t count = 0;
		int32_t name = -1;
		int32_t slot = -1;
		int32_t hops = 0;
		int64_t number = 0;
		int32_t line = 0;
		int32_t column = 0;

	};

	enum class param_kind : uint8_t {

		NORMAL,
		KEYWORD_ONLY,
		STAR,
		DOUBLE_STAR,

	};

	struct param {

		int32_t name = -1;
		int32_t fallback = -1;
		param_kind type = param_kind::NORMAL;

	};

	struct function_def {

		int32_t name = -1;
		int32_t first_param = 0;
		int32_t params = 0;
		int32_t positional = 0;
		int32_t star = -1;
		int32_t double_star = -1;
		int32_t body = -1;
		int32_t scope = -1;
		bool generator = false;
		bool lambda = false;
		bool loops = false;
		int32_t line = 0;
		int64_t calls = 0;
		compiled_entry compiled = nullptr;
		void* compiled_state = nullptr;

	};

	enum class scope_kind : uint8_t {

		MODULE,
		FUNCTION,
		CLASS,
		COMPREHENSION,

	};

	struct scope_def {

		scope_kind type = scope_kind::MODULE;
		int32_t parent = -1;
		int32_t function = -1;
		base::list < int32_t > locals;
		base::list < int32_t > declared_global;
		base::list < int32_t > declared_nonlocal;

	};

	struct program {

		base::list < node > nodes;
		base::list < int32_t > items;
		base::list < function_def > functions;
		base::list < param > params;
		base::list < scope_def > scopes;
		base::list < value > constants;
		base::list < value > names;
		base::list < int32_t > buckets;
		heap* memory = nullptr;
		int32_t root = -1;

		int32_t intern ( const wchar_t* chars, int32_t length );

		int32_t intern_value ( const value& text );

		int32_t constant ( const value& item );

		const wchar_t* name_text ( int32_t name ) const;

		void seed ( );

		void reset ( );

	};

	uint64_t text_hash ( const wchar_t* chars, int32_t length );

}
