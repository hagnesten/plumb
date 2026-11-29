#pragma once

#include "isa/instruction/instruction.h"

namespace cpus::msp430 {

	struct operand_form {

		bool immediate = false;
		bool memory = false;
		bool registered = false;
		int64_t value = 0;

	};

	bool word_at ( const uint8_t* bytes, size_t size, int32_t index, uint32_t& value );

	void put_piece ( char* out, int32_t room, char style, char letter, const char* before, const char* after );

	bool place_source ( isa::instruction& out, const uint8_t* bytes, size_t size, int32_t& index, uint32_t mode, uint32_t reg, uint32_t high, bool extended, bool target, char reg_letter, char value_letter, char* text, int32_t room, operand_form& form );

	bool place_destination ( isa::instruction& out, const uint8_t* bytes, size_t size, int32_t& index, uint32_t mode, uint32_t reg, uint32_t high, bool extended, char reg_letter, char value_letter, char* text, int32_t room, operand_form& form );

	void settle_length ( isa::instruction& out, const uint8_t* bytes, size_t size, int32_t words );

	bool size_suffix ( uint32_t ext, uint32_t byte_flag, bool extended, char* name, int32_t room );

	bool double_operand ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size, int32_t start, uint32_t ext, bool extended );

	bool single_operand ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size, int32_t start, uint32_t ext, bool extended );

	bool address_word ( isa::instruction& out );

	bool hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size );

}
