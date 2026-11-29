#pragma once

#include "base/types/types.h"
#include "dalvik/instruction/instruction.h"

namespace dalvik {

	enum class reference : uint8_t {

		NONE,
		STRING,
		TYPE,
		FIELD,
		METHOD,
		PROTO,
		CALL_SITE,
		METHOD_HANDLE,

	};

	struct opcode_info {

		const char* name;
		format shape;
		reference ref;
		flow control;

	};

	struct payload_piece {

		uint64_t start = 0;
		uint64_t owner = 0;

	};

	extern const opcode_info opcodes [ 256 ];

	uint16_t unit ( const uint8_t* bytes, uint64_t index );

	uint32_t word ( const uint8_t* bytes, uint64_t index );

	int32_t read_int ( const uint8_t* bytes, uint64_t offset );

	void put_reg ( instruction& out, uint32_t reg );

	void put_value ( instruction& out, kind type, int64_t value );

	void put_index ( instruction& out, kind type, uint32_t index );

	void put_branch ( instruction& out, int64_t units );

	uint32_t format_units ( format shape );

	uint64_t payload_length ( const uint8_t* bytes, uint64_t size );

	bool decode ( const uint8_t* bytes, size_t size, uint64_t address, instruction& out );

	bool decode_piece ( const uint8_t* payload, uint64_t size, const payload_piece& where, uint64_t address, instruction& out );

	kind reference_kind ( reference ref );

}
