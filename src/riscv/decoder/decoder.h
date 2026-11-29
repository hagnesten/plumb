#pragma once

#include "base/types/types.h"
#include "riscv/instruction/instruction.h"

namespace riscv {

	bool decode ( const uint8_t* bytes, size_t size, uint64_t address, instruction& out, uint32_t xlen = 64 );

	struct csr_alias {

		uint16_t number;
		const char* read;
		const char* write;
		const char* write_immediate;

	};

	extern const csr_alias csr_aliases [ ];

	extern const int32_t csr_alias_count;

	enum vector_form : uint8_t {

		VV = 1,
		VX = 2,
		VI = 4,
		VU = 8,

	};

	enum class vector_style : uint8_t {

		PLAIN,
		ACCUMULATE,
		CARRY_IN,
		CARRY_OUT,
		REDUCTION,
		WIDE,
		NARROW,
		LOGICAL,

	};

	struct vector_entry {

		uint8_t funct6;
		const char* name;
		uint8_t forms;
		vector_style style;

	};

	extern const vector_entry integer_vectors [ ];

	extern const int32_t integer_vector_count;

	extern const vector_entry mask_vectors [ ];

	extern const int32_t mask_vector_count;

	extern const vector_entry float_vectors [ ];

	extern const int32_t float_vector_count;

	const vector_entry* find_vector ( const vector_entry* table, int32_t count, uint32_t funct6 );

	bool vector_table ( uint32_t code, instruction& out, uint32_t form, const vector_entry* entry, bool floating );

	bool vector_alias ( uint32_t code, instruction& out, uint32_t form, const vector_entry* entry );

	void add_vector_source ( instruction& out, uint32_t code, uint32_t form, bool unsigned_immediate );

	uint32_t bits ( uint32_t code, int32_t low, int32_t width );

	int64_t sign_extend ( uint64_t value, int32_t width );

	void set_name ( instruction& out, const char* text );

	void append_name ( instruction& out, const char* text );

	operand& add ( instruction& out, kind type );

	operand& add_reg ( instruction& out, uint32_t number );

	operand& add_freg ( instruction& out, uint32_t number );

	operand& add_vreg ( instruction& out, uint32_t number );

	operand& add_imm ( instruction& out, int64_t value );

	operand& add_label ( instruction& out, int64_t offset );

	operand& add_memory ( instruction& out, uint32_t base, int64_t offset );

	operand& add_bare ( instruction& out, uint32_t base );

	operand& add_csr ( instruction& out, uint32_t number );

	operand& add_fence ( instruction& out, uint32_t set );

	operand& add_round ( instruction& out, uint32_t mode );

	operand& add_text ( instruction& out, const char* text );

	uint32_t encode_r ( uint32_t opcode, uint32_t rd, uint32_t funct3, uint32_t rs1, uint32_t rs2, uint32_t funct7 );

	uint32_t encode_i ( uint32_t opcode, uint32_t rd, uint32_t funct3, uint32_t rs1, int32_t imm );

	uint32_t encode_s ( uint32_t opcode, uint32_t funct3, uint32_t rs1, uint32_t rs2, int32_t imm );

	uint32_t encode_b ( uint32_t funct3, uint32_t rs1, uint32_t rs2, int32_t imm );

	uint32_t encode_u ( uint32_t opcode, uint32_t rd, uint32_t imm );

	uint32_t encode_j ( uint32_t rd, int32_t imm );

	bool expand ( uint32_t half, uint32_t xlen, uint32_t& code );

	bool expand_zero ( uint32_t half, uint32_t xlen, uint32_t& code );

	bool expand_one ( uint32_t half, uint32_t xlen, uint32_t& code );

	bool expand_two ( uint32_t half, uint32_t xlen, uint32_t& code );

	bool standard ( uint32_t code, instruction& out );

	bool upper ( uint32_t code, instruction& out );

	bool jump ( uint32_t code, instruction& out );

	bool jump_register ( uint32_t code, instruction& out );

	bool branch ( uint32_t code, instruction& out );

	bool load ( uint32_t code, instruction& out );

	bool store ( uint32_t code, instruction& out );

	bool immediate ( uint32_t code, instruction& out );

	bool shift_immediate ( uint32_t code, instruction& out );

	bool immediate_word ( uint32_t code, instruction& out );

	bool operation ( uint32_t code, instruction& out );

	bool operation_word ( uint32_t code, instruction& out );

	bool misc_memory ( uint32_t code, instruction& out );

	bool system ( uint32_t code, instruction& out );

	bool csr_access ( uint32_t code, instruction& out );

	bool atomic ( uint32_t code, instruction& out );

	bool float_load ( uint32_t code, instruction& out );

	bool float_store ( uint32_t code, instruction& out );

	bool fused ( uint32_t code, instruction& out );

	bool float_operation ( uint32_t code, instruction& out );

	bool float_convert ( uint32_t code, instruction& out );

	bool vector_memory ( uint32_t code, instruction& out, bool store );

	bool vector_configure ( uint32_t code, instruction& out );

	bool vector_arithmetic ( uint32_t code, instruction& out );

	bool vector_integer ( uint32_t code, instruction& out, uint32_t form );

	bool vector_mask_integer ( uint32_t code, instruction& out, uint32_t form );

	bool vector_float ( uint32_t code, instruction& out, uint32_t form );

	void add_vector_mask ( instruction& out, uint32_t code );

	void add_vtype ( instruction& out, uint32_t vtype );

	const char* float_suffix ( uint32_t format );

}
