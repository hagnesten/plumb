#pragma once

#include "base/types/types.h"
#include "x86/registers/registers.h"

namespace decompiler {

	struct real16_shape {

		uint8_t vector;
		int32_t function;
		uint8_t inputs [ 4 ];
		uint8_t segment;
		uint8_t offset;
		uint8_t result;

	};

	enum real16_result : uint8_t {

		R16_NONE = 0,
		R16_AL = 1,
		R16_AX = 2,

	};

	constexpr int32_t real16_base = 20000;

	constexpr int32_t real16_named = 32;

	constexpr int32_t real16_limit = 1024;

	enum real16_intrinsic : int32_t {

		R16_MK_FP = real16_base,
		R16_INT,
		R16_INBYTE,
		R16_INWORD,
		R16_OUTBYTE,
		R16_OUTWORD,
		R16_DISABLE,
		R16_ENABLE,
		R16_MEMCPY,
		R16_MEMSET,
		R16_MOVSW,
		R16_STOSW,
		R16_SCASB,
		R16_CMPSB,
		R16_SCASW,
		R16_CMPSW,
		R16_CARRY,
		R16_HALT,
		R16_ROTL,
		R16_ROTR,
		R16_FLAGS,

	};

	extern const wchar_t* const real16_fixed [ ];

	extern const int32_t real16_fixed_count;

	extern const real16_shape real16_shapes [ ];

	extern const int32_t real16_shape_count;

	extern wchar_t real16_names [ real16_limit ] [ 64 ];

	extern volatile long real16_names_ready;

	void real16_prepare_names ( );

	void real16_make_name ( int32_t index, wchar_t* out, int32_t room );

	const wchar_t* real16_intrinsic_name ( int32_t id );

	int32_t real16_service_id ( uint8_t vector, int32_t function );

	const real16_shape* real16_find_shape ( uint8_t vector, int32_t function );

	bool real16_effects ( int32_t id );

}
