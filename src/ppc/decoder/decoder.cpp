#include "ppc/decoder/decoder.h"
#include "ppc/vector/vector.h"
#include "ppc/forms/forms.h"
#include "ppc/prefixed/prefixed.h"

const char* const ppc::trap_names [ 32 ] = {
	nullptr, "lgt", "llt", nullptr, "eq", "lge", "lle", nullptr,
	"gt", nullptr, nullptr, nullptr, "ge", nullptr, nullptr, nullptr,
	"lt", nullptr, nullptr, nullptr, "le", nullptr, nullptr, nullptr,
	"ne", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "u",
};

const char* const ppc::condition_names [ 8 ] = { "lt", "gt", "eq", "so", "ge", "le", "ne", "ns" };

const char* const ppc::storage_names [ 24 ] = {
	"lwz", "lwzu", "lbz", "lbzu", "stw", "stwu", "stb", "stbu",
	"lhz", "lhzu", "lha", "lhau", "sth", "sthu", "lmw", "stmw",
	"lfs", "lfsu", "lfd", "lfdu", "stfs", "stfsu", "stfd", "stfdu",
};

const ppc::entry ppc::arithmetic_entries [ ] = {
	{ 8, "subfc", "dab", oe_allowed },
	{ 9, "mulhdu", "dab", 0 },
	{ 10, "addc", "dab", oe_allowed },
	{ 11, "mulhwu", "dab", 0 },
	{ 40, "subf", "dab", oe_allowed },
	{ 73, "mulhd", "dab", 0 },
	{ 75, "mulhw", "dab", 0 },
	{ 104, "neg", "da", oe_allowed | zero_b },
	{ 136, "subfe", "dab", oe_allowed },
	{ 138, "adde", "dab", oe_allowed },
	{ 200, "subfze", "da", oe_allowed | zero_b },
	{ 202, "addze", "da", oe_allowed | zero_b },
	{ 232, "subfme", "da", oe_allowed | zero_b },
	{ 233, "mulld", "dab", oe_allowed },
	{ 234, "addme", "da", oe_allowed | zero_b },
	{ 235, "mullw", "dab", oe_allowed },
	{ 266, "add", "dab", oe_allowed },
	{ 393, "divdeu", "dab", oe_allowed },
	{ 395, "divweu", "dab", oe_allowed },
	{ 425, "divde", "dab", oe_allowed },
	{ 427, "divwe", "dab", oe_allowed },
	{ 457, "divdu", "dab", oe_allowed },
	{ 459, "divwu", "dab", oe_allowed },
	{ 489, "divd", "dab", oe_allowed },
	{ 491, "divw", "dab", oe_allowed },
};

const int32_t ppc::arithmetic_count = sizeof ( arithmetic_entries ) / sizeof ( arithmetic_entries [ 0 ] );

const ppc::entry ppc::fixed_entries [ ] = {
	{ 21, "ldx", "dzb", 0 },
	{ 23, "lwzx", "dzb", 0 },
	{ 24, "slw", "adb", rc_allowed },
	{ 26, "cntlzw", "ad", rc_allowed | zero_b },
	{ 27, "sld", "adb", rc_allowed },
	{ 28, "and", "adb", rc_allowed },
	{ 53, "ldux", "dab", update_form | load_form },
	{ 54, "dcbst", "zb", zero_d },
	{ 55, "lwzux", "dab", update_form | load_form },
	{ 58, "cntlzd", "ad", rc_allowed | zero_b },
	{ 60, "andc", "adb", rc_allowed },
	{ 87, "lbzx", "dzb", 0 },
	{ 119, "lbzux", "dab", update_form | load_form },
	{ 122, "popcntb", "ad", zero_b },
	{ 149, "stdx", "dzb", 0 },
	{ 150, "stwcx.", "dzb", rc_set },
	{ 151, "stwx", "dzb", 0 },
	{ 154, "prtyw", "ad", zero_b },
	{ 181, "stdux", "dab", update_form },
	{ 182, "stqcx.", "dzb", rc_set },
	{ 183, "stwux", "dab", update_form },
	{ 186, "prtyd", "ad", zero_b },
	{ 214, "stdcx.", "dzb", rc_set },
	{ 215, "stbx", "dzb", 0 },
	{ 247, "stbux", "dab", update_form },
	{ 252, "bpermd", "adb", 0 },
	{ 265, "modud", "dab", 0 },
	{ 267, "moduw", "dab", 0 },
	{ 279, "lhzx", "dzb", 0 },
	{ 284, "eqv", "adb", rc_allowed },
	{ 311, "lhzux", "dab", update_form | load_form },
	{ 316, "xor", "adb", rc_allowed },
	{ 341, "lwax", "dzb", 0 },
	{ 343, "lhax", "dzb", 0 },
	{ 373, "lwaux", "dab", update_form | load_form },
	{ 375, "lhaux", "dab", update_form | load_form },
	{ 378, "popcntw", "ad", zero_b },
	{ 407, "sthx", "dzb", 0 },
	{ 412, "orc", "adb", rc_allowed },
	{ 439, "sthux", "dab", update_form },
	{ 476, "nand", "adb", rc_allowed },
	{ 506, "popcntd", "ad", zero_b },
	{ 508, "cmpb", "adb", 0 },
	{ 532, "ldbrx", "dzb", 0 },
	{ 533, "lswx", "dzb", 0 },
	{ 534, "lwbrx", "dzb", 0 },
	{ 535, "lfsx", "fzb", 0 },
	{ 536, "srw", "adb", rc_allowed },
	{ 538, "cnttzw", "ad", rc_allowed | zero_b },
	{ 539, "srd", "adb", rc_allowed },
	{ 567, "lfsux", "fab", update_form },
	{ 570, "cnttzd", "ad", rc_allowed | zero_b },
	{ 597, "lswi", "dzm", 0 },
	{ 599, "lfdx", "fzb", 0 },
	{ 631, "lfdux", "fab", update_form },
	{ 660, "stdbrx", "dzb", 0 },
	{ 661, "stswx", "dzb", 0 },
	{ 662, "stwbrx", "dzb", 0 },
	{ 663, "stfsx", "fzb", 0 },
	{ 694, "stbcx.", "dzb", rc_set },
	{ 695, "stfsux", "fab", update_form },
	{ 725, "stswi", "dzm", 0 },
	{ 726, "sthcx.", "dzb", rc_set },
	{ 727, "stfdx", "fzb", 0 },
	{ 759, "stfdux", "fab", update_form },
	{ 777, "modsd", "dab", 0 },
	{ 779, "modsw", "dab", 0 },
	{ 790, "lhbrx", "dzb", 0 },
	{ 792, "sraw", "adb", rc_allowed },
	{ 794, "srad", "adb", rc_allowed },
	{ 824, "srawi", "adm", rc_allowed },
	{ 855, "lfiwax", "fzb", 0 },
	{ 887, "lfiwzx", "fzb", 0 },
	{ 918, "sthbrx", "dzb", 0 },
	{ 922, "extsh", "ad", rc_allowed | zero_b },
	{ 954, "extsb", "ad", rc_allowed | zero_b },
	{ 982, "icbi", "zb", zero_d },
	{ 983, "stfiwx", "fzb", 0 },
	{ 986, "extsw", "ad", rc_allowed | zero_b },
	{ 1014, "dcbz", "zb", zero_d },
};

