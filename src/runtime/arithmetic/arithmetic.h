#pragma once

#include "base/types/types.h"

extern "C" {

	uint64_t runtime_divide_unsigned ( uint64_t dividend, uint64_t divisor, uint64_t* remainder );

	uint64_t runtime_unsigned_quotient ( const uint32_t* operands );

	uint64_t runtime_unsigned_remainder ( const uint32_t* operands );

	int64_t runtime_signed_quotient ( const uint32_t* operands );

	int64_t runtime_signed_remainder ( const uint32_t* operands );

}
