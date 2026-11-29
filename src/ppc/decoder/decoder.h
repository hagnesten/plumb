#pragma once

#include "base/types/types.h"
#include "ppc/instruction/instruction.h"

namespace ppc {

	struct entry {

		uint16_t xo;
		const char* name;
		const char* shape;
		uint16_t flags;

	};

	constexpr uint16_t rc_allowed = 1;
	constexpr uint16_t rc_set = 2;
	constexpr uint16_t low_free = 4;
	constexpr uint16_t oe_allowed = 8;
	constexpr uint16_t update_form = 16;
	constexpr uint16_t load_form = 32;
	constexpr uint16_t zero_a = 64;
	constexpr uint16_t zero_b = 128;
	constexpr uint16_t zero_c = 256;
	constexpr uint16_t zero_d = 512;

	bool decode ( const uint8_t* bytes, size_t size, uint64_t address, instruction& out, variant mode = variant ( ) );

	extern const char* const trap_names [ 32 ];

	extern const char* const condition_names [ 8 ];

	extern const char* const storage_names [ 24 ];

	extern const entry arithmetic_entries [ ];

	extern const int32_t arithmetic_count;

	extern const entry fixed_entries [ ];

	extern const int32_t fixed_count;

	extern const entry double_entries [ ];

	extern const int32_t double_count;

	extern const entry single_entries [ ];

	extern const int32_t single_count;

	extern const entry extended_entries [ ];

	extern const int32_t extended_count;

	const char* spr_name ( uint32_t number );

	uint32_t read_word ( const uint8_t* bytes, bool big );

	uint32_t bits ( uint32_t code, int32_t low, int32_t width );

	int64_t sign_extend ( uint64_t value, int32_t width );

	void set_name ( instruction& out, const char* text );

	void append_name ( instruction& out, const char* text );

	operand& add ( instruction& out, kind type );

	operand& add_reg ( instruction& out, uint32_t number );

	operand& add_ra0 ( instruction& out, uint32_t number );

	operand& add_freg ( instruction& out, uint32_t number );

	operand& add_vreg ( instruction& out, uint32_t number );

	operand& add_vsreg ( instruction& out, uint32_t number );

	operand& add_crf ( instruction& out, uint32_t number );

	operand& add_crb ( instruction& out, uint32_t number );

	operand& add_imm ( instruction& out, int64_t value );

	operand& add_memory ( instruction& out, uint32_t base, int64_t offset );

	operand& add_label ( instruction& out, uint64_t target );

	uint64_t mask_address ( const instruction& out, uint64_t value );

	void add_shape ( instruction& out, uint32_t code, const char* shape );

	const entry* find ( const entry* table, int32_t count, uint32_t xo );

	bool apply_fields ( instruction& out, uint32_t code, const entry* item );

	bool apply_entry ( instruction& out, uint32_t code, const entry* item );

	bool primary ( uint32_t code, instruction& out );

	bool immediate ( uint32_t code, instruction& out );

	bool trap ( uint32_t code, instruction& out );

	bool system_call ( uint32_t code, instruction& out );

	bool condition_name ( instruction& out, uint32_t code, const char* tail, bool counter );

	bool branch ( uint32_t code, instruction& out );

	bool condition_register ( uint32_t code, instruction& out );

	bool rotate ( uint32_t code, instruction& out );

	bool rotate_double ( uint32_t code, instruction& out );

	bool fixed ( uint32_t code, instruction& out );

	bool fixed_special ( uint32_t code, instruction& out, bool& handled );

	bool move_special ( uint32_t code, instruction& out );

	bool memory ( uint32_t code, instruction& out );

	bool floating ( uint32_t code, instruction& out );

	bool floating_extended ( uint32_t code, instruction& out );

}
