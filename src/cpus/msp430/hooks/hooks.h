#pragma once

#include "isa/tracking/tracking.h"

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

	void repeat_prefix ( uint32_t ext, char* name, int32_t room );

	bool size_suffix ( uint32_t ext, uint32_t byte_flag, bool extended, char* name, int32_t room );

	bool double_operand ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size, int32_t start, uint32_t ext, bool extended );

	bool single_operand ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size, int32_t start, uint32_t ext, bool extended );

	bool address_word ( isa::instruction& out );

	bool hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size );

	int32_t register_of ( const char* text );

	bool indexed ( const char* text, uint64_t& offset, int32_t& reg );

	void base_name ( const char* name, char* out, int32_t room );

	void track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out );

	bool opens ( const isa::description& cpu, const uint8_t* bytes, size_t size );

}
