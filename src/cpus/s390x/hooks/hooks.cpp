#include "cpus/s390x/hooks/hooks.h"
#include "isa/words/words.h"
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

	if ( switch_step ( ins, state, out ) )
		return;

	if ( ins.control == isa::flow::NONE && !ins.writes && ins.length >= 2 ) {

		int32_t target = r1;

		if ( ( first >> 8 ) < 0x40 && ( first >> 8 ) != 0x07 )
			target = static_cast < int32_t > ( ( first >> 4 ) & 15 );
		else if ( ( first >> 8 ) == 0xB9 || ( first >> 8 ) == 0xB3 || ( first >> 8 ) == 0xB2 )
			target = static_cast < int32_t > ( ( ins.units [ 1 ] >> 4 ) & 15 );

		isa::forget ( state, target );

	}

}

bool cpus::s390x::switch_step ( const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	bool wide = isa::named ( ins, "lg" );
	bool relative = isa::named ( ins, "lgf" );
	bool adds = isa::named ( ins, "agr" );
	bool jumps = isa::named ( ins, "br" );

	if ( !wide && !relative && !adds && !jumps )
		return false;

	char text [ 160 ];

	isa::instruction_text ( ins, text, 160 );

	const char* at = text;

	while ( *at && *at != ' ' )
		at++;

	while ( *at == ' ' )
		at++;

	int32_t first = isa::take_reg ( at, "%r", 16 );

	if ( first < 0 )
		return false;

	if ( jumps ) {

		if ( state.form [ first ] == isa::held::ENTRY ) {

			isa::table_at ( out, state.where [ first ], state.size [ first ], 0, isa::POINTER_TABLE );

			if ( state.value [ first ] ) {

				out.anchor = state.value [ first ];
				out.sign = true;

			}

		}

		return true;

	}

	if ( !isa::take_text ( at, ", " ) ) {

		isa::forget ( state, first );

		return true;

	}

	if ( adds ) {

		int32_t second = isa::take_reg ( at, "%r", 16 );
		uint64_t anchor = 0;

		if ( second >= 0 && state.form [ first ] == isa::held::ENTRY && state.value [ first ] && isa::holding ( state, second, anchor ) && anchor == state.value [ first ] )
			return true;

		if ( second >= 0 && state.form [ second ] == isa::held::ENTRY && state.value [ second ] && isa::holding ( state, first, anchor ) && anchor == state.value [ second ] ) {

			uint64_t where = state.where [ second ];
			uint8_t size = state.size [ second ];

			isa::entry_of ( state, first, where, size );
			state.value [ first ] = anchor;

			return true;

		}

		isa::forget ( state, first );

		return true;

	}

	int64_t displacement = 0;
	int32_t index = -1;
	int32_t base = -1;
	uint64_t table = 0;

	if ( isa::take_value ( at, displacement ) && isa::take_text ( at, "(" ) && ( index = isa::take_reg ( at, "%r", 16 ) ) >= 0 && isa::take_text ( at, "," ) && ( base = isa::take_reg ( at, "%r", 16 ) ) >= 0 && ( isa::holding ( state, base, table ) || isa::holding ( state, index, table ) ) ) {

		table += static_cast < uint64_t > ( displacement );
		isa::entry_of ( state, first, table, relative ? 4 : 8 );
		state.value [ first ] = relative ? table : 0;

		return true;

	}

	isa::forget ( state, first );

	return true;

}

bool cpus::s390x::opens ( const isa::description& cpu, const uint8_t* bytes, size_t size ) {

	return size >= 6 && bytes [ 0 ] == 0xEB && bytes [ 5 ] == 0x24 && ( bytes [ 2 ] >> 4 ) == 15;

}