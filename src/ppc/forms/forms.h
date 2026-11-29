#pragma once

#include "base/types/types.h"
#include "ppc/instruction/instruction.h"

namespace ppc {

	struct field_spec {

		kind type;
		uint8_t runs;
		uint8_t from [ 3 ];
		uint8_t width [ 3 ];
		uint8_t to [ 3 ];
		bool sign;
		int16_t bias;

	};

	struct form {

		uint64_t mask;
		uint64_t match;
		const char* name;
		uint8_t fields [ 6 ];

	};

	struct form_table {

		const form* items;
		int32_t count;

	};

	constexpr uint8_t gpr_21w5 = 1;

	constexpr uint8_t gpr_16w5 = 2;

	constexpr uint8_t gpr_11w5 = 3;

	constexpr uint8_t imm_9w2 = 4;

	constexpr uint8_t vr_21w5 = 5;

	constexpr uint8_t vr_16w5 = 6;

	constexpr uint8_t vr_11w5 = 7;

	constexpr uint8_t imm_9w1 = 8;

	constexpr uint8_t fpr_21w5 = 9;

	constexpr uint8_t fpr_16w5 = 10;

	constexpr uint8_t fpr_11w5 = 11;

	constexpr uint8_t fpr_22w4_at1 = 12;

	constexpr uint8_t fpr_17w4_at1 = 13;

	constexpr uint8_t fpr_12w4_at1 = 14;

	constexpr uint8_t ra0_16w5 = 15;

	constexpr uint8_t imm_21w5 = 16;

	constexpr uint8_t crf_23w3 = 17;

	constexpr uint8_t imm_19w2 = 18;

	constexpr uint8_t imm_20w1 = 19;

	constexpr uint8_t simm_16w5 = 20;

	constexpr uint8_t imm_16w1 = 21;

	constexpr uint8_t imm_10w6 = 22;

	constexpr uint8_t imm_21w2 = 23;

	constexpr uint8_t imm_16w6 = 24;

	constexpr uint8_t hash_21w5_0w1 = 25;

	constexpr uint8_t imm_21w4 = 26;

	constexpr uint8_t imm_11w5 = 27;

	constexpr uint8_t vsr_21w5_0w1 = 28;

	constexpr uint8_t vsp_22w4_21w1 = 29;

	constexpr uint8_t sdisp_4w12_at4 = 30;

	constexpr uint8_t imm_11w10 = 31;

	constexpr uint8_t imm_16w5_11w5 = 32;

	constexpr uint8_t imm_16w4 = 33;

	constexpr uint8_t imm_0w1_16w5_6w10 = 34;

	constexpr uint8_t imm_21w1 = 35;

	constexpr uint8_t imm_11w1 = 36;

	constexpr uint8_t crb_16w5 = 37;

	constexpr uint8_t imm_10w1 = 38;

	constexpr uint8_t gpr_6w5 = 39;

	constexpr uint8_t imm_16w3 = 40;

	constexpr uint8_t vr_6w5 = 41;

	constexpr uint8_t imm_6w3 = 42;

	constexpr uint8_t imm_15w1 = 43;

	constexpr uint8_t vsr_16w5_2w1 = 44;

	constexpr uint8_t vsr_11w5_1w1 = 45;

	constexpr uint8_t imm_16w7 = 46;

	constexpr uint8_t acc_23w3 = 47;

	constexpr uint8_t vsp_17w4_2w1 = 48;

	constexpr uint8_t imm_16w5_2w1_6w1 = 49;

	constexpr uint8_t simm_0w16_32w18 = 50;

	constexpr uint8_t imm_52w1 = 51;

	constexpr uint8_t sdisp_0w16_32w18 = 52;

	constexpr uint8_t vsr_21w6 = 53;

	constexpr uint8_t imm_36w4 = 54;

	constexpr uint8_t imm_32w4 = 55;

	constexpr uint8_t imm_46w2 = 56;

	constexpr uint8_t imm_34w2 = 57;

	constexpr uint8_t imm_40w8 = 58;

	constexpr uint8_t imm_44w4 = 59;

	constexpr uint8_t vsr_6w5_3w1 = 60;

	constexpr uint8_t imm_32w8 = 61;

	constexpr uint8_t imm_32w3 = 62;

	constexpr uint8_t vsr_21w5_16w1 = 63;

	constexpr uint8_t imm_17w1 = 64;

	constexpr uint8_t imm_0w16_32w16 = 65;

	constexpr uint8_t imm_11w3 = 66;

	constexpr uint8_t imm_11w2 = 67;

	constexpr uint8_t imm_16w2 = 68;

	constexpr uint8_t imm_21w3 = 69;

	extern const field_spec form_fields [ ];

	extern const int32_t form_field_count;

	extern const form_table word_tables [ ];

	extern const int32_t word_table_count;

	uint64_t gather ( uint64_t code, const field_spec& spec );

	uint32_t form_opcode ( const form& item );

	bool apply_form ( instruction& out, uint64_t code, const form& item );

	bool match_table ( const form* table, int32_t count, uint64_t code, instruction& out );

	bool match_forms ( uint32_t code, instruction& out );

}
