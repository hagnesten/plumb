#include "isa/instruction/instruction.h"

bool isa::field ( const instruction& ins, char letter, int64_t& value, int32_t& width ) {

	for ( int32_t i = 0; i < ins.fields; i++ ) {

		if ( ins.letters [ i ] != letter )
			continue;

		value = ins.values [ i ];
		width = ins.widths [ i ];

		return true;

	}

	return false;

}

void isa::set_field ( instruction& ins, char letter, int64_t value, int32_t width ) {

	for ( int32_t i = 0; i < ins.fields; i++ ) {

		if ( ins.letters [ i ] != letter )
			continue;

		ins.values [ i ] = value;
		ins.widths [ i ] = static_cast < uint8_t > ( width );

		return;

	}

	if ( ins.fields >= entry_fields )
		return;

	ins.letters [ ins.fields ] = letter;
	ins.values [ ins.fields ] = value;
	ins.widths [ ins.fields ] = static_cast < uint8_t > ( width );
	ins.fields++;

}

int64_t isa::sign_extend ( int64_t value, int32_t width ) {

	if ( width <= 0 || width >= 64 )
		return value;

	int32_t shift = 64 - width;

	return static_cast < int64_t > ( static_cast < uint64_t > ( value ) << shift ) >> shift;

}

uint64_t isa::wrap_target ( const instruction& ins, uint64_t value ) {

	int32_t bits = ins.cpu ? ins.cpu->address_bits : 64;

	if ( bits >= 64 )
		return value;

	uint64_t mask = ( 1ull << bits ) - 1;

	return ( value & mask ) | ( ins.next ( ) & ~mask );

}

void isa::set_text ( char* out, int32_t room, const char* text ) {

	int32_t i = 0;

	for ( ; text && text [ i ] && i < room - 1; i++ )
		out [ i ] = text [ i ];

	out [ i ] = 0;

}

void isa::add_text ( char* out, int32_t room, const char* text ) {

	int32_t at = 0;

	while ( at < room - 1 && out [ at ] )
		at++;

	for ( int32_t i = 0; text && text [ i ] && at < room - 1; i++ )
		out [ at++ ] = text [ i ];

	out [ at ] = 0;

}

void isa::aim ( instruction& ins, uint64_t target ) {

	ins.target = target;
	ins.direct = true;
	ins.aimed = true;

}
