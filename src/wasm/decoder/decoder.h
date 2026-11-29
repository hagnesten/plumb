#pragma once

#include "base/types/types.h"
#include "wasm/instruction/instruction.h"

namespace wasm {

	enum class form : uint8_t {

		NONE,
		BLOCK,
		DEPTH,
		TABLE_BRANCH,
		FUNCTION,
		INDIRECT,
		TYPE,
		LOCAL,
		GLOBAL,
		TABLE,
		TWO_TABLES,
		ELEM_TABLE,
		ELEM,
		DATA_MEMORY,
		DATA,
		MEMORY,
		TWO_MEMORIES,
		MEMARG,
		MEMARG_LANE,
		I32,
		I64,
		F32,
		F64,
		SELECT,
		HEAP,
		LANE,
		V128,
		SHUFFLE,
		TAG,
		TRY_TABLE,
		FENCE,
		TYPEDEF,
		TYPE_FIELD,
		TYPE_COUNT,
		TYPE_DATA,
		TYPE_ELEM,
		TWO_TYPES,
		REF_TYPE,
		CAST_BRANCH,
		STRING,

	};

	struct opcode_info {

		uint32_t code;
		const char* name;
		form shape;
		uint8_t align;
		role kind;

	};

	extern const opcode_info opcodes [ ];

	extern const int32_t opcode_count;

	const opcode_info* find_opcode ( uint32_t code );

	bool read_index ( const uint8_t* bytes, uint64_t size, uint64_t& at, operand& out, kind type );

	bool read_memarg ( const uint8_t* bytes, uint64_t size, uint64_t& at, uint8_t natural, operand& out );

	bool read_block ( const uint8_t* bytes, uint64_t size, uint64_t& at, operand& out );

	bool read_value_type ( const uint8_t* bytes, uint64_t size, uint64_t& at, int64_t& value );

	bool read_typed ( const uint8_t* bytes, uint64_t size, uint64_t& at, int64_t& value, int64_t& heap );

	bool read_heap ( const uint8_t* bytes, uint64_t size, uint64_t& at, operand& out, bool nullable );

	bool structured ( role kind );

	bool decode ( const uint8_t* bytes, size_t size, uint64_t address, instruction& out );

	bool decode_locals ( const uint8_t* bytes, size_t size, uint64_t address, instruction& out );

}