const int32_t ppc::fixed_count = sizeof ( fixed_entries ) / sizeof ( fixed_entries [ 0 ] );

const ppc::entry ppc::double_entries [ ] = {
	{ 18, "fdiv", "fgh", rc_allowed | zero_c },
	{ 20, "fsub", "fgh", rc_allowed | zero_c },
	{ 21, "fadd", "fgh", rc_allowed | zero_c },
	{ 22, "fsqrt", "fh", rc_allowed | zero_a | zero_c },
	{ 23, "fsel", "fgih", rc_allowed },
	{ 24, "fre", "fh", rc_allowed | zero_a | zero_c },
	{ 25, "fmul", "fgi", rc_allowed | zero_b },
	{ 26, "frsqrte", "fh", rc_allowed | zero_a | zero_c },
	{ 28, "fmsub", "fgih", rc_allowed },
	{ 29, "fmadd", "fgih", rc_allowed },
	{ 30, "fnmsub", "fgih", rc_allowed },
	{ 31, "fnmadd", "fgih", rc_allowed },
};

const int32_t ppc::double_count = sizeof ( double_entries ) / sizeof ( double_entries [ 0 ] );

const ppc::entry ppc::single_entries [ ] = {
	{ 18, "fdivs", "fgh", rc_allowed | zero_c },
	{ 20, "fsubs", "fgh", rc_allowed | zero_c },
	{ 21, "fadds", "fgh", rc_allowed | zero_c },
	{ 22, "fsqrts", "fh", rc_allowed | zero_a | zero_c },
	{ 24, "fres", "fh", rc_allowed | zero_a | zero_c },
	{ 25, "fmuls", "fgi", rc_allowed | zero_b },
	{ 26, "frsqrtes", "fh", rc_allowed | zero_a | zero_c },
	{ 28, "fmsubs", "fgih", rc_allowed },
	{ 29, "fmadds", "fgih", rc_allowed },
	{ 30, "fnmsubs", "fgih", rc_allowed },
	{ 31, "fnmadds", "fgih", rc_allowed },
	{ 846, "fcfids", "fh", rc_allowed | zero_a },
	{ 974, "fcfidus", "fh", rc_allowed | zero_a },
};

const int32_t ppc::single_count = sizeof ( single_entries ) / sizeof ( single_entries [ 0 ] );

const ppc::entry ppc::extended_entries [ ] = {
	{ 0, "fcmpu", "kgh", 0 },
	{ 8, "fcpsgn", "fgh", rc_allowed },
	{ 12, "frsp", "fh", rc_allowed | zero_a },
	{ 14, "fctiw", "fh", rc_allowed | zero_a },
	{ 15, "fctiwz", "fh", rc_allowed | zero_a },
	{ 32, "fcmpo", "kgh", 0 },
	{ 38, "mtfsb1", "t", rc_allowed | zero_a | zero_b },
	{ 40, "fneg", "fh", rc_allowed | zero_a },
	{ 64, "mcrfs", "kl", zero_b },
	{ 70, "mtfsb0", "t", rc_allowed | zero_a | zero_b },
	{ 72, "fmr", "fh", rc_allowed | zero_a },
	{ 128, "ftdiv", "kgh", 0 },
	{ 136, "fnabs", "fh", rc_allowed | zero_a },
	{ 142, "fctiwu", "fh", rc_allowed | zero_a },
	{ 143, "fctiwuz", "fh", rc_allowed | zero_a },
	{ 160, "ftsqrt", "kh", zero_a },
	{ 264, "fabs", "fh", rc_allowed | zero_a },
	{ 392, "frin", "fh", rc_allowed | zero_a },
	{ 424, "friz", "fh", rc_allowed | zero_a },
	{ 456, "frip", "fh", rc_allowed | zero_a },
	{ 488, "frim", "fh", rc_allowed | zero_a },
	{ 583, "mffs", "f", rc_allowed | zero_a | zero_b },
	{ 814, "fctid", "fh", rc_allowed | zero_a },
	{ 815, "fctidz", "fh", rc_allowed | zero_a },
	{ 838, "fmrgow", "fgh", 0 },
	{ 846, "fcfid", "fh", rc_allowed | zero_a },
	{ 942, "fctidu", "fh", rc_allowed | zero_a },
	{ 943, "fctiduz", "fh", rc_allowed | zero_a },
	{ 966, "fmrgew", "fgh", 0 },
	{ 974, "fcfidu", "fh", rc_allowed | zero_a },
};

const int32_t ppc::extended_count = sizeof ( extended_entries ) / sizeof ( extended_entries [ 0 ] );

