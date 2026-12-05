#pragma once

#include "base/types/types.h"
#include "idc/values/values.h"
#include "idc/tree/tree.h"

namespace idc {

	class engine;

	enum class builtin_group : uint8_t {

		LANGUAGE,
		OUTPUT,
		STRINGS,
		DATABASE,
		CODE,
		REFUSED,

	};

	enum class code : uint16_t {

		VALUE_IS_STRING,
		VALUE_IS_LONG,
		VALUE_IS_FLOAT,
		VALUE_IS_OBJECT,
		VALUE_IS_FUNC,
		VALUE_IS_PVOID,
		VALUE_IS_INT64,
		TYPE_OF,
		TO_LONG,
		TO_FLOAT,
		TO_CHAR,
		MAKE_OBJECT,
		HAS_ATTR,
		GET_ATTR,
		SET_ATTR,
		DEL_ATTR,
		FIRST_ATTR,
		LAST_ATTR,
		NEXT_ATTR,
		PREV_ATTR,
		QEXIT,
		MSG,
		PRINT,
		WARNING,
		FATAL,
		SPRINTF,
		STRLEN,
		SUBSTR,
		STRSTR,
		TOUPPER,
		TOLOWER,
		ATOL,
		ATOA,
		LTOA,
		XTOL,
		ORD,
		CHR,
		TRIM,
		STRFILL,
		ROTATE_LEFT,
		GET_BYTE,
		GET_WORD,
		GET_DWORD,
		GET_QWORD,
		GET_BYTES,
		GET_ORIGINAL_BYTE,
		PATCH_BYTE,
		PATCH_WORD,
		PATCH_DWORD,
		PATCH_QWORD,
		IS_LOADED,
		GET_STRING,
		GET_FLAGS,
		IS_CODE,
		IS_DATA,
		IS_DATA_TYPE,
		IS_TAIL,
		IS_UNKNOWN,
		IS_HEAD,
		HAS_VALUE,
		BYTE_VALUE,
		IS_FLOW,
		HAS_NAME,
		HAS_USER_NAME,
		HAS_COMMENT,
		HAS_XREF,
		GET_NAME,
		SET_NAME,
		MAKE_NAME,
		NAME_EA,
		NAME_EA_FROM,
		GET_CMT,
		COMMENT_PLAIN,
		COMMENT_REPEATABLE,
		SET_CMT,
		MAKE_COMM,
		MAKE_RPT,
		GET_FUNC_CMT,
		SET_FUNC_CMT,
		GET_FUNC_ATTR,
		GET_FUNC_FLAGS,
		NEXT_FUNC,
		PREV_FUNC,
		FUNC_NAME,
		FUNC_OFFSET,
		ADD_FUNC,
		CREATE_BYTE,
		CREATE_WORD,
		CREATE_DWORD,
		CREATE_QWORD,
		CREATE_FLOAT,
		CREATE_DOUBLE,
		CREATE_STRLIT,
		DEL_ITEMS,
		MAKE_ARRAY,
		FIND_FUNC_END,
		DECOMPILE,
		FIRST_SEG,
		NEXT_SEG,
		SEG_START,
		SEG_END,
		SEG_NAME,
		SEG_ATTR,
		INF_ATTR,
		IMAGE_BASE,
		MIN_EA,
		MAX_EA,
		BEGIN_EA,
		AUTO_WAIT,
		BATCH,
		INPUT_PATH,
		INPUT_NAME,
		IDB_PATH,
		HERE,
		JUMP_TO,
		NEXT_HEAD,
		PREV_HEAD,
		NEXT_NOT_TAIL,
		PREV_NOT_TAIL,
		NEXT_ADDR,
		PREV_ADDR,
		ITEM_SIZE,
		ITEM_HEAD,
		ITEM_END,
		MNEMONIC,
		OPERAND_TEXT,
		OPERAND_VALUE,
		OPERAND_TYPE,
		DISASM,
		CREATE_INSN,
		CREF_TO_FIRST,
		CREF_TO_NEXT,
		CREF_FROM_FIRST,
		CREF_FROM_NEXT,
		FCREF_TO_FIRST,
		FCREF_TO_NEXT,
		FCREF_FROM_FIRST,
		FCREF_FROM_NEXT,
		DREF_TO_FIRST,
		DREF_TO_NEXT,
		DREF_FROM_FIRST,
		DREF_FROM_NEXT,
		XREF_TYPE,
		FIND_BINARY,
		FIND_TEXT,
		FIND_CODE,
		SET_TYPE,
		GET_TYPE,
		REFUSE,

	};

	struct builtin_entry {

		const wchar_t* name;
		builtin_group group;
		code id;
		int8_t low;
		int8_t high;

	};

	struct constant_entry {

		const wchar_t* name;
		int64_t number;

	};

	struct builtin_call {

		engine* owner = nullptr;
		const node* at = nullptr;
		value* args = nullptr;
		int32_t count = 0;
		value* result = nullptr;
		code id = code::REFUSE;
		const wchar_t* name = L"";

		int64_t number ( int32_t index ) const;

		base::extended real ( int32_t index ) const;

		bool has ( int32_t index ) const {

			return index < count;

		}

		void give_long ( int64_t number );

		void give_real ( const base::extended& number );

		void give_text ( const wchar_t* chars, int32_t length = -1 );

	};

	extern const builtin_entry builtin_table [ ];

	extern const int32_t builtin_count;

	extern const constant_entry constant_table [ ];

	extern const int32_t constant_count;

	int32_t find_builtin ( const wchar_t* name, int32_t length );

	int32_t find_constant ( const wchar_t* name, int32_t length );

}
