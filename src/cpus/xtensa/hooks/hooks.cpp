#include "cpus/xtensa/hooks/hooks.h"

bool cpus::xtensa::hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	uint32_t b0 = out.units [ 0 ];
	uint32_t b1 = out.count > 1 ? out.units [ 1 ] : 0;
	uint32_t b2 = out.count > 2 ? out.units [ 2 ] : 0;
	uint32_t op0 = b0 & 15;
	uint32_t t = b0 >> 4;
	uint32_t s = b1 & 15;
	uint32_t r = b1 >> 4;
	uint32_t op1 = b2 & 15;
	uint32_t op2 = b2 >> 4;
	uint64_t pc = out.address;
	int64_t value = 0;
	uint64_t target = 0;
	bool aimed = false;
	uint32_t offset18 = ( b2 << 10 ) | ( b1 << 2 ) | ( b0 >> 6 );

	switch ( op0 ) {

		case 0:

			if ( op1 == 1 )
				value = 32 - static_cast < int64_t > ( ( ( op2 & 1 ) << 4 ) | t );
			else if ( op1 == 0 )
				value = static_cast < int64_t > ( ( ( t & 1 ) << 4 ) | s );
			else if ( op1 == 3 )
				value = static_cast < int64_t > ( t + 7 );
			else if ( op1 == 9 )
				value = static_cast < int64_t > ( r ) * 4 - 64;
			else
				return false;

			break;

		case 1:
			target = ( ( pc + 3 ) & ~3ull ) + static_cast < uint64_t > ( ( static_cast < int64_t > ( ( b2 << 8 ) | b1 ) - 65536 ) * 4 );
			aimed = true;
			break;

		case 2:
			value = isa::sign_extend ( ( s << 8 ) | b2, 12 );
			break;

		case 5:
			target = ( pc & ~3ull ) + static_cast < uint64_t > ( isa::sign_extend ( offset18, 18 ) * 4 ) + 4;
			aimed = true;
			break;

		case 6: {

			uint32_t n = t & 3;
			uint32_t m = t >> 2;

			if ( n == 0 )
				target = pc + 4 + static_cast < uint64_t > ( isa::sign_extend ( offset18, 18 ) );
			else if ( n == 1 )
				target = pc + 4 + static_cast < uint64_t > ( isa::sign_extend ( ( b2 << 4 ) | r, 12 ) );
			else if ( n == 3 && m == 1 && r >= 8 )
				target = pc + 4 + b2;
			else
				target = pc + 4 + static_cast < uint64_t > ( isa::sign_extend ( b2, 8 ) );

			aimed = true;

			break;

		}

		case 7:
			target = pc + 4 + static_cast < uint64_t > ( isa::sign_extend ( b2, 8 ) );
			aimed = true;
			break;

		case 11:
			value = t ? static_cast < int64_t > ( t ) : -1;
			break;

		case 12:

			if ( t & 8 ) {

				target = pc + 4 + ( ( ( t & 3 ) << 4 ) | r );
				aimed = true;

			} else {

				int64_t raw = static_cast < int64_t > ( ( ( t & 7 ) << 4 ) | r );

				value = ( raw & 0x60 ) == 0x60 ? raw - 128 : raw;

			}

			break;

		default:
			return false;

	}

	if ( aimed )
		isa::set_field ( out, op0 == 1 ? 'v' : 't', static_cast < int64_t > ( target & 0xFFFFFFFFull ), 32 );
	else
		isa::set_field ( out, 'v', value, 32 );

	return true;

}

