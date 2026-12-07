#pragma once

#include "base/types/types.h"
#include "base/writer/writer.h"

namespace assets {

	constexpr uint8_t kv3_type_null = 1;

	constexpr uint8_t kv3_type_bool = 2;

	constexpr uint8_t kv3_type_int64 = 3;

	constexpr uint8_t kv3_type_uint64 = 4;

	constexpr uint8_t kv3_type_double = 5;

	constexpr uint8_t kv3_type_string = 6;

	constexpr uint8_t kv3_type_blob = 7;

	constexpr uint8_t kv3_type_array = 8;

	constexpr uint8_t kv3_type_object = 9;

	constexpr uint8_t kv3_type_typed_array = 10;

	constexpr uint8_t kv3_type_int32 = 11;

	constexpr uint8_t kv3_type_uint32 = 12;

	constexpr uint8_t kv3_type_true = 13;

	constexpr uint8_t kv3_type_false = 14;

	constexpr uint8_t kv3_type_int64_zero = 15;

	constexpr uint8_t kv3_type_int64_one = 16;

	constexpr uint8_t kv3_type_double_zero = 17;

	constexpr uint8_t kv3_type_double_one = 18;

	constexpr uint8_t kv3_type_float = 19;

	constexpr uint8_t kv3_type_int16 = 20;

	constexpr uint8_t kv3_type_uint16 = 21;

	constexpr uint8_t kv3_type_int8 = 22;

	constexpr uint8_t kv3_type_uint8 = 23;

	constexpr uint8_t kv3_type_byte_array = 24;

	constexpr uint8_t kv3_type_side_array = 25;

	constexpr uint8_t kv3_type_uint32_zero = 26;

	constexpr uint8_t kv3_type_uint32_one = 27;

	constexpr int32_t kv3_big_words = 48;

	struct kv3_big {

		uint32_t words [ kv3_big_words ] = { };
		int32_t count = 0;

	};

	void kv3_big_trim ( kv3_big& value );

	void kv3_big_multiply ( kv3_big& value, uint32_t factor );

	void kv3_big_shift ( kv3_big& value, int32_t bits );

	int32_t kv3_big_bits ( const kv3_big& value );

	int32_t kv3_big_compare ( const kv3_big& a, const kv3_big& b );

	void kv3_big_subtract ( kv3_big& a, const kv3_big& b );

	double kv3_exact_decimal ( uint64_t mantissa, int32_t scale );

	double kv3_power_of_ten ( int32_t exponent );

	bool kv3_parse_real ( const wchar_t* text, int32_t length, double& out );

	void kv3_real_text ( double value, bool single, base::writer& out );

	double kv3_float_canonical ( double value );

}