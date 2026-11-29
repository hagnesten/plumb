#pragma once

#include "base/types/types.h"
#include "arm32/instruction/instruction.h"

namespace arm32 {

	bool decode ( const uint8_t* bytes, size_t size, uint64_t address, mode state, instruction& out );

	bool decode ( const uint8_t* bytes, size_t size, uint64_t address, mode state, uint8_t it, instruction& out );

	struct draft {

		instruction ins;
		char suffix [ 16 ];
		uint32_t cond;
		bool wide;
		bool thumb;
		bool in_it;
		bool starts_it;
		uint64_t pc;

	};

	extern const char* const conditions [ 16 ];

	uint32_t bits ( uint32_t code, int32_t low, int32_t width );

	int64_t sign_extend ( uint64_t value, int32_t width );

	uint32_t rotate_right ( uint32_t value, uint32_t amount );

	uint32_t bit_count ( uint32_t value );

	uint32_t expand_arm ( uint32_t imm12 );

	bool canonical_arm ( uint32_t imm12 );

	bool expand_thumb ( uint32_t imm12, uint32_t& value );

	void set_name ( draft& d, const char* text );

	void append_name ( draft& d, const char* text );

	void append_letter ( draft& d, char letter );

	void set_suffix ( draft& d, const char* text );

	void append_suffix ( draft& d, const char* text );

	void set_type ( draft& d, char letter, uint32_t size );

	void append_type ( draft& d, char letter, uint32_t size );

	void compose ( draft& d );

	operand& add ( draft& d, kind type );

	operand& add_reg ( draft& d, uint32_t number );

	operand& add_shifted ( draft& d, uint32_t rm, uint32_t type, uint32_t imm5 );

	operand& add_shifted_register ( draft& d, uint32_t rm, uint32_t type, uint32_t rs );

	operand& add_imm ( draft& d, int64_t value, bool plain = true );

	operand& add_float ( draft& d, uint32_t imm8 );

	operand& add_list ( draft& d, uint32_t mask );

	operand& add_label ( draft& d, uint64_t target, bool reference );

	operand& add_cond ( draft& d, uint32_t cond );

	operand& add_text ( draft& d, const char* text );

	operand& add_fp ( draft& d, bank size, uint32_t number );

	operand& add_scalar ( draft& d, uint32_t number, uint32_t lane );

	operand& add_vector_list ( draft& d, bank size, uint32_t first, uint32_t count, uint32_t stride );

	operand& add_memory ( draft& d, uint32_t rn, bool up, uint32_t offset, addressing mode );

	operand& add_memory_index ( draft& d, uint32_t rn, uint32_t rm, bool up, uint32_t type, uint32_t imm5, addressing mode );

	operand& add_literal ( draft& d, bool up, uint32_t offset );

	operand& add_coproc ( draft& d, uint32_t number );

	operand& add_control ( draft& d, uint32_t number );

	void decode_shift ( uint32_t type, uint32_t imm5, shift& modifier, uint32_t& amount );

	void set_flow ( draft& d, flow control );

	void branch_to ( draft& d, uint64_t target, bool call );

	void load_pc ( draft& d, uint32_t rn );

	void write_pc ( draft& d, bool returns );

	const char* barrier_name ( uint32_t option );

	const char* banked_name ( uint32_t r, uint32_t sysm );

	const char* status_name ( uint32_t r, uint32_t mask );

	const char* data_name ( uint32_t op );

	bool data_operation ( draft& d, uint32_t op, bool s, uint32_t rd, uint32_t rn, bool immediate );

	void hint ( draft& d, uint32_t op );

	void barrier ( draft& d, uint32_t op, uint32_t option );

	bool parallel ( draft& d, uint32_t prefix, uint32_t op );

	void extend ( draft& d, uint32_t op, uint32_t rd, uint32_t rn, uint32_t rm, uint32_t rotate );

	bool cps ( draft& d, uint32_t imod, bool change, uint32_t flags, uint32_t number );

	bool coprocessor ( draft& d, uint32_t code, bool two );

	bool decode_arm ( draft& d, uint32_t code );

	bool arm_unconditional ( draft& d, uint32_t code );

	bool arm_data ( draft& d, uint32_t code );

	bool arm_misc ( draft& d, uint32_t code );

	bool arm_halfword_multiply ( draft& d, uint32_t code );

	bool arm_multiply ( draft& d, uint32_t code );

	bool arm_synchronization ( draft& d, uint32_t code );

	bool arm_extra_load_store ( draft& d, uint32_t code );

	bool arm_status_hints ( draft& d, uint32_t code );

	bool arm_load_store ( draft& d, uint32_t code );

	bool arm_media ( draft& d, uint32_t code );

	bool arm_block ( draft& d, uint32_t code );

	bool arm_supervisor ( draft& d, uint32_t code );

}