const char* cpus::xtensa::special_name ( uint32_t number ) {

	switch ( number ) {

		case 0: return "lbeg";
		case 1: return "lend";
		case 2: return "lcount";
		case 3: return "sar";
		case 4: return "br";
		case 5: return "litbase";
		case 12: return "scompare1";
		case 16: return "acclo";
		case 17: return "acchi";
		case 32: return "m0";
		case 33: return "m1";
		case 34: return "m2";
		case 35: return "m3";
		case 72: return "windowbase";
		case 73: return "windowstart";
		case 83: return "ptevaddr";
		case 89: return "mmid";
		case 90: return "rasid";
		case 91: return "itlbcfg";
		case 92: return "dtlbcfg";
		case 96: return "ibreakenable";
		case 97: return "memctl";
		case 98: return "cacheattr";
		case 99: return "atomctl";
		case 104: return "ddr";
		case 106: return "mepc";
		case 107: return "meps";
		case 108: return "mesave";
		case 109: return "mesr";
		case 110: return "mecr";
		case 111: return "mevaddr";
		case 128: return "ibreaka0";
		case 129: return "ibreaka1";
		case 144: return "dbreaka0";
		case 145: return "dbreaka1";
		case 160: return "dbreakc0";
		case 161: return "dbreakc1";
		case 176: return "configid0";
		case 177: return "epc1";
		case 178: return "epc2";
		case 179: return "epc3";
		case 180: return "epc4";
		case 181: return "epc5";
		case 182: return "epc6";
		case 183: return "epc7";
		case 192: return "depc";
		case 194: return "eps2";
		case 195: return "eps3";
		case 196: return "eps4";
		case 197: return "eps5";
		case 198: return "eps6";
		case 199: return "eps7";
		case 208: return "configid1";
		case 209: return "excsave1";
		case 210: return "excsave2";
		case 211: return "excsave3";
		case 212: return "excsave4";
		case 213: return "excsave5";
		case 214: return "excsave6";
		case 215: return "excsave7";
		case 224: return "cpenable";
		case 226: return "interrupt";
		case 227: return "intclear";
		case 228: return "intenable";
		case 230: return "ps";
		case 231: return "vecbase";
		case 232: return "exccause";
		case 233: return "debugcause";
		case 234: return "ccount";
		case 235: return "prid";
		case 236: return "icount";
		case 237: return "icountlevel";
		case 238: return "excvaddr";
		case 240: return "ccompare0";
		case 241: return "ccompare1";
		case 242: return "ccompare2";
		case 244: return "misc0";
		case 245: return "misc1";
		case 246: return "misc2";
		case 247: return "misc3";
		default: return nullptr;

	}

}

const char* cpus::xtensa::user_name ( uint32_t number ) {

	switch ( number ) {

		case 231: return "threadptr";
		case 232: return "fcr";
		case 233: return "fsr";
		default: return nullptr;

	}

}

bool cpus::xtensa::print ( const isa::description& cpu, const isa::instruction& ins, int32_t variant, int64_t value, isa::text_line& out ) {

	const char* name = variant == 1 ? special_name ( static_cast < uint32_t > ( value ) & 0xFF ) : user_name ( static_cast < uint32_t > ( value ) & 0xFF );

	if ( name )
		out.put ( name );
	else
		isa::put_decimal ( out, static_cast < uint64_t > ( value ) & 0xFF );

	return true;

}

