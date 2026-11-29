#pragma once

#include "isa/printer/printer.h"

namespace isa {

	enum class held : uint8_t {

		NONE,
		KNOWN,
		BASED,
		ENTRY,

	};

	constexpr int32_t first_cell = 24;

	constexpr int32_t cell_slots = 8;

	struct tracked {

		uint64_t value [ 32 ] = { };
		uint64_t where [ 32 ] = { };
		uint64_t cell [ 32 ] = { };
		held form [ 32 ] = { };
		uint8_t size [ 32 ] = { };
		uint32_t cells = 0;
		uint32_t pointer = 0;
		uint8_t mode = 0;

	};

	enum table_shape : uint8_t {

		POINTER_TABLE,
		STUB_TABLE,
		SPLIT_TABLE,

	};

	struct insight {

		uint64_t data = 0;
		uint64_t value = 0;
		uint64_t landing = 0;
		uint64_t table = 0;
		uint64_t second = 0;
		uint64_t anchor = 0;
		uint8_t entry = 0;
		uint8_t shift = 0;
		uint8_t shape = POINTER_TABLE;
		int8_t load_reg = -1;
		uint8_t load_size = 0;
		bool load_sign = false;
		bool sign = false;
		bool referenced = false;
		bool writes = false;
		bool valued = false;
		bool landed = false;
		bool tabled = false;

	};

	void forget ( tracked& state, int32_t reg );

	void hold ( tracked& state, int32_t reg, uint64_t value );

	bool holding ( const tracked& state, int32_t reg, uint64_t& value );

	void base_of ( tracked& state, int32_t reg, uint64_t base );

	void entry_of ( tracked& state, int32_t reg, uint64_t table, uint8_t size );

	void copy_reg ( tracked& state, int32_t to, int32_t from );

	void swap_regs ( tracked& state, int32_t one, int32_t two );

	int32_t cell_find ( const tracked& state, uint64_t address );

	void cell_store ( tracked& state, uint64_t address, int32_t from );

	void cell_forget ( tracked& state );

	void refer ( insight& out, uint64_t address, bool writes );

	void land ( insight& out, uint64_t address );

	void table_at ( insight& out, uint64_t table, uint8_t entry, uint8_t shift, uint8_t shape );

	void load_from ( insight& out, uint64_t address, int32_t reg, uint8_t size, bool sign );

	int32_t operand_narrow ( const instruction& ins, int32_t index, char* out, int32_t room );

	bool operand_value ( const instruction& ins, int32_t index, uint64_t& value );

	bool named ( const instruction& ins, const char* name );

	bool starts ( const char* text, const char* head );

	bool same_name ( const char* one, const char* two );

	int32_t register_number ( const char* text, const char* const* names, int32_t count );

}
