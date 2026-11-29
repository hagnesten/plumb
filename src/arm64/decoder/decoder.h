#pragma once

#include "base/types/types.h"
#include "arm64/instruction/instruction.h"

namespace arm64 {

	bool decode ( const uint8_t* bytes, size_t size, uint64_t address, instruction& out );

	struct system_alias {

		uint16_t key;
		const char* group;
		const char* name;
		bool reg;

	};

	extern const char* const conditions [ 16 ];

	extern const system_alias system_aliases [ ];

	extern const int32_t system_alias_count;

	uint32_t bits ( uint32_t code, int32_t low, int32_t width );

	int64_t sign_extend ( uint64_t value, int32_t width );

	void set_name ( instruction& out, const char* text );

	void append_name ( instruction& out, const char* text );

	operand& add ( instruction& out, kind type );

	operand& add_gpr ( instruction& out, bool wide, uint32_t number, bool stack = false );

	operand& add_fp ( instruction& out, bank size, uint32_t number );

	operand& add_vector ( instruction& out, uint32_t number, layout form );

	operand& add_element ( instruction& out, uint32_t number, bank size, uint32_t lane );

	operand& add_list ( instruction& out, uint32_t number, uint32_t count, layout form );

	operand& add_imm ( instruction& out, int64_t value, bool plain = false );

	operand& add_float ( instruction& out, int64_t imm8 );

	operand& add_label ( instruction& out, uint64_t target );

	operand& add_cond ( instruction& out, uint32_t cond );

	operand& add_text ( instruction& out, const char* text );

	operand& add_memory ( instruction& out, uint32_t base, int64_t offset, addressing mode );

	void shift_last ( instruction& out, shift modifier, uint32_t amount );

	layout vector_layout ( uint32_t size, uint32_t q );

	bank scalar_bank ( uint32_t size );

	bank float_bank ( uint32_t type );

	bool decode_bitmask ( uint32_t n, uint32_t imms, uint32_t immr, bool wide, uint64_t& out );

	bool move_wide_preferred ( bool wide, uint32_t n, uint32_t imms, uint32_t immr );

	bool bfx_preferred ( bool wide, bool unsigned_form, uint32_t imms, uint32_t immr );

	bool data_immediate ( uint32_t code, instruction& out );

	bool add_sub_immediate ( uint32_t code, instruction& out );

	bool logical_immediate ( uint32_t code, instruction& out );

	bool move_wide ( uint32_t code, instruction& out );

	bool bitfield ( uint32_t code, instruction& out );

	bool extract ( uint32_t code, instruction& out );

	bool branch_system ( uint32_t code, instruction& out );

	bool exception ( uint32_t code, instruction& out );

	bool system ( uint32_t code, instruction& out );

	bool hint ( uint32_t code, instruction& out );

	bool barrier ( uint32_t code, instruction& out );

	bool pstate ( uint32_t code, instruction& out );

	bool system_instruction ( uint32_t code, instruction& out );

	bool branch_register ( uint32_t code, instruction& out );

	bool load_store ( uint32_t code, instruction& out );

	bool structures ( uint32_t code, instruction& out );

	bool exclusive ( uint32_t code, instruction& out );

	bool literal ( uint32_t code, instruction& out );

	bool ordered_unscaled ( uint32_t code, instruction& out );

	bool pair ( uint32_t code, instruction& out );

	bool access_form ( uint32_t size, bool vector, uint32_t opc, int32_t variant, const char*& name, bank& reg, int32_t& scale, bool& prefetch );

	operand& add_access_register ( instruction& out, bank reg, uint32_t number, bool prefetch );

	bool single_register ( uint32_t code, instruction& out );

	bool atomic ( uint32_t code, instruction& out );

	bool register_offset ( uint32_t code, instruction& out );

	bool pointer_load ( uint32_t code, instruction& out );

	bool data_register ( uint32_t code, instruction& out );

	bool logical_shifted ( uint32_t code, instruction& out );

	bool add_sub_shifted ( uint32_t code, instruction& out );

	bool add_sub_extended ( uint32_t code, instruction& out );

	bool carry ( uint32_t code, instruction& out );

	bool conditional_compare ( uint32_t code, instruction& out );

	bool conditional_select ( uint32_t code, instruction& out );

	bool source_two ( uint32_t code, instruction& out );

	bool source_one ( uint32_t code, instruction& out );

	bool source_three ( uint32_t code, instruction& out );

	bool simd_fp ( uint32_t code, instruction& out );

	bool float_scalar ( uint32_t code, instruction& out );

	bool float_integer ( uint32_t code, instruction& out );

	bool float_fixed ( uint32_t code, instruction& out );

	bool float_one ( uint32_t code, instruction& out );

	bool float_three ( uint32_t code, instruction& out );

	bool vector_same ( uint32_t code, instruction& out );

	bool vector_different ( uint32_t code, instruction& out );

	bool vector_misc ( uint32_t code, instruction& out );

	bool vector_across ( uint32_t code, instruction& out );

	bool vector_copy ( uint32_t code, instruction& out );

	bool vector_permute ( uint32_t code, instruction& out );

	bool vector_extract ( uint32_t code, instruction& out );

	bool vector_table ( uint32_t code, instruction& out );

	bool vector_immediate ( uint32_t code, instruction& out );

	bool vector_shift ( uint32_t code, instruction& out );

	bool vector_element ( uint32_t code, instruction& out );

	bool crypto ( uint32_t code, instruction& out );

	bool scalar_simd ( uint32_t code, instruction& out );

	bool scalar_same ( uint32_t code, instruction& out );

	bool scalar_different ( uint32_t code, instruction& out );

	bool scalar_misc ( uint32_t code, instruction& out );

	bool scalar_pairwise ( uint32_t code, instruction& out );

	bool scalar_shift ( uint32_t code, instruction& out );

	bool scalar_element ( uint32_t code, instruction& out );

	bool vector_dot ( uint32_t code, instruction& out );

	bool memory_tags ( uint32_t code, instruction& out );

	bool tag_arithmetic ( uint32_t code, instruction& out );

	bool minimum_maximum ( uint32_t code, instruction& out );

}
