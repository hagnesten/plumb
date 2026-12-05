#include "cpus/arc/hooks/hooks.h"
#include "cpus/arc/table/table.h"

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

	}

}