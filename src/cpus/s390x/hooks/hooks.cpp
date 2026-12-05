#include "cpus/s390x/hooks/hooks.h"
#include "cpus/s390x/table/table.h"

bool cpus::s390x::relative_letter ( const isa::instruction& ins, char& letter ) {

	for ( int32_t i = 0; ins.syntax [ i ]; i++ ) {

		if ( ins.syntax [ i ] == '%' && ins.syntax [ i + 1 ] == 'h' && ins.syntax [ i + 2 ] == '9' ) {

			letter = ins.syntax [ i + 3 ];

			return true;

		}

	}

	return false;

}

uint64_t cpus::s390x::relative_target ( const isa::instruction& ins, char letter ) {

	int64_t raw = 0;
	int32_t width = 0;

	if ( !isa::field ( ins, letter, raw, width ) )
		return 0;

	return ins.address + static_cast < uint64_t > ( isa::sign_extend ( raw, width ) * 2 );

}

bool cpus::s390x::hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	char letter = 0;

	if ( !relative_letter ( out, letter ) )
		return true;

	if ( out.control != isa::flow::NONE )
		isa::aim ( out, relative_target ( out, letter ) );

	return true;

}

bool cpus::s390x::print ( const isa::description& cpu, const isa::instruction& ins, int32_t variant, int64_t value, isa::text_line& out ) {

	if ( variant == 9 ) {

		char letter = 0;

		if ( !relative_letter ( ins, letter ) )
			return false;

		isa::put_hex ( out, relative_target ( ins, letter ) );

		return true;

	}

	bool second = ( variant & 8 ) != 0;
	int64_t displacement = value;
	int64_t high = 0;
	int64_t index = 0;
	int64_t base = 0;
	int64_t length = 0;
	int32_t width = 0;

	if ( ( variant & 4 ) && isa::field ( ins, second ? 'v' : 'u', high, width ) )
		displacement = isa::sign_extend ( ( high << 12 ) | ( value & 0xFFF ), 20 );

	isa::field ( ins, second ? 'g' : 'b', base, width );

	if ( variant & 1 )
		isa::field ( ins, second ? 'y' : 'x', index, width );

	if ( variant & 2 )
		isa::field ( ins, second ? 'm' : 'l', length, width );

	isa::put_signed ( out, displacement, false, true );

	if ( variant & 2 ) {

		out.put ( L'(' );
		isa::put_decimal ( out, static_cast < uint64_t > ( length + 1 ) );

		if ( base ) {

			out.put ( L',' );
			out.put ( registers [ base & 15 ] );

		}

		out.put ( L')' );

		return true;

	}

	if ( base ) {

		out.put ( L'(' );

		if ( index ) {

			out.put ( registers [ index & 15 ] );
			out.put ( L',' );

		}

		out.put ( registers [ base & 15 ] );
		out.put ( L')' );

	} else if ( index ) {

		out.put ( L'(' );
		out.put ( registers [ index & 15 ] );
		out.put ( L')' );

	}

	return true;

}

void cpus::s390x::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	uint32_t first = ins.units [ 0 ];
	int32_t r1 = static_cast < int32_t > ( ( first >> 4 ) & 15 );

	if ( ( first & 0xFF0F ) == 0xC000 ) {

		char letter = 0;

		if ( relative_letter ( ins, letter ) ) {

			uint64_t target = relative_target ( ins, letter );

			isa::hold ( state, r1, target );
			isa::refer ( out, target, false );

		}

		return;

	}

	if ( ins.control == isa::flow::CALL ) {

		for ( int32_t r = 0; r < 6; r++ )
			isa::forget ( state, r );

		isa::forget ( state, 14 );

		return;

	}

	if ( ins.control == isa::flow::NONE && !ins.writes && ins.length >= 2 ) {

		int32_t target = r1;

		if ( ( first >> 8 ) < 0x40 && ( first >> 8 ) != 0x07 )
			target = static_cast < int32_t > ( ( first >> 4 ) & 15 );
		else if ( ( first >> 8 ) == 0xB9 || ( first >> 8 ) == 0xB3 || ( first >> 8 ) == 0xB2 )
			target = static_cast < int32_t > ( ( ins.units [ 1 ] >> 4 ) & 15 );

		isa::forget ( state, target );

	}

}

bool cpus::s390x::opens ( const isa::description& cpu, const uint8_t* bytes, size_t size ) {

	return size >= 6 && bytes [ 0 ] == 0xEB && bytes [ 5 ] == 0x24 && ( bytes [ 2 ] >> 4 ) == 15;

}