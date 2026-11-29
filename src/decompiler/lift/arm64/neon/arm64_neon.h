#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "decompiler/builder/builder.h"
#include "arm64/instruction/instruction.h"

namespace decompiler {

	constexpr int32_t arm64_memory_base = 9000;

	constexpr int32_t arm64_memory_ops = 15;

	constexpr int32_t arm64_memory_count = arm64_memory_ops * 4 * 4 * 16;

	constexpr int32_t a64_op_load = 0;

	constexpr int32_t a64_op_load_dup = 1;

	constexpr int32_t a64_op_load_lane = 2;

	constexpr int32_t a64_op_store = 3;

	constexpr int32_t a64_op_store_lane = 4;

	constexpr int32_t a64_op_member = 5;

	constexpr int32_t a64_op_pack = 6;

	constexpr int32_t a64_op_vload = 7;

	constexpr int32_t a64_op_vstore = 8;

	constexpr int32_t a64_op_pair = 9;

	constexpr int32_t a64_op_high = 10;

	constexpr int32_t a64_op_recast = 11;

	constexpr int32_t a64_op_hfa = 12;

	constexpr int32_t a64_op_field = 13;

	constexpr int32_t a64_op_zero = 14;

	constexpr int32_t a64_same = 0;

	constexpr int32_t a64_int_any = 1;

	constexpr int32_t a64_any = 2;

	constexpr int32_t a64_mask = 3;

	constexpr int32_t a64_scalar = 4;

	constexpr int32_t a64_wide = 5;

	constexpr int32_t a64_wide_acc = 6;

	constexpr int32_t a64_wide_add = 7;

	constexpr int32_t a64_narrow = 8;

	constexpr int32_t a64_pair_long = 9;

	constexpr int32_t a64_pair_acc = 10;

	constexpr int32_t a64_to_float = 11;

	constexpr int32_t a64_to_signed = 12;

	constexpr int32_t a64_to_unsigned = 13;

	constexpr int32_t a64_to_double = 14;

	constexpr int32_t a64_lane_set = 15;

	constexpr int32_t a64_dup = 16;

	constexpr int32_t a64_mask_any = 17;

	constexpr int32_t a64_scalar_any = 18;

	constexpr int32_t a64_lane_get = 19;

	struct a64_class_entry {

		const char* mnemonic;
		int32_t kind;

	};

	struct a64_signature {

		int32_t result = 0;
		int32_t params [ 8 ] = { };
		int32_t flavor = 0;
		int32_t shape = 15;
		int32_t kind = 0;
		int32_t op = -1;
		int32_t count = 1;
		int32_t skip = -1;
		int32_t order [ 8 ] = { 0, 1, 2, 3, 4, 5, 6, 7 };
		int32_t shown = 0;
		bool memory = false;
		wchar_t name [ 48 ] = { };

	};

	extern const a64_class_entry a64_classes [ ];

	extern const int32_t a64_class_count;

	extern const wchar_t* const a64_flavor_letters [ 4 ];

	extern const wchar_t* const a64_flavor_words [ 4 ];

	extern wchar_t a64_memory_names [ arm64_memory_count ] [ 40 ];

	int32_t a64_memory_id ( int32_t op, int32_t count, int32_t flavor, int32_t shape );

	bool a64_memory_parts ( int32_t id, int32_t& op, int32_t& count, int32_t& flavor, int32_t& shape );

	bool arm64_memory_intrinsic ( int32_t id );

	const wchar_t* arm64_memory_name ( int32_t id );

	int32_t a64_shape_of ( arm64::layout form );

	int32_t a64_element_shape ( arm64::bank size, bool q );

	int32_t a64_code ( int32_t flavor, int32_t shape, int32_t count );

	int32_t a64_code_flavor ( int32_t code );

	int32_t a64_code_shape ( int32_t code );

	int32_t a64_code_count ( int32_t code );

	int32_t a64_code_bytes ( int32_t code );

	void a64_code_text ( int32_t code, wchar_t* out, int32_t room );

	int32_t a64_code_parse ( const wchar_t* text );

	void a64_suffix ( int32_t flavor, int32_t shape, wchar_t* out, int32_t& n, int32_t room );

	int32_t a64_vector_class ( const char* mnemonic );

	bool a64_high_base ( const wchar_t* text );

	bool a64_zero_base ( const wchar_t* text );

	int32_t a64_var_code ( const builder& b, int32_t v, const base::list < int32_t >* codes );

	int32_t a64_value_code ( const builder& b, int32_t e, const base::list < int32_t >* codes, int32_t depth );

	bool a64_sign ( const builder& b, int32_t e, const base::list < int32_t >* codes, a64_signature& out, int32_t depth );

	bool a64_vector_candidate ( const builder& b, int32_t v );

	bool a64_zero_vector ( const builder& b, int32_t e );

	int32_t a64_intrinsic ( builder& b, int32_t id, uint8_t size, const int32_t* list, int32_t count );

	void arm64_vector_types ( builder& b );

}
