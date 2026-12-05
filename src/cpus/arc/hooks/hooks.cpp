#include "cpus/arc/hooks/hooks.h"
#include "cpus/arc/table/table.h"
#include "isa/words/words.h"

int64_t cpus::arc::branch_offset ( const isa::instruction& ins, int64_t raw, int32_t width ) {

	uint32_t major = ins.units [ 0 ] >> 11;

	if ( ins.count == 1 ) {

		if ( major == 0x1F )
			return isa::sign_extend ( raw << 2, 13 );

		if ( major == 0x1D )
			return isa::sign_extend ( raw << 1, 8 );

		if ( width == 6 )
			return isa::sign_extend ( raw << 1, 7 );

		return isa::sign_extend ( raw << 1, 10 );

	}

	if ( major == 0 && width == 20 )
		return isa::sign_extend ( ( ( raw & 0x3FF ) << 11 ) | ( ( raw >> 10 ) << 1 ), 21 );

	if ( major == 0 && width == 24 )
		return isa::sign_extend ( ( ( raw & 0xF ) << 21 ) | ( ( ( raw >> 4 ) & 0x3FF ) << 11 ) | ( ( raw >> 14 ) << 1 ), 25 );

	if ( major == 1 && width == 19 )
		return isa::sign_extend ( ( ( raw & 0x3FF ) << 11 ) | ( ( raw >> 10 ) << 2 ), 21 );

	if ( major == 1 && width == 23 )
		return isa::sign_extend ( ( ( raw & 0xF ) << 21 ) | ( ( ( raw >> 4 ) & 0x3FF ) << 11 ) | ( ( raw >> 14 ) << 2 ), 25 );

	if ( major == 1 && width == 8 )
		return isa::sign_extend ( ( ( raw & 1 ) << 8 ) | ( ( raw >> 1 ) << 1 ), 9 );

	return 0;

}

bool cpus::arc::hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	int64_t raw = 0;
	int32_t width = 0;

	if ( !isa::field ( out, 't', raw, width ) )
		return false;

	uint64_t target = ( ( out.address & ~3ull ) + static_cast < uint64_t > ( branch_offset ( out, raw, width ) ) ) & 0xFFFFFFFFull;

	isa::set_field ( out, 'w', static_cast < int64_t > ( target ), 64 );

	return true;

}

bool cpus::arc::print ( const isa::description& cpu, const isa::instruction& ins, int32_t variant, int64_t value, isa::text_line& out ) {

	int64_t high = 0;
	int32_t width = 0;

	if ( variant == 0 ) {

		isa::field ( ins, 'e', high, width );
		out.put ( registers [ ( ( high << 3 ) | value ) & 63 ] );

		return true;

	}

	if ( variant == 2 ) {

		isa::field ( ins, 'j', high, width );
		isa::put_signed ( out, isa::sign_extend ( ( high << 6 ) | value, 12 ), false, false );

		return true;

	}

	if ( variant == 4 ) {

		out.put ( registers [ ( ( ( value & 7 ) << 3 ) | ( value >> 3 ) ) & 63 ] );

		return true;

	}

	if ( variant == 6 ) {

		isa::put_signed ( out, value == 7 ? -1 : value, false, false );

		return true;

	}

	if ( variant == 5 ) {

		int64_t reg = ( ( value & 3 ) << 3 ) | ( ( value >> 2 ) & 7 );

		out.put ( reg == 30 ? "0" : registers [ reg ] );

		return true;

	}

	if ( variant == 3 ) {

		isa::put_signed ( out, isa::sign_extend ( ( ( value & 1 ) << 8 ) | ( value >> 1 ), 9 ), false, false );

		return true;

	}

	return false;

}

void cpus::arc::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	if ( ins.control == isa::flow::CALL ) {

		for ( int32_t r = 0; r < 13; r++ )
			isa::forget ( state, r );

		isa::forget ( state, 31 );

		return;

	}

	char text [ 160 ];

	isa::instruction_text ( ins, text, 160 );

	const char* at = text;

	while ( *at && *at != ' ' )
		at++;

	while ( *at == ' ' )
		at++;

	if ( ins.control == isa::flow::JUMP && isa::take_text ( at, "[" ) ) {

		int32_t reg = isa::take_reg ( at, "%r", 32 );

		if ( reg >= 0 && state.form [ reg ] == isa::held::ENTRY )
			isa::table_at ( out, state.where [ reg ], state.size [ reg ], 0, isa::POINTER_TABLE );

		return;

	}

	int32_t first = isa::take_reg ( at, "%r", 32 );

	if ( first < 0 || !isa::take_text ( at, ", " ) )
		return;

	int64_t number = 0;
	uint64_t table = 0;

	if ( ( isa::starts ( ins.name, "mov" ) ) && isa::take_value ( at, number ) && !*at ) {

		isa::hold ( state, first, static_cast < uint64_t > ( number ) & 0xFFFFFFFFull );

		return;

	}

	if ( isa::starts ( ins.name, "ld.as" ) || isa::starts ( ins.name, "ld_s.as" ) ) {

		int32_t base = -1;

		if ( isa::take_text ( at, "[" ) && ( base = isa::take_reg ( at, "%r", 32 ) ) >= 0 && isa::holding ( state, base, table ) ) {

			isa::entry_of ( state, first, table, 4 );

			return;

		}

	}

	if ( !isa::starts ( ins.name, "st" ) )
		isa::forget ( state, first );

}