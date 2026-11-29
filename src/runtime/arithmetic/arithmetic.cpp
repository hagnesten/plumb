#include "runtime/arithmetic/arithmetic.h"

#if defined ( _M_IX86 )

extern "C" uint64_t runtime_divide_unsigned ( uint64_t dividend, uint64_t divisor, uint64_t* remainder ) {

	uint64_t quotient = 0;
	uint64_t rest = 0;

	if ( !divisor ) {

		if ( remainder )
			*remainder = 0;

		return 0;

	}

	for ( int32_t bit = 63; bit >= 0; bit-- ) {

		rest = ( rest << 1 ) | ( ( dividend >> bit ) & 1 );

		if ( rest >= divisor ) {

			rest -= divisor;
			quotient |= 1ull << bit;

		}

	}

	if ( remainder )
		*remainder = rest;

	return quotient;

}

extern "C" uint64_t runtime_unsigned_quotient ( const uint32_t* operands ) {

	uint64_t dividend = operands [ 0 ] | ( static_cast < uint64_t > ( operands [ 1 ] ) << 32 );
	uint64_t divisor = operands [ 2 ] | ( static_cast < uint64_t > ( operands [ 3 ] ) << 32 );

	return runtime_divide_unsigned ( dividend, divisor, nullptr );

}

extern "C" uint64_t runtime_unsigned_remainder ( const uint32_t* operands ) {

	uint64_t dividend = operands [ 0 ] | ( static_cast < uint64_t > ( operands [ 1 ] ) << 32 );
	uint64_t divisor = operands [ 2 ] | ( static_cast < uint64_t > ( operands [ 3 ] ) << 32 );
	uint64_t remainder = 0;

	runtime_divide_unsigned ( dividend, divisor, &remainder );

	return remainder;

}

extern "C" int64_t runtime_signed_quotient ( const uint32_t* operands ) {

	int64_t dividend = static_cast < int64_t > ( operands [ 0 ] | ( static_cast < uint64_t > ( operands [ 1 ] ) << 32 ) );
	int64_t divisor = static_cast < int64_t > ( operands [ 2 ] | ( static_cast < uint64_t > ( operands [ 3 ] ) << 32 ) );
	bool negative = ( dividend < 0 ) != ( divisor < 0 );
	uint64_t top = dividend < 0 ? 0 - static_cast < uint64_t > ( dividend ) : static_cast < uint64_t > ( dividend );
	uint64_t bottom = divisor < 0 ? 0 - static_cast < uint64_t > ( divisor ) : static_cast < uint64_t > ( divisor );
	uint64_t quotient = runtime_divide_unsigned ( top, bottom, nullptr );

	return negative ? static_cast < int64_t > ( 0 - quotient ) : static_cast < int64_t > ( quotient );

}

extern "C" int64_t runtime_signed_remainder ( const uint32_t* operands ) {

	int64_t dividend = static_cast < int64_t > ( operands [ 0 ] | ( static_cast < uint64_t > ( operands [ 1 ] ) << 32 ) );
	int64_t divisor = static_cast < int64_t > ( operands [ 2 ] | ( static_cast < uint64_t > ( operands [ 3 ] ) << 32 ) );
	uint64_t top = dividend < 0 ? 0 - static_cast < uint64_t > ( dividend ) : static_cast < uint64_t > ( dividend );
	uint64_t bottom = divisor < 0 ? 0 - static_cast < uint64_t > ( divisor ) : static_cast < uint64_t > ( divisor );
	uint64_t remainder = 0;

	runtime_divide_unsigned ( top, bottom, &remainder );

	return dividend < 0 ? static_cast < int64_t > ( 0 - remainder ) : static_cast < int64_t > ( remainder );

}

__asm__ (
	".att_syntax\n"
	".text\n"
	".globl __aulldiv\n"
	"__aulldiv:\n"
	"	leal 4(%esp), %eax\n"
	"	pushl %eax\n"
	"	calll _runtime_unsigned_quotient\n"
	"	addl $4, %esp\n"
	"	retl $16\n"
	".globl __aullrem\n"
	"__aullrem:\n"
	"	leal 4(%esp), %eax\n"
	"	pushl %eax\n"
	"	calll _runtime_unsigned_remainder\n"
	"	addl $4, %esp\n"
	"	retl $16\n"
	".globl __alldiv\n"
	"__alldiv:\n"
	"	leal 4(%esp), %eax\n"
	"	pushl %eax\n"
	"	calll _runtime_signed_quotient\n"
	"	addl $4, %esp\n"
	"	retl $16\n"
	".globl __allrem\n"
	"__allrem:\n"
	"	leal 4(%esp), %eax\n"
	"	pushl %eax\n"
	"	calll _runtime_signed_remainder\n"
	"	addl $4, %esp\n"
	"	retl $16\n"
);

#endif