uint32_t ppc::read_word ( const uint8_t* bytes, bool big ) {

	if ( big )
		return ( static_cast < uint32_t > ( bytes [ 0 ] ) << 24 ) | ( static_cast < uint32_t > ( bytes [ 1 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ 2 ] ) << 8 ) | bytes [ 3 ];

	return static_cast < uint32_t > ( bytes [ 0 ] ) | ( static_cast < uint32_t > ( bytes [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( bytes [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ 3 ] ) << 24 );

}

uint32_t ppc::bits ( uint32_t code, int32_t low, int32_t width ) {

	return ( code >> low ) & ( ( 1u << width ) - 1 );

}

int64_t ppc::sign_extend ( uint64_t value, int32_t width ) {

	int32_t shift = 64 - width;

	return static_cast < int64_t > ( value << shift ) >> shift;

}

void ppc::set_name ( instruction& out, const char* text ) {

	int32_t i = 0;

	for ( ; text [ i ] && i < 15; i++ )
		out.name [ i ] = text [ i ];

	out.name [ i ] = 0;

}

void ppc::append_name ( instruction& out, const char* text ) {

	int32_t i = 0;

	while ( out.name [ i ] )
		i++;

	for ( ; *text && i < 15; text++ )
		out.name [ i++ ] = *text;

	out.name [ i ] = 0;

}

ppc::operand& ppc::add ( instruction& out, kind type ) {

	operand& item = out.operands [ out.count < 6 ? out.count++ : 5 ];

	item = operand ( );
	item.type = type;

	return item;

}

ppc::operand& ppc::add_reg ( instruction& out, uint32_t number ) {

	operand& item = add ( out, kind::REG );

	item.reg = static_cast < uint8_t > ( number & 31 );

	return item;

}

ppc::operand& ppc::add_ra0 ( instruction& out, uint32_t number ) {

	operand& item = add ( out, kind::RA0 );

	item.reg = static_cast < uint8_t > ( number & 31 );

	return item;

}

ppc::operand& ppc::add_freg ( instruction& out, uint32_t number ) {

	operand& item = add ( out, kind::FREG );

	item.reg = static_cast < uint8_t > ( number & 31 );

	return item;

}

ppc::operand& ppc::add_vreg ( instruction& out, uint32_t number ) {

	operand& item = add ( out, kind::VREG );

	item.reg = static_cast < uint8_t > ( number & 31 );

	return item;

}

ppc::operand& ppc::add_vsreg ( instruction& out, uint32_t number ) {

	operand& item = add ( out, kind::VSREG );

	item.reg = static_cast < uint8_t > ( number & 63 );

	return item;

}

ppc::operand& ppc::add_crf ( instruction& out, uint32_t number ) {

	operand& item = add ( out, kind::CRF );

	item.reg = static_cast < uint8_t > ( number & 7 );

	return item;

}

ppc::operand& ppc::add_crb ( instruction& out, uint32_t number ) {

	operand& item = add ( out, kind::CRB );

	item.reg = static_cast < uint8_t > ( number & 31 );

	return item;

}

ppc::operand& ppc::add_imm ( instruction& out, int64_t value ) {

	operand& item = add ( out, kind::IMM );

	item.value = value;

	return item;

}

ppc::operand& ppc::add_memory ( instruction& out, uint32_t base, int64_t offset ) {

	operand& item = add ( out, kind::MEM );

	item.reg = static_cast < uint8_t > ( base & 31 );
	item.value = offset;

	return item;

}

ppc::operand& ppc::add_label ( instruction& out, uint64_t target ) {

	operand& item = add ( out, kind::LABEL );

	item.value = static_cast < int64_t > ( mask_address ( out, target ) );

	return item;

}

uint64_t ppc::mask_address ( const instruction& out, uint64_t value ) {

	return out.wide ? value : value & 0xFFFFFFFFull;

}

void ppc::add_shape ( instruction& out, uint32_t code, const char* shape ) {

	for ( ; shape && *shape; shape++ ) {

		switch ( *shape ) {

			case 'd':
				add_reg ( out, bits ( code, 21, 5 ) );
				break;

			case 'a':
				add_reg ( out, bits ( code, 16, 5 ) );
				break;

			case 'b':
				add_reg ( out, bits ( code, 11, 5 ) );
				break;

			case 'c':
				add_reg ( out, bits ( code, 6, 5 ) );
				break;

			case 'z':
				add_ra0 ( out, bits ( code, 16, 5 ) );
				break;

			case 'f':
				add_freg ( out, bits ( code, 21, 5 ) );
				break;

			case 'g':
				add_freg ( out, bits ( code, 16, 5 ) );
				break;

			case 'h':
				add_freg ( out, bits ( code, 11, 5 ) );
				break;

			case 'i':
				add_freg ( out, bits ( code, 6, 5 ) );
				break;

			case 'v':
				add_vreg ( out, bits ( code, 21, 5 ) );
				break;

			case 'w':
				add_vreg ( out, bits ( code, 16, 5 ) );
				break;

			case 'x':
				add_vreg ( out, bits ( code, 11, 5 ) );
				break;

			case 'y':
				add_vreg ( out, bits ( code, 6, 5 ) );
				break;

			case 'T':
				add_vsreg ( out, ( bits ( code, 0, 1 ) << 5 ) | bits ( code, 21, 5 ) );
				break;

			case 'U':
				add_vsreg ( out, ( bits ( code, 2, 1 ) << 5 ) | bits ( code, 16, 5 ) );
				break;

			case 'W':
				add_vsreg ( out, ( bits ( code, 1, 1 ) << 5 ) | bits ( code, 11, 5 ) );
				break;

			case 'Y':
				add_vsreg ( out, ( bits ( code, 3, 1 ) << 5 ) | bits ( code, 6, 5 ) );
				break;

			case 'P':
				add_vsreg ( out, ( bits ( code, 3, 1 ) << 5 ) | bits ( code, 21, 5 ) );
				break;

			case 'k':
				add_crf ( out, bits ( code, 23, 3 ) );
				break;

			case 'l':
				add_crf ( out, bits ( code, 18, 3 ) );
				break;

			case 'B':
				add_crb ( out, bits ( code, 21, 5 ) );
				break;

			case 'C':
				add_crb ( out, bits ( code, 16, 5 ) );
				break;

			case 'D':
				add_crb ( out, bits ( code, 11, 5 ) );
				break;

			case 'n':
				add_imm ( out, sign_extend ( bits ( code, 16, 5 ), 5 ) );
				break;

			case 'u':
				add_imm ( out, bits ( code, 16, 5 ) );
				break;

			case 'm':
				add_imm ( out, bits ( code, 11, 5 ) );
				break;

			case 't':
				add_imm ( out, bits ( code, 21, 5 ) );
				break;

			case 'e':
				add_imm ( out, sign_extend ( code & 0xFFFF, 16 ) );
				break;

			case 'E':
				add_imm ( out, code & 0xFFFF );
				break;

			case 'M':
				add_memory ( out, bits ( code, 16, 5 ), sign_extend ( code & 0xFFFF, 16 ) );
				break;

			case 'Q':
				add_memory ( out, bits ( code, 16, 5 ), sign_extend ( code & 0xFFFC, 16 ) );
				break;

			case 'V':
				add_memory ( out, bits ( code, 16, 5 ), sign_extend ( code & 0xFFF0, 16 ) );
				break;

			default:
				break;

		}

	}

}

const ppc::entry* ppc::find ( const entry* table, int32_t count, uint32_t xo ) {

	for ( int32_t i = 0; i < count; i++ ) {

		if ( table [ i ].xo == xo )
			return table + i;

	}

	return nullptr;

}

bool ppc::apply_fields ( instruction& out, uint32_t code, const entry* item ) {

	if ( !item )
		return false;

	if ( ( ( item->flags & zero_a ) && bits ( code, 16, 5 ) ) || ( ( item->flags & zero_b ) && bits ( code, 11, 5 ) ) || ( ( item->flags & zero_c ) && bits ( code, 6, 5 ) ) || ( ( item->flags & zero_d ) && bits ( code, 21, 5 ) ) )
		return false;

	uint32_t ra = bits ( code, 16, 5 );

	if ( ( item->flags & update_form ) && ( !ra || ( ( item->flags & load_form ) && ra == bits ( code, 21, 5 ) ) ) )
		return false;

	set_name ( out, item->name );
	add_shape ( out, code, item->shape );

	return true;

}

bool ppc::apply_entry ( instruction& out, uint32_t code, const entry* item ) {

	if ( !item )
		return false;

	bool record = ( code & 1 ) != 0;

	if ( item->flags & rc_set ) {

		if ( !record )
			return false;

	} else if ( record && !( item->flags & ( rc_allowed | low_free ) ) )
		return false;

	if ( !apply_fields ( out, code, item ) )
		return false;

	if ( record && ( item->flags & rc_allowed ) )
		append_name ( out, "." );

	return true;

}

bool ppc::decode ( const uint8_t* bytes, size_t size, uint64_t address, instruction& out, variant mode ) {

	out = instruction ( );
	out.address = address;
	out.wide = mode.wide;

	if ( !bytes || size < 4 )
		return false;

	uint32_t code = read_word ( bytes, mode.big );

	out.code = code;

	if ( ( code >> 26 ) == 1 ) {

		if ( size >= 8 && prefixed ( code, read_word ( bytes + 4, mode.big ), out ) )
			return true;

		out = instruction ( );
		out.address = address;
		out.code = code;
		out.wide = mode.wide;

		return false;

	}

	if ( !primary ( code, out ) ) {

		out = instruction ( );
		out.address = address;
		out.code = code;
		out.wide = mode.wide;

		if ( match_forms ( code, out ) )
			return true;

		out = instruction ( );
		out.address = address;
		out.code = code;
		out.wide = mode.wide;

		return false;

	}

	return true;

}

bool ppc::primary ( uint32_t code, instruction& out ) {

	uint32_t opcode = bits ( code, 26, 6 );

	switch ( opcode ) {

		case 2:
		case 3:
			return trap ( code, out );

		case 4:
			return vector ( code, out );

		case 7:
		case 8:
		case 10:
		case 11:
		case 12:
		case 13:
		case 14:
		case 15:
		case 24:
		case 25:
		case 26:
		case 27:
		case 28:
		case 29:
			return immediate ( code, out );

		case 16:
		case 18:
			return branch ( code, out );

		case 17:
			return system_call ( code, out );

		case 19:
			return condition_register ( code, out );

		case 20:
		case 21:
		case 23:
			return rotate ( code, out );

		case 30:
			return rotate_double ( code, out );

		case 31:
			return fixed ( code, out );

		case 59:
		case 63:
			return floating ( code, out );

		case 60:
			return vsx ( code, out );

		default:
			return opcode >= 32 && memory ( code, out );

	}

}

bool ppc::immediate ( uint32_t code, instruction& out ) {

	uint32_t opcode = bits ( code, 26, 6 );
	uint32_t rt = bits ( code, 21, 5 );
	uint32_t ra = bits ( code, 16, 5 );
	int64_t value = sign_extend ( code & 0xFFFF, 16 );

	switch ( opcode ) {

		case 7:
			set_name ( out, "mulli" );
			add_shape ( out, code, "dae" );
			return true;

		case 8:
			set_name ( out, "subfic" );
			add_shape ( out, code, "dae" );
			return true;

		case 10:
		case 11: {

			if ( bits ( code, 22, 1 ) )
				return false;

			bool doubleword = bits ( code, 21, 1 ) != 0;
			uint32_t field = bits ( code, 23, 3 );

			set_name ( out, opcode == 10 ? ( doubleword ? "cmpldi" : "cmplwi" ) : ( doubleword ? "cmpdi" : "cmpwi" ) );

			if ( field )
				add_crf ( out, field );

			add_reg ( out, ra );
			add_imm ( out, opcode == 10 ? static_cast < int64_t > ( code & 0xFFFF ) : value );

			return true;

		}

		case 12:
			set_name ( out, "addic" );
			add_shape ( out, code, "dae" );
			return true;

		case 13:
			set_name ( out, "addic." );
			add_shape ( out, code, "dae" );
			return true;

		case 14:

			if ( !ra ) {

				set_name ( out, "li" );
				add_reg ( out, rt );
				add_imm ( out, value );

			} else if ( value < 0 ) {

				set_name ( out, "subi" );
				add_reg ( out, rt );
				add_reg ( out, ra );
				add_imm ( out, -value );

			} else {

				set_name ( out, "addi" );
				add_shape ( out, code, "dae" );

			}

			return true;

		case 15:

			if ( !ra ) {

				set_name ( out, "lis" );
				add_reg ( out, rt );
				add_imm ( out, value );

			} else {

				set_name ( out, "addis" );
				add_shape ( out, code, "dae" );

			}

			return true;

		case 24:
		case 26:

			if ( !rt && !ra && !( code & 0xFFFF ) ) {

				set_name ( out, opcode == 24 ? "nop" : "xnop" );

				return true;

			}

			set_name ( out, opcode == 24 ? "ori" : "xori" );
			add_shape ( out, code, "adE" );

			return true;

		case 25:
			set_name ( out, "oris" );
			add_shape ( out, code, "adE" );
			return true;

		case 27:
			set_name ( out, "xoris" );
			add_shape ( out, code, "adE" );
			return true;

		case 28:
			set_name ( out, "andi." );
			add_shape ( out, code, "adE" );
			return true;

		case 29:
			set_name ( out, "andis." );
			add_shape ( out, code, "adE" );
			return true;

		default:
			return false;

	}

}

bool ppc::trap ( uint32_t code, instruction& out ) {

	uint32_t to = bits ( code, 21, 5 );

	set_name ( out, bits ( code, 26, 6 ) == 2 ? "td" : "tw" );

	if ( trap_names [ to ] ) {

		append_name ( out, trap_names [ to ] );
		append_name ( out, "i" );
		add_shape ( out, code, "ae" );

	} else {

		append_name ( out, "i" );
		add_shape ( out, code, "tae" );

	}

	if ( to == 31 )
		out.control = flow::STOP;

	return true;

}

bool ppc::system_call ( uint32_t code, instruction& out ) {

	uint32_t level = bits ( code, 5, 7 );

	if ( code & 0x03FFF01Cu )
		return false;

	if ( ( code & 3 ) == 2 )
		set_name ( out, "sc" );
	else if ( ( code & 3 ) == 1 )
		set_name ( out, "scv" );
	else
		return false;

	if ( level || ( code & 3 ) == 1 )
		add_imm ( out, level );

	return true;

}

bool ppc::condition_name ( instruction& out, uint32_t code, const char* tail, bool counter ) {

	uint32_t bo = bits ( code, 21, 5 );
	uint32_t bi = bits ( code, 16, 5 );
	bool decrement = ( bo & 4 ) == 0;
	bool tested = ( bo & 16 ) == 0;
	uint32_t hint = 0;

	if ( decrement && !counter )
		return false;

	out.conditional = decrement || tested;
	set_name ( out, "b" );

	if ( decrement )
		append_name ( out, ( bo & 2 ) ? "dz" : "dnz" );

	if ( tested && decrement )
		append_name ( out, ( bo & 8 ) ? "t" : "f" );
	else if ( tested )
		append_name ( out, condition_names [ ( bi & 3 ) + ( ( bo & 8 ) ? 0 : 4 ) ] );

	append_name ( out, tail );

	if ( tested && !decrement )
		hint = bo & 3;
	else if ( decrement && !tested )
		hint = ( ( bo >> 2 ) & 2 ) | ( bo & 1 );

	if ( hint == 2 )
		append_name ( out, "-" );
	else if ( hint == 3 )
		append_name ( out, "+" );

	if ( tested && decrement )
		add_crb ( out, bi );
	else if ( tested && ( bi >> 2 ) )
		add_crf ( out, bi >> 2 );

	return true;

}

bool ppc::branch ( uint32_t code, instruction& out ) {

	bool absolute = bits ( code, 1, 1 ) != 0;
	bool link = ( code & 1 ) != 0;

	if ( bits ( code, 26, 6 ) == 18 ) {

		int64_t offset = sign_extend ( code & 0x03FFFFFC, 26 );
		uint64_t target = absolute ? static_cast < uint64_t > ( offset ) : out.address + static_cast < uint64_t > ( offset );

		set_name ( out, "b" );

		if ( link )
			append_name ( out, "l" );

		if ( absolute )
			append_name ( out, "a" );

		add_label ( out, target );
		out.control = link ? flow::CALL : flow::JUMP;

		return true;

	}

	int64_t offset = sign_extend ( code & 0xFFFC, 16 );
	uint64_t target = absolute ? static_cast < uint64_t > ( offset ) : out.address + static_cast < uint64_t > ( offset );
	uint32_t bo = bits ( code, 21, 5 );
	const char* tail = link ? ( absolute ? "la" : "l" ) : ( absolute ? "a" : "" );

	if ( ( bo & 0x14 ) == 0x14 ) {

		set_name ( out, "bc" );
		append_name ( out, tail );
		add_imm ( out, bo );
		add_crb ( out, bits ( code, 16, 5 ) );

	} else
		condition_name ( out, code, tail, true );

	add_label ( out, target );
	out.control = link ? flow::CALL : ( out.conditional ? flow::BRANCH : flow::JUMP );

	return true;

}

bool ppc::condition_register ( uint32_t code, instruction& out ) {

	uint32_t xo = bits ( code, 1, 10 );

	if ( bits ( code, 1, 5 ) == 2 ) {

		int64_t value = sign_extend ( ( bits ( code, 6, 10 ) << 6 ) | ( bits ( code, 16, 5 ) << 1 ) | ( code & 1 ), 16 );

		set_name ( out, value ? "addpcis" : "lnia" );
		add_reg ( out, bits ( code, 21, 5 ) );

		if ( value )
			add_imm ( out, value );

		return true;

	}

	switch ( xo ) {

		case 0:

			if ( ( code & 0x0063F801u ) )
				return false;

			set_name ( out, "mcrf" );
			add_shape ( out, code, "kl" );

			return true;

		case 16:
		case 528:
		case 560: {

			if ( bits ( code, 13, 3 ) )
				return false;

			bool link = ( code & 1 ) != 0;
			const char* tail = xo == 16 ? ( link ? "lrl" : "lr" ) : ( xo == 528 ? ( link ? "ctrl" : "ctr" ) : ( link ? "tarl" : "tar" ) );

			if ( !condition_name ( out, code, tail, xo != 528 ) )
				return false;

			out.control = link ? flow::CALL : ( xo == 16 ? flow::RETURN : flow::JUMP );

			return true;

		}

		case 33:
		case 129:
		case 193:
		case 225:
		case 257:
		case 289:
		case 417:
		case 449: {

			if ( code & 1 )
				return false;

			uint32_t bt = bits ( code, 21, 5 );
			uint32_t ba = bits ( code, 16, 5 );
			uint32_t bb = bits ( code, 11, 5 );

			if ( ( xo == 193 || xo == 289 ) && bt == ba && ba == bb ) {

				set_name ( out, xo == 193 ? "crclr" : "crset" );
				add_crb ( out, bt );

				return true;

			}

			if ( ( xo == 449 || xo == 33 ) && ba == bb ) {

				set_name ( out, xo == 449 ? "crmove" : "crnot" );
				add_crb ( out, bt );
				add_crb ( out, ba );

				return true;

			}

			set_name ( out, xo == 33 ? "crnor" : ( xo == 129 ? "crandc" : ( xo == 193 ? "crxor" : ( xo == 225 ? "crnand" : ( xo == 257 ? "crand" : ( xo == 289 ? "creqv" : ( xo == 417 ? "crorc" : "cror" ) ) ) ) ) ) );
			add_shape ( out, code, "BCD" );

			return true;

		}

		case 150:
		case 18:
		case 50:
		case 274:

			if ( code & 0x03FFF801u )
				return false;

			set_name ( out, xo == 150 ? "isync" : ( xo == 18 ? "rfid" : ( xo == 50 ? "rfi" : "hrfid" ) ) );

			if ( xo != 150 )
				out.control = flow::RETURN;

			return true;

		default:
			return false;

	}

}

bool ppc::rotate ( uint32_t code, instruction& out ) {

	uint32_t opcode = bits ( code, 26, 6 );
	uint32_t rs = bits ( code, 21, 5 );
	uint32_t ra = bits ( code, 16, 5 );
	uint32_t sh = bits ( code, 11, 5 );
	uint32_t mb = bits ( code, 6, 5 );
	uint32_t me = bits ( code, 1, 5 );
	const char* dot = ( code & 1 ) ? "." : "";
	int64_t first = -1;
	int64_t second = -1;

	if ( opcode == 20 ) {

		set_name ( out, "rlwimi" );
		append_name ( out, dot );
		add_reg ( out, ra );
		add_reg ( out, rs );
		add_imm ( out, sh );
		add_imm ( out, mb );
		add_imm ( out, me );

		return true;

	}

	if ( opcode == 23 ) {

		if ( !mb && me == 31 ) {

			set_name ( out, "rotlw" );
			append_name ( out, dot );
			add_shape ( out, code, "adb" );

			return true;

		}

		set_name ( out, "rlwnm" );
		append_name ( out, dot );
		add_shape ( out, code, "adb" );
		add_imm ( out, mb );
		add_imm ( out, me );

		return true;

	}

	if ( !mb && me == 31 ) {

		set_name ( out, "rotlwi" );
		first = sh;

	} else if ( !sh && me == 31 ) {

		set_name ( out, "clrlwi" );
		first = mb;

	} else if ( !mb && me == 31 - sh ) {

		set_name ( out, "slwi" );
		first = sh;

	} else if ( me == 31 && sh == 32 - mb ) {

		set_name ( out, "srwi" );
		first = mb;

	} else if ( !sh && !mb ) {

		set_name ( out, "clrrwi" );
		first = 31 - me;

	} else if ( !mb ) {

		set_name ( out, "extlwi" );
		first = me + 1;
		second = sh;

	} else if ( me == 31 && sh + mb > 32 ) {

		set_name ( out, "extrwi" );
		first = 32 - mb;
		second = sh + mb - 32;

	} else if ( me == 31 - sh && mb + sh < 32 ) {

		set_name ( out, "clrlslwi" );
		first = mb + sh;
		second = sh;

	} else {

		set_name ( out, "rlwinm" );
		append_name ( out, dot );
		add_reg ( out, ra );
		add_reg ( out, rs );
		add_imm ( out, sh );
		add_imm ( out, mb );
		add_imm ( out, me );

		return true;

	}

	append_name ( out, dot );
	add_reg ( out, ra );
	add_reg ( out, rs );
	add_imm ( out, first );

	if ( second >= 0 )
		add_imm ( out, second );

	return true;

}

bool ppc::rotate_double ( uint32_t code, instruction& out ) {

	uint32_t rs = bits ( code, 21, 5 );
	uint32_t ra = bits ( code, 16, 5 );
	uint32_t sh = bits ( code, 11, 5 ) | ( bits ( code, 1, 1 ) << 5 );
	uint32_t raw = bits ( code, 5, 6 );
	uint32_t mask = ( ( raw & 1 ) << 5 ) | ( raw >> 1 );
	const char* dot = ( code & 1 ) ? "." : "";
	int64_t first = -1;
	int64_t second = -1;

	switch ( bits ( code, 2, 3 ) ) {

		case 0:

			if ( !mask ) {

				set_name ( out, "rotldi" );
				first = sh;

			} else if ( !sh ) {

				set_name ( out, "clrldi" );
				first = mask;

			} else if ( sh + mask == 64 ) {

				set_name ( out, "srdi" );
				first = mask;

			} else if ( sh + mask > 64 ) {

				set_name ( out, "extrdi" );
				first = 64 - mask;
				second = sh + mask - 64;

			} else {

				set_name ( out, "rldicl" );
				first = sh;
				second = mask;

			}

			break;

		case 1:

			if ( mask == 63 - sh ) {

				set_name ( out, "sldi" );
				first = sh;

			} else if ( !sh ) {

				set_name ( out, "clrrdi" );
				first = 63 - mask;

			} else {

				set_name ( out, "extldi" );
				first = mask + 1;
				second = sh;

			}

			break;

		case 2:
			set_name ( out, "rldic" );
			first = sh;
			second = mask;
			break;

		case 3:
			set_name ( out, "rldimi" );
			first = sh;
			second = mask;
			break;

		case 4: {

			uint32_t form = bits ( code, 1, 4 );

			if ( form != 8 && form != 9 )
				return false;

			if ( form == 8 && !mask ) {

				set_name ( out, "rotld" );
				append_name ( out, dot );
				add_shape ( out, code, "adb" );

				return true;

			}

			set_name ( out, form == 8 ? "rldcl" : "rldcr" );
			append_name ( out, dot );
			add_shape ( out, code, "adb" );
			add_imm ( out, mask );

			return true;

		}

		default:
			return false;

	}

	append_name ( out, dot );
	add_reg ( out, ra );
	add_reg ( out, rs );
	add_imm ( out, first );

	if ( second >= 0 )
		add_imm ( out, second );

	return true;

}

const char* ppc::spr_name ( uint32_t number ) {

	switch ( number ) {

		case 1:
			return "xer";

		case 3:
			return "dscr";

		case 8:
			return "lr";

		case 9:
			return "ctr";

		case 13:
			return "amr";

		case 256:
			return "vrsave";

		case 268:
			return "tb";

		case 269:
			return "tbu";

		case 815:
			return "tar";

		default:
			return nullptr;

	}

}

bool ppc::move_special ( uint32_t code, instruction& out ) {

	uint32_t xo = bits ( code, 1, 10 );
	uint32_t number = bits ( code, 16, 5 ) | ( bits ( code, 11, 5 ) << 5 );
	uint32_t reg = bits ( code, 21, 5 );

	if ( code & 1 )
		return false;

	if ( xo == 371 ) {

		set_name ( out, number == 269 ? "mftbu" : "mftb" );
		add_reg ( out, reg );

		if ( number != 268 && number != 269 )
			add_imm ( out, number );

		return true;

	}

	const char* name = spr_name ( number );

	if ( xo == 339 ) {

		if ( name ) {

			set_name ( out, "mf" );
			append_name ( out, name );
			add_reg ( out, reg );

		} else {

			set_name ( out, "mfspr" );
			add_reg ( out, reg );
			add_imm ( out, number );

		}

		return true;

	}

	if ( name && number != 268 && number != 269 ) {

		set_name ( out, "mt" );
		append_name ( out, name );
		add_reg ( out, reg );

	} else {

		set_name ( out, "mtspr" );
		add_imm ( out, number );
		add_reg ( out, reg );

	}

	return true;

}

bool ppc::fixed_special ( uint32_t code, instruction& out, bool& handled ) {

	uint32_t xo = bits ( code, 1, 10 );
	uint32_t rt = bits ( code, 21, 5 );
	uint32_t ra = bits ( code, 16, 5 );
	uint32_t rb = bits ( code, 11, 5 );
	bool record = ( code & 1 ) != 0;

	handled = true;

	switch ( xo ) {

		case 0:
		case 32: {

			if ( record || bits ( code, 22, 1 ) )
				return false;

			bool doubleword = bits ( code, 21, 1 ) != 0;
			uint32_t field = bits ( code, 23, 3 );

			set_name ( out, xo == 32 ? ( doubleword ? "cmpld" : "cmplw" ) : ( doubleword ? "cmpd" : "cmpw" ) );

			if ( field )
				add_crf ( out, field );

			add_reg ( out, ra );
			add_reg ( out, rb );

			return true;

		}

		case 4:
		case 68:

			if ( record )
				return false;

			if ( xo == 4 && rt == 31 && !ra && !rb ) {

				set_name ( out, "trap" );
				out.control = flow::STOP;

				return true;

			}

			set_name ( out, xo == 4 ? "tw" : "td" );

			if ( trap_names [ rt ] ) {

				append_name ( out, trap_names [ rt ] );
				add_shape ( out, code, "ab" );

			} else
				add_shape ( out, code, "tab" );

			if ( rt == 31 )
				out.control = flow::STOP;

			return true;

		case 19:

			if ( record || bits ( code, 11, 1 ) )
				return false;

			if ( bits ( code, 20, 1 ) ) {

				set_name ( out, "mfocrf" );
				add_reg ( out, rt );
				add_imm ( out, bits ( code, 12, 8 ) );

				return true;

			}

			if ( bits ( code, 12, 8 ) )
				return false;

			set_name ( out, "mfcr" );
			add_reg ( out, rt );

			return true;

		case 144: {

			if ( record || bits ( code, 11, 1 ) )
				return false;

			uint32_t mask = bits ( code, 12, 8 );

			if ( bits ( code, 20, 1 ) )
				set_name ( out, "mtocrf" );
			else if ( mask == 0xFF ) {

				set_name ( out, "mtcr" );
				add_reg ( out, rt );

				return true;

			} else
				set_name ( out, "mtcrf" );

			add_imm ( out, mask );
			add_reg ( out, rt );

			return true;

		}

		case 339:
		case 467:
		case 371:
			return move_special ( code, out );

		case 598: {

			if ( record || bits ( code, 23, 3 ) || bits ( code, 11, 10 ) )
				return false;

			uint32_t level = bits ( code, 21, 2 );

			if ( level == 3 )
				return false;

			set_name ( out, level == 0 ? "sync" : ( level == 1 ? "lwsync" : "ptesync" ) );

			return true;

		}

		case 854:

			if ( code & 0x03FFF801u )
				return false;

			set_name ( out, "eieio" );

			return true;

		case 444:
		case 124:

			if ( rt == rb ) {

				set_name ( out, xo == 444 ? "mr" : "not" );

				if ( record )
					append_name ( out, "." );

				add_shape ( out, code, "ad" );

				return true;

			}

			set_name ( out, xo == 444 ? "or" : "nor" );

			if ( record )
				append_name ( out, "." );

			add_shape ( out, code, "adb" );

			return true;

		case 20:
		case 52:
		case 84:
		case 116:
		case 276:
			set_name ( out, xo == 20 ? "lwarx" : ( xo == 52 ? "lbarx" : ( xo == 84 ? "ldarx" : ( xo == 116 ? "lharx" : "lqarx" ) ) ) );
			add_shape ( out, code, "dzb" );

			if ( record )
				add_imm ( out, 1 );

			return true;

		case 86:

			if ( record || bits ( code, 23, 3 ) )
				return false;

			set_name ( out, "dcbf" );
			add_shape ( out, code, "zb" );

			if ( bits ( code, 21, 2 ) )
				add_imm ( out, bits ( code, 21, 2 ) );

			return true;

		case 246:
		case 278:

			if ( record )
				return false;

			set_name ( out, xo == 278 ? "dcbt" : "dcbtst" );
			add_shape ( out, code, "zb" );

			if ( rt )
				add_imm ( out, rt );

			return true;

		case 83:

			if ( record || ra || rb )
				return false;

			set_name ( out, "mfmsr" );
			add_reg ( out, rt );

			return true;

		case 146:
		case 178:

			if ( record || bits ( code, 17, 4 ) || rb )
				return false;

			set_name ( out, xo == 146 ? "mtmsr" : "mtmsrd" );
			add_reg ( out, rt );

			if ( bits ( code, 16, 1 ) )
				add_imm ( out, 1 );

			return true;

		case 755:

			if ( record || bits ( code, 18, 3 ) || rb )
				return false;

			set_name ( out, "darn" );
			add_reg ( out, rt );
			add_imm ( out, bits ( code, 16, 2 ) );

			return true;

		case 128:

			if ( record || bits ( code, 16, 2 ) || rb )
				return false;

			set_name ( out, "setb" );
			add_shape ( out, code, "dl" );

			return true;

		case 576:

			if ( record || bits ( code, 11, 12 ) )
				return false;

			set_name ( out, "mcrxrx" );
			add_shape ( out, code, "k" );

			return true;

		case 192:
		case 224:

			if ( record || bits ( code, 22, 1 ) || ( xo == 224 && bits ( code, 21, 1 ) ) )
				return false;

			set_name ( out, xo == 192 ? "cmprb" : "cmpeqb" );
			add_shape ( out, code, "k" );

			if ( xo == 192 )
				add_imm ( out, bits ( code, 21, 1 ) );

			add_shape ( out, code, "ab" );

			return true;

		default:
			handled = false;
			return false;

	}

}

bool ppc::fixed ( uint32_t code, instruction& out ) {

	if ( bits ( code, 1, 5 ) == 15 ) {

		if ( code & 1 )
			return false;

		set_name ( out, "isel" );
		add_shape ( out, code, "dzb" );
		add_crb ( out, bits ( code, 6, 5 ) );

		return true;

	}

	uint32_t shift_form = bits ( code, 2, 9 );

	if ( shift_form == 413 || shift_form == 445 ) {

		set_name ( out, shift_form == 413 ? "sradi" : "extswsli" );

		if ( code & 1 )
			append_name ( out, "." );

		add_shape ( out, code, "ad" );
		add_imm ( out, bits ( code, 11, 5 ) | ( bits ( code, 1, 1 ) << 5 ) );

		return true;

	}

	const entry* item = find ( arithmetic_entries, arithmetic_count, bits ( code, 1, 9 ) );
	bool overflow = bits ( code, 10, 1 ) != 0;

	if ( item && ( !overflow || ( item->flags & oe_allowed ) ) ) {

		if ( ( item->flags & zero_b ) && bits ( code, 11, 5 ) )
			return false;

		set_name ( out, item->name );

		if ( overflow )
			append_name ( out, "o" );

		if ( code & 1 )
			append_name ( out, "." );

		add_shape ( out, code, item->shape );

		return true;

	}

	bool handled = false;
	bool ok = fixed_special ( code, out, handled );

	if ( handled )
		return ok;

	ok = vector_memory ( code, out, handled );

	if ( handled )
		return ok;

	return apply_entry ( out, code, find ( fixed_entries, fixed_count, bits ( code, 1, 10 ) ) );

}

bool ppc::memory ( uint32_t code, instruction& out ) {

	uint32_t opcode = bits ( code, 26, 6 );
	uint32_t rt = bits ( code, 21, 5 );
	uint32_t ra = bits ( code, 16, 5 );

	if ( opcode >= 32 && opcode <= 55 ) {

		uint32_t index = opcode - 32;
		bool update = ( index & 1 ) && index != 15;
		bool load = index < 16 && ( index < 4 || ( index >= 8 && index <= 11 ) || index == 14 );

		if ( update && ( !ra || ( load && ra == rt ) ) )
			return false;

		if ( index == 14 && ra && ra >= rt )
			return false;

		set_name ( out, storage_names [ index ] );
		add_shape ( out, code, index >= 16 ? "fM" : "dM" );

		return true;

	}

	uint32_t form = code & 3;

	switch ( opcode ) {

		case 56:

			if ( ( code & 0xF ) || ( rt & 1 ) || ra == rt )
				return false;

			set_name ( out, "lq" );
			add_shape ( out, code, "dV" );

			return true;

		case 57:

			if ( form == 1 || ( form == 0 && ( rt & 1 ) ) )
				return false;

			set_name ( out, form == 0 ? "lfdp" : ( form == 2 ? "lxsd" : "lxssp" ) );
			add_shape ( out, code, form == 0 ? "fQ" : "vQ" );

			return true;

		case 58:

			if ( form == 3 || ( form == 1 && ( !ra || ra == rt ) ) )
				return false;

			set_name ( out, form == 0 ? "ld" : ( form == 1 ? "ldu" : "lwa" ) );
			add_shape ( out, code, "dQ" );

			return true;

		case 61:

			if ( form == 1 ) {

				set_name ( out, bits ( code, 2, 1 ) ? "stxv" : "lxv" );
				add_shape ( out, code, "PV" );

				return true;

			}

			if ( form == 0 && ( rt & 1 ) )
				return false;

			set_name ( out, form == 0 ? "stfdp" : ( form == 2 ? "stxsd" : "stxssp" ) );
			add_shape ( out, code, form == 0 ? "fQ" : "vQ" );

			return true;

		case 62:

			if ( form == 3 || ( form == 1 && !ra ) || ( form == 2 && ( rt & 1 ) ) )
				return false;

			set_name ( out, form == 0 ? "std" : ( form == 1 ? "stdu" : "stq" ) );
			add_shape ( out, code, "dQ" );

			return true;

		default:
			return false;

	}

}

bool ppc::floating ( uint32_t code, instruction& out ) {

	bool single = bits ( code, 26, 6 ) == 59;
	uint32_t low = bits ( code, 1, 5 );

	if ( low & 16 )
		return apply_entry ( out, code, find ( single ? single_entries : double_entries, single ? single_count : double_count, low ) );

	if ( single ) {

		uint32_t xo = bits ( code, 1, 10 );

		return ( xo == 846 || xo == 974 ) && apply_entry ( out, code, find ( single_entries, single_count, xo ) );

	}

	return floating_extended ( code, out );

}

bool ppc::floating_extended ( uint32_t code, instruction& out ) {

	uint32_t xo = bits ( code, 1, 10 );
	bool record = ( code & 1 ) != 0;

	if ( xo == 134 ) {

		if ( bits ( code, 17, 6 ) || bits ( code, 11, 1 ) )
			return false;

		set_name ( out, record ? "mtfsfi." : "mtfsfi" );
		add_imm ( out, bits ( code, 23, 3 ) );
		add_imm ( out, bits ( code, 12, 4 ) );

		if ( bits ( code, 16, 1 ) )
			add_imm ( out, 1 );

		return true;

	}

	if ( xo == 711 ) {

		set_name ( out, record ? "mtfsf." : "mtfsf" );
		add_imm ( out, bits ( code, 17, 8 ) );
		add_shape ( out, code, "h" );

		if ( bits ( code, 25, 1 ) || bits ( code, 16, 1 ) ) {

			add_imm ( out, bits ( code, 25, 1 ) );
			add_imm ( out, bits ( code, 16, 1 ) );

		}

		return true;

	}

	if ( xo == 0 || xo == 32 || xo == 64 || xo == 128 || xo == 160 ) {

		if ( bits ( code, 21, 2 ) )
			return false;

		if ( xo == 64 && bits ( code, 16, 2 ) )
			return false;

	}

	return apply_entry ( out, code, find ( extended_entries, extended_count, xo ) );

}
