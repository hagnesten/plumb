#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "idc/tokens/tokens.h"

namespace idc {

	enum class node_kind : uint8_t {

		NUMBER,
		DECIMAL,
		STRING,
		NAME,
		LOCAL,
		GLOBAL,
		FUNCTION_NAME,
		BUILTIN_NAME,
		CLASS_NAME,
		SELF,
		UNARY,
		PREFIX,
		POSTFIX,
		BINARY,
		TERNARY,
		ASSIGNMENT,
		SEQUENCE,
		CALL,
		METHOD_CALL,
		SCOPED_CALL,
		MEMBER,
		INDEX,
		SLICE,
		ADDRESS_OF,
		OBJECT_LITERAL,
		ARRAY_LITERAL,
		EXPRESSION,
		DECLARE,
		IF_STATEMENT,
		WHILE_LOOP,
		DO_LOOP,
		FOR_LOOP,
		BREAK_STATEMENT,
		CONTINUE_STATEMENT,
		RETURN_STATEMENT,
		BLOCK,
		TRY_STATEMENT,
		THROW_STATEMENT,
		NOTHING,

	};

	struct node {

		node_kind type = node_kind::NOTHING;
		symbol op = symbol::END;
		int32_t line = 0;
		int32_t column = 0;
		int32_t file = 0;
		int32_t a = -1;
		int32_t b = -1;
		int32_t c = -1;
		int32_t d = -1;
		int32_t first = 0;
		int32_t count = 0;
		int32_t text = -1;
		int32_t extra = -1;
		int64_t number = 0;
		base::extended real;

	};

	struct function_def {

		int32_t name = -1;
		int32_t owner = -1;
		int32_t first_param = 0;
		int32_t param_count = 0;
		int32_t defaults = 0;
		int32_t slots = 0;
		int32_t body = -1;
		int32_t base_call = -1;
		int32_t line = 0;
		int32_t column = 0;
		int32_t file = 0;
		bool method = false;

	};

	struct class_def {

		int32_t name = -1;
		int32_t base_name = -1;
		int32_t base = -1;
		int32_t constructor = -1;
		int32_t line = 0;
		int32_t column = 0;
		int32_t file = 0;
		base::list < int32_t > methods;

	};

	struct macro_def {

		int32_t name = -1;
		bool function_like = false;
		base::list < int32_t > params;
		base::list < token > body;

	};

	struct scope_name {

		int32_t name = -1;
		int32_t slot = -1;

	};

}
