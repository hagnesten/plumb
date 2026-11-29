#pragma once

#include "isa/tracking/tracking.h"

namespace cpus::m68k {

	struct operand_writer {

		const isa::description* cpu = nullptr;
		isa::instruction* out = nullptr;
		const uint8_t* bytes = nullptr;
		size_t size = 0;
		int32_t word = 0;
		char text [ isa::syntax_room ] = { };
		int32_t length = 0;
		int32_t letters = 0;
		int32_t operand = 0;
		bool jumps = false;
		bool failed = false;

	};

	struct ea_view {

		int32_t base = -1;
		int32_t index = -1;
		int32_t scale = 1;
		int64_t displacement = 0;
		uint64_t address = 0;
		bool absolute = false;
		bool relative = false;
		bool indirect = false;
		bool postincrement = false;
		bool predecrement = false;
		bool immediate = false;
		bool word_index = false;

	};

	bool fetch ( operand_writer& w, uint32_t& value );

	bool fetch_long ( operand_writer& w, uint32_t& value );

	uint64_t word_address ( const operand_writer& w );

	void put ( operand_writer& w, const char* text );

	void put_char ( operand_writer& w, char value );

	void put_unsigned ( operand_writer& w, uint64_t value );

	void put_signed ( operand_writer& w, int64_t value );

	void put_decimal ( operand_writer& w, uint64_t value );

	void put_field ( operand_writer& w, char style, uint64_t value, int32_t width );

	void put_register ( operand_writer& w, uint32_t reg );

	void put_index ( operand_writer& w, uint32_t ext );

	int32_t size_code ( const char* name );

	bool allowed ( uint32_t mode, uint32_t reg, char kind );

	bool effective ( operand_writer& w, uint32_t mode, uint32_t reg, char kind, int32_t size );

	bool full_extension ( operand_writer& w, uint32_t ext, uint32_t reg, bool pc, uint64_t base );

	void register_list ( operand_writer& w, uint32_t mask, bool reversed );

	void float_list ( operand_writer& w, uint32_t mask, bool reversed );

	bool bitfield ( operand_writer& w, uint32_t ext );

	bool control_register ( operand_writer& w, uint32_t number );

	bool immediate ( operand_writer& w, int32_t size );

	bool marker ( operand_writer& w, char code, const char* rest, int32_t& used, int32_t size );

	bool coldfire_allows ( const isa::instruction& out, int32_t size );

	bool hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size );

	int32_t register_of ( const char* text );

	bool parse_ea ( const isa::instruction& ins, int32_t index, ea_view& out );

	void track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out );

	bool opens ( const isa::description& cpu, const uint8_t* bytes, size_t size );

}