void cpus::xtensa::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	uint32_t b0 = ins.units [ 0 ];
	uint32_t b1 = ins.count > 1 ? ins.units [ 1 ] : 0;
	uint32_t b2 = ins.count > 2 ? ins.units [ 2 ] : 0;
	uint32_t op0 = b0 & 15;
	int32_t t = static_cast < int32_t > ( b0 >> 4 );
	int32_t s = static_cast < int32_t > ( b1 & 15 );
	int32_t r = static_cast < int32_t > ( b1 >> 4 );
	uint32_t op1 = b2 & 15;
	uint32_t op2 = b2 >> 4;
	uint64_t one = 0;
	uint64_t two = 0;
	int64_t value = 0;
	int32_t width = 0;

	switch ( op0 ) {

		case 1:
			isa::field ( ins, 'v', value, width );
			isa::forget ( state, t );
			isa::load_from ( out, static_cast < uint64_t > ( value ) & 0xFFFFFFFFull, t, 4, false );
			return;

		case 2:

			if ( r == 10 ) {

				isa::field ( ins, 'v', value, width );
				isa::hold ( state, t, static_cast < uint64_t > ( value ) & 0xFFFFFFFFull );

				return;

			}

			if ( r == 12 || r == 13 ) {

				int64_t add = isa::sign_extend ( b2, 8 ) * ( r == 13 ? 256 : 1 );

				if ( isa::holding ( state, s, one ) )
					isa::hold ( state, t, ( one + static_cast < uint64_t > ( add ) ) & 0xFFFFFFFFull );
				else
					isa::forget ( state, t );

				return;

			}

			if ( r == 0 || r == 1 || r == 2 || r == 9 || r == 11 ) {

				uint64_t scale = r == 2 || r == 11 ? 4 : ( r == 0 ? 1 : 2 );

				if ( isa::holding ( state, s, one ) )
					isa::refer ( out, ( one + b2 * scale ) & 0xFFFFFFFFull, false );

				if ( r == 2 && !b2 && state.form [ s ] == isa::held::BASED )
					isa::entry_of ( state, t, state.where [ s ], 4 );
				else
					isa::forget ( state, t );

				return;

			}

			if ( r == 4 || r == 5 || r == 6 || r == 15 ) {

				uint64_t scale = r == 6 || r == 15 ? 4 : ( r == 4 ? 1 : 2 );

				if ( isa::holding ( state, s, one ) )
					isa::refer ( out, ( one + b2 * scale ) & 0xFFFFFFFFull, true );

				return;

			}

			if ( r == 14 )
				isa::forget ( state, t );

			return;

		case 0:

			if ( op1 == 0 && op2 == 0 && r == 0 && ( t == 10 || t >= 12 ) ) {

				if ( isa::holding ( state, s, one ) )
					isa::land ( out, one );
				else if ( t == 10 && state.form [ s ] == isa::held::ENTRY )
					isa::table_at ( out, state.where [ s ], 4, 0, isa::POINTER_TABLE );

				return;

			}

			if ( op1 == 0 && op2 == 2 && s == t ) {

				isa::copy_reg ( state, r, s );

				return;

			}

			if ( op1 == 0 && op2 >= 8 && op2 <= 11 ) {

				bool first = isa::holding ( state, s, one );
				bool second = isa::holding ( state, t, two );
				uint32_t shift = op2 - 8;

				if ( first && second )
					isa::hold ( state, r, ( ( one << shift ) + two ) & 0xFFFFFFFFull );
				else if ( second && !first )
					isa::base_of ( state, r, two );
				else if ( first && !second && !shift )
					isa::base_of ( state, r, one );
				else
					isa::forget ( state, r );

				return;

			}

			if ( op1 == 0 && op2 == 0 )
				return;

			if ( op1 == 1 && op2 == 6 ) {

				isa::forget ( state, t );

				return;

			}

			if ( ( op1 == 3 && ( op2 == 0 || op2 == 14 ) ) || ( op1 == 10 && op2 == 15 && t == 4 ) ) {

				isa::forget ( state, op1 == 3 && op2 == 0 ? t : r );

				return;

			}

			if ( op1 == 3 && ( op2 == 1 || op2 == 15 ) )
				return;

			if ( op1 == 8 || op1 == 10 || op1 == 11 || ( op1 == 9 && op2 == 4 ) )
				return;

			if ( op1 == 9 ) {

				isa::forget ( state, t );

				return;

			}

			if ( op1 == 2 && op2 <= 4 )
				return;

			isa::forget ( state, r );

			return;

		case 5:
			return;

		case 8:

			if ( isa::holding ( state, s, one ) )
				isa::refer ( out, ( one + static_cast < uint64_t > ( r ) * 4 ) & 0xFFFFFFFFull, false );

			if ( !r && state.form [ s ] == isa::held::BASED )
				isa::entry_of ( state, t, state.where [ s ], 4 );
			else
				isa::forget ( state, t );

			return;

		case 9:

			if ( isa::holding ( state, s, one ) )
				isa::refer ( out, ( one + static_cast < uint64_t > ( r ) * 4 ) & 0xFFFFFFFFull, true );

			return;

		case 10:

			if ( isa::holding ( state, s, one ) && isa::holding ( state, t, two ) )
				isa::hold ( state, r, ( one + two ) & 0xFFFFFFFFull );
			else
				isa::forget ( state, r );

			return;

		case 11:
			isa::field ( ins, 'v', value, width );

			if ( isa::holding ( state, s, one ) )
				isa::hold ( state, r, ( one + static_cast < uint64_t > ( value ) ) & 0xFFFFFFFFull );
			else
				isa::forget ( state, r );

			return;

		case 12:

			if ( !( t & 8 ) ) {

				isa::field ( ins, 'v', value, width );
				isa::hold ( state, s, static_cast < uint64_t > ( value ) & 0xFFFFFFFFull );

			}

			return;

		case 13:

			if ( r == 0 )
				isa::copy_reg ( state, t, s );

			return;

		default:
			return;

	}

}

bool cpus::xtensa::opens ( const isa::description& cpu, const uint8_t* bytes, size_t size ) {

	return size >= 3 && bytes [ 0 ] == 0x36 && ( bytes [ 1 ] & 15 ) == 1;

}
