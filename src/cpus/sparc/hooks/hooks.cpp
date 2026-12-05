#include "cpus/sparc/hooks/hooks.h"
#include "cpus/sparc/table/table.h"

bool cpus::sparc::hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	int64_t value = 0;
	int32_t width = 0;
	int64_t annul = 0;
	int32_t bits = 0;

	if ( !isa::field ( out, 'd', value, width ) )
		return false;

	uint64_t target = out.address + static_cast < uint64_t > ( isa::sign_extend ( value, width ) * 4 );

	if ( cpu.address_bits < 64 )
		target &= ( 1ull << cpu.address_bits ) - 1;

	isa::set_field ( out, 't', static_cast < int64_t > ( target ), 64 );

	if ( isa::field ( out, 'a', annul, bits ) && annul )
		out.annulled = true;

	return true;

}

bool cpus::sparc::print ( const isa::description& cpu, const isa::instruction& ins, int32_t variant, int64_t value, isa::text_line& out ) {

	if ( variant == 1 ) {

		static const char* const prefetches [ 24 ] = { "#n_reads", "#one_read", "#n_writes", "#one_write", "#page", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "#unified", nullptr, nullptr, "#n_reads_strong", "#one_read_strong", "#n_writes_strong", "#one_write_strong" };

		if ( value >= 0 && value < 24 && prefetches [ value ] )
			out.put ( prefetches [ value ] );
		else
			isa::put_signed ( out, value, false, false );

		return true;

	}

	if ( variant == 2 ) {

		static const char* const barriers [ 7 ] = { "#LoadLoad", "#StoreLoad", "#LoadStore", "#StoreStore", "#Lookaside", "#MemIssue", "#Sync" };
		bool first = true;

		for ( int32_t bit = 0; bit < 7; bit++ ) {

			if ( !( ( value >> bit ) & 1 ) )
				continue;

			if ( !first )
				out.put ( L" | " );

			out.put ( barriers [ bit ] );
			first = false;

		}

		if ( first )
			out.put ( L"0" );

		return true;

	}

	if ( variant != 0 )
		return false;

	for ( int32_t i = 0; i < asi_name_count; i++ ) {

		if ( asi_names [ i ].value == value ) {

			out.put ( asi_names [ i ].name );

			return true;

		}

	}

	isa::put_hex ( out, static_cast < uint64_t > ( value ) );

	return true;

}

bool cpus::sparc::second_operand ( const isa::tracked& state, uint32_t word, uint64_t& value ) {

	if ( ( word >> 13 ) & 1 ) {

		value = static_cast < uint64_t > ( isa::sign_extend ( word & 0x1FFF, 13 ) );

		return true;

	}

	return isa::holding ( state, static_cast < int32_t > ( word & 31 ), value );

}

void cpus::sparc::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	uint32_t w = ins.units [ 0 ];
	uint32_t op = w >> 30;
	int32_t rd = static_cast < int32_t > ( ( w >> 25 ) & 31 );
	uint32_t op3 = ( w >> 19 ) & 63;
	int32_t rs1 = static_cast < int32_t > ( ( w >> 14 ) & 31 );
	bool immediate = ( ( w >> 13 ) & 1 ) != 0;
	uint64_t mask = cpu.address_bits >= 64 ? ~0ull : 0xFFFFFFFFull;
	uint64_t one = 0;
	uint64_t two = 0;

	isa::hold ( state, 0, 0 );

	if ( op == 0 ) {

		if ( ( ( w >> 22 ) & 7 ) == 4 && rd )
			isa::hold ( state, rd, ( static_cast < uint64_t > ( w & 0x3FFFFF ) << 10 ) & mask );

		return;

	}

	if ( op == 1 ) {

		isa::forget ( state, 15 );

		return;

	}

	bool first = isa::holding ( state, rs1, one );
	bool second = second_operand ( state, w, two );

	if ( op == 2 ) {

		switch ( op3 ) {

			case 0x00:
			case 0x02:

				if ( !rd )
					return;

				if ( first && second )
					isa::hold ( state, rd, ( op3 ? ( one | two ) : ( one + two ) ) & mask );
				else if ( op3 == 0 && first && !immediate )
					isa::base_of ( state, rd, one );
				else if ( op3 == 0 && second && !immediate && state.form [ rs1 ] != isa::held::BASED )
					isa::base_of ( state, rd, two );
				else
					isa::forget ( state, rd );

				return;

			case 0x38:

				if ( first && second )
					isa::land ( out, ( one + two ) & mask );
				else if ( immediate && !two && state.form [ rs1 ] == isa::held::ENTRY )
					isa::table_at ( out, state.where [ rs1 ], state.size [ rs1 ], 0, isa::POINTER_TABLE );

				if ( rd )
					isa::forget ( state, rd );

				return;

			case 0x3C:

				for ( int32_t r = 8; r < 16; r++ )
					isa::copy_reg ( state, r + 16, r );

				for ( int32_t r = 8; r < 24; r++ )
					isa::forget ( state, r );

				if ( rd )
					isa::forget ( state, rd );

				return;

			case 0x3D: {

				bool known = first && second;
				uint64_t sum = ( one + two ) & mask;

				for ( int32_t r = 24; r < 32; r++ )
					isa::copy_reg ( state, r - 16, r );

				for ( int32_t r = 16; r < 32; r++ )
					isa::forget ( state, r );

				if ( rd && known )
					isa::hold ( state, rd, sum );
				else if ( rd )
					isa::forget ( state, rd );

				return;

			}

			case 0x14:
			case 0x10:
			case 0x12:

				if ( rd )
					isa::forget ( state, rd );

				return;

			default:

				if ( rd && op3 != 0x34 && op3 != 0x35 && op3 != 0x30 && op3 != 0x31 && op3 != 0x32 && op3 != 0x33 && op3 != 0x3A && op3 != 0x3B )
					isa::forget ( state, rd );

				return;

		}

	}

	bool store = ( op3 & 0x0C ) == 0x04 || op3 == 0x0E || op3 == 0x1E || ( op3 >= 0x24 && op3 <= 0x27 );

	if ( first && second )
		isa::refer ( out, ( one + two ) & mask, store );

	if ( store || ( op3 & 0x20 ) )
		return;

	if ( !rd )
		return;

	if ( !immediate && ( op3 == 0x00 || op3 == 0x08 || op3 == 0x0B ) && ( first != isa::holding ( state, static_cast < int32_t > ( w & 31 ), two ) ) )
		isa::entry_of ( state, rd, first ? one : two, static_cast < uint8_t > ( op3 == 0x0B ? 8 : 4 ) );
	else if ( immediate && !( w & 0x1FFF ) && state.form [ rs1 ] == isa::held::BASED && ( op3 == 0x00 || op3 == 0x08 || op3 == 0x0B ) )
		isa::entry_of ( state, rd, state.where [ rs1 ], static_cast < uint8_t > ( op3 == 0x0B ? 8 : 4 ) );
	else
		isa::forget ( state, rd );

}

bool cpus::sparc::opens ( const isa::description& cpu, const uint8_t* bytes, size_t size ) {

	return size >= 4 && bytes [ 0 ] == 0x9D && bytes [ 1 ] == 0xE3 && ( bytes [ 2 ] & 0xF0 ) == 0xB0;

}