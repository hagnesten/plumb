#pragma once

#include "base/types/types.h"
#include "x86/assembler/assembler.h"

namespace x86 {

	enum class asm16_kind : int32_t {

		NONE,
		REG,
		SREG,
		MEM,
		IMM,
		POINTER,
		CR,
		DR,

	};

	struct asm16_register {

		const char* name;
		int8_t number;
		int8_t size;
		bool segment;

	};

	struct asm16_text {

		char lower [ 256 ];
		char original [ 256 ];
		int32_t length = 0;

	};

	struct asm16_operand {

		asm16_kind kind = asm16_kind::NONE;
		int32_t reg = 0;
		int32_t size = 0;
		int32_t segment = -1;
		int32_t base = -1;
		int32_t index = -1;
		int32_t scale = 1;
		bool wide = false;
		int64_t value = 0;
		int64_t selector = 0;
		bool symbol = false;
		bool far_form = false;
		bool near_form = false;
		bool short_form = false;

	};

	struct asm16_line {

		char mnemonic [ 32 ];
		int32_t count = 0;
		asm16_operand operands [ 3 ];
		bool lock = false;
		uint8_t repeat = 0;

	};

	struct asm16_context {

		uint64_t address = 0;
		uint64_t code_base = 0;
		uint64_t data_base = 0;
		resolver* names = nullptr;

	};

	struct asm16_simple {

		const char* name;
		uint8_t bytes [ 3 ];
		int32_t length;

	};

	struct asm16_group {

		const char* name;
		uint8_t opcode [ 2 ];
		int32_t length;
		int32_t field;

	};

	extern const asm16_register asm16_registers [ ];

	extern const int32_t asm16_register_count;

	extern const asm16_simple asm16_simples [ ];

	extern const int32_t asm16_simple_count;

	extern const asm16_group asm16_groups [ ];

	extern const int32_t asm16_group_count;

	extern const char* const asm16_alu_names [ 8 ];

	extern const char* const asm16_unary_names [ 8 ];

	extern const char* const asm16_shift_names [ 8 ];

	extern const int32_t asm16_shift_fields [ 8 ];

	extern const char* const asm16_size_words [ 6 ];

	extern const int32_t asm16_size_values [ 6 ];

	extern const uint8_t asm16_segment_prefixes [ 6 ];

	int32_t assemble16 ( const wchar_t* text, uint64_t address, uint64_t code_base, uint64_t data_base, resolver* names, uint8_t* out, int32_t room, wchar_t* problem, int32_t problem_room );

	const asm16_register* asm16_find ( const char* word );

	const asm16_register* asm16_find_span ( const asm16_text& line, int32_t from, int32_t to );

	bool asm16_word_is ( const asm16_text& line, int32_t from, int32_t to, const char* word );

	bool asm16_value ( const asm16_text& line, int32_t from, int32_t to, resolver* names, int64_t& value, bool& symbol );

	bool asm16_memory ( const asm16_text& line, int32_t from, int32_t to, resolver* names, asm16_operand& item, const wchar_t*& problem );

	bool asm16_operand_read ( const asm16_text& line, int32_t from, int32_t to, resolver* names, asm16_operand& item, const wchar_t*& problem );

	bool asm16_parse ( const wchar_t* text, resolver* names, asm16_line& out, const wchar_t*& problem );

	void asm16_adjust ( asm16_line& line, const asm16_context& context );

	int32_t asm16_rm16 ( int32_t base, int32_t index );

	bool asm16_fits ( int64_t value, int32_t size );

	void asm16_prefixes ( writer& w, const asm16_line& line, int32_t size, const asm16_operand* memory );

	bool asm16_modrm ( writer& w, int32_t field, const asm16_operand& rm, int32_t immediate_bytes, int64_t immediate );

	bool asm16_encode ( writer& w, const asm16_line& line, int32_t size, const uint8_t* opcode, int32_t opcode_length, int32_t field, const asm16_operand& rm, int32_t immediate_bytes, int64_t immediate );

	int32_t asm16_size_of ( const asm16_operand& a, const asm16_operand& b );

	int32_t asm16_imm_bytes ( int32_t size );

	bool asm16_offset_in_code ( const asm16_context& context, int64_t target, uint32_t& offset );

	bool asm16_relative ( const asm16_context& context, int64_t target, int32_t length, int64_t& relative );

	bool asm16_accumulator ( const asm16_operand& item );

	bool asm16_absolute ( const asm16_operand& item );

	int32_t asm16_alu ( writer& w, const asm16_line& line, const wchar_t*& problem );

	int32_t asm16_move ( writer& w, const asm16_line& line, const wchar_t*& problem );

	int32_t asm16_stack ( writer& w, const asm16_line& line, const wchar_t*& problem );

	int32_t asm16_unary ( writer& w, const asm16_line& line, const wchar_t*& problem );

	int32_t asm16_shift ( writer& w, const asm16_line& line, const wchar_t*& problem );

	int32_t asm16_extended ( writer& w, const asm16_line& line, const wchar_t*& problem );

	int32_t asm16_branch ( writer& w, const asm16_line& line, const asm16_context& context, const wchar_t*& problem );

	int32_t asm16_string ( writer& w, const asm16_line& line, const wchar_t*& problem );

	int32_t asm16_misc ( writer& w, const asm16_line& line, const wchar_t*& problem );

	int32_t asm16_system ( writer& w, const asm16_line& line, const wchar_t*& problem );

	int32_t asm16_float ( writer& w, const asm16_line& line, const wchar_t*& problem );

	int32_t asm16_dispatch ( writer& w, const asm16_line& line, const asm16_context& context, const wchar_t*& problem );

}
