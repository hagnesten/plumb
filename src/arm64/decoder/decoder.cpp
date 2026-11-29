#include "arm64/decoder/decoder.h"

const char* const arm64::conditions [ 16 ] = { "eq", "ne", "hs", "lo", "mi", "pl", "vs", "vc", "hi", "ls", "ge", "lt", "gt", "le", "al", "nv" };

const arm64::system_alias arm64::system_aliases [ ] = {
	{ 0x0388, "ic", "ialluis", false },
	{ 0x03A8, "ic", "iallu", false },
	{ 0x1BA9, "ic", "ivau", true },
	{ 0x1BA1, "dc", "zva", true },
	{ 0x03B1, "dc", "ivac", true },
	{ 0x03B2, "dc", "isw", true },
	{ 0x03D2, "dc", "csw", true },
	{ 0x03F2, "dc", "cisw", true },
	{ 0x1BD1, "dc", "cvac", true },
	{ 0x1BD9, "dc", "cvau", true },
	{ 0x1BE1, "dc", "cvap", true },
	{ 0x1BE9, "dc", "cvadp", true },
	{ 0x1BF1, "dc", "civac", true },
	{ 0x03C0, "at", "s1e1r", true },
	{ 0x03C1, "at", "s1e1w", true },
	{ 0x03C2, "at", "s1e0r", true },
	{ 0x03C3, "at", "s1e0w", true },
	{ 0x0418, "tlbi", "vmalle1is", false },
	{ 0x0419, "tlbi", "vae1is", true },
	{ 0x041A, "tlbi", "aside1is", true },
	{ 0x041B, "tlbi", "vaae1is", true },
	{ 0x041D, "tlbi", "vale1is", true },
	{ 0x041F, "tlbi", "vaale1is", true },
	{ 0x0438, "tlbi", "vmalle1", false },
	{ 0x0439, "tlbi", "vae1", true },
	{ 0x043A, "tlbi", "aside1", true },
	{ 0x043B, "tlbi", "vaae1", true },
	{ 0x043D, "tlbi", "vale1", true },
	{ 0x043F, "tlbi", "vaale1", true },
	{ 0x2418, "tlbi", "alle2is", false },
	{ 0x2438, "tlbi", "alle2", false },
	{ 0x241C, "tlbi", "alle1is", false },
	{ 0x243C, "tlbi", "alle1", false },
	{ 0x241E, "tlbi", "vmalls12e1is", false },
	{ 0x243E, "tlbi", "vmalls12e1", false },
	{ 0x3418, "tlbi", "alle3is", false },
	{ 0x3438, "tlbi", "alle3", false },
};

const int32_t arm64::system_alias_count = sizeof ( system_aliases ) / sizeof ( system_aliases [ 0 ] );

uint32_t arm64::bits ( uint32_t code, int32_t low, int32_t width ) {

	return ( code >> low ) & ( ( 1u << width ) - 1 );

}

int64_t arm64::sign_extend ( uint64_t value, int32_t width ) {

	int32_t shift = 64 - width;

	return static_cast < int64_t > ( value << shift ) >> shift;

}

void arm64::set_name ( instruction& out, const char* text ) {

	int32_t i = 0;

	for ( ; text [ i ] && i < 15; i++ )
		out.name [ i ] = text [ i ];

	out.name [ i ] = 0;

}

void arm64::append_name ( instruction& out, const char* text ) {

	int32_t i = 0;

	while ( out.name [ i ] )
		i++;

	for ( ; *text && i < 15; text++ )
		out.name [ i++ ] = *text;

	out.name [ i ] = 0;

}

arm64::operand& arm64::add ( instruction& out, kind type ) {

	operand& item = out.operands [ out.count < 5 ? out.count++ : 4 ];

	item = operand ( );
	item.type = type;

	return item;

}

arm64::operand& arm64::add_gpr ( instruction& out, bool wide, uint32_t number, bool stack ) {

	operand& item = add ( out, kind::REG );

	item.size = wide ? bank::X : bank::W;
	item.reg = static_cast < uint8_t > ( number & 31 );
	item.stack = stack;

	return item;

}

arm64::operand& arm64::add_fp ( instruction& out, bank size, uint32_t number ) {

	operand& item = add ( out, kind::REG );

	item.size = size;
	item.reg = static_cast < uint8_t > ( number & 31 );

	return item;

}

arm64::operand& arm64::add_vector ( instruction& out, uint32_t number, layout form ) {

	operand& item = add ( out, kind::VECTOR );

	item.size = bank::V;
	item.reg = static_cast < uint8_t > ( number & 31 );
	item.form = form;

	return item;

}

arm64::operand& arm64::add_element ( instruction& out, uint32_t number, bank size, uint32_t lane ) {

	operand& item = add ( out, kind::ELEMENT );

	item.size = size;
	item.reg = static_cast < uint8_t > ( number & 31 );
	item.lane = static_cast < uint8_t > ( lane );

	return item;

}

arm64::operand& arm64::add_list ( instruction& out, uint32_t number, uint32_t count, layout form ) {

	operand& item = add ( out, kind::LIST );

	item.reg = static_cast < uint8_t > ( number & 31 );
	item.count = static_cast < uint8_t > ( count );
	item.form = form;

	return item;

}

arm64::operand& arm64::add_imm ( instruction& out, int64_t value, bool plain ) {

	operand& item = add ( out, kind::IMM );

	item.value = value;
	item.plain = plain;

	return item;

}

arm64::operand& arm64::add_float ( instruction& out, int64_t imm8 ) {

	operand& item = add ( out, kind::FLOAT );

	item.value = imm8;

	return item;

}

arm64::operand& arm64::add_label ( instruction& out, uint64_t target ) {

	operand& item = add ( out, kind::LABEL );

	item.value = static_cast < int64_t > ( target );

	return item;

}

arm64::operand& arm64::add_cond ( instruction& out, uint32_t cond ) {

	operand& item = add ( out, kind::COND );

	item.value = cond & 15;

	return item;

}

arm64::operand& arm64::add_text ( instruction& out, const char* text ) {

	operand& item = add ( out, kind::NAME );

	item.text = text;

	return item;

}

arm64::operand& arm64::add_memory ( instruction& out, uint32_t base, int64_t offset, addressing mode ) {

	operand& item = add ( out, kind::MEM );

	item.size = bank::X;
	item.reg = static_cast < uint8_t > ( base & 31 );
	item.stack = true;
	item.value = offset;
	item.mode = mode;

	return item;

}

void arm64::shift_last ( instruction& out, shift modifier, uint32_t amount ) {

	if ( !out.count )
		return;

	operand& item = out.operands [ out.count - 1 ];

	item.modifier = modifier;
	item.amount = static_cast < uint8_t > ( amount );
	item.explicit_amount = amount != 0;

}

arm64::layout arm64::vector_layout ( uint32_t size, uint32_t q ) {

	static const layout forms [ 8 ] = { layout::B8, layout::B16, layout::H4, layout::H8, layout::S2, layout::S4, layout::D1, layout::D2 };

	return forms [ ( ( size & 3 ) << 1 ) | ( q & 1 ) ];

}

arm64::bank arm64::scalar_bank ( uint32_t size ) {

	static const bank banks [ 5 ] = { bank::B, bank::H, bank::S, bank::D, bank::Q };

	return size < 5 ? banks [ size ] : bank::NONE;

}

arm64::bank arm64::float_bank ( uint32_t type ) {

	switch ( type ) {

		case 0:
			return bank::S;

		case 1:
			return bank::D;

		case 3:
			return bank::H;

		default:
			return bank::NONE;

	}

}

bool arm64::decode_bitmask ( uint32_t n, uint32_t imms, uint32_t immr, bool wide, uint64_t& out ) {

	uint32_t combined = ( n << 6 ) | ( ~imms & 0x3F );
	int32_t length = -1;

	for ( int32_t i = 6; i >= 0; i-- ) {

		if ( combined & ( 1u << i ) ) {

			length = i;

			break;

		}

	}

	if ( length < 1 || ( !wide && length > 5 ) )
		return false;

	uint32_t levels = ( 1u << length ) - 1;

	if ( ( imms & levels ) == levels )
		return false;

	uint32_t s = imms & levels;
	uint32_t r = immr & levels;
	uint32_t size = 1u << length;
	uint64_t mask = size == 64 ? ~0ull : ( 1ull << size ) - 1;
	uint64_t element = ( 1ull << ( s + 1 ) ) - 1;

	if ( r )
		element = ( ( element >> r ) | ( element << ( size - r ) ) ) & mask;

	uint64_t value = 0;

	for ( uint32_t i = 0; i < 64; i += size )
		value |= element << i;

	out = wide ? value : ( value & 0xFFFFFFFFull );

	return true;

}

bool arm64::move_wide_preferred ( bool wide, uint32_t n, uint32_t imms, uint32_t immr ) {

	uint32_t width = wide ? 64 : 32;

	if ( wide && n != 1 )
		return false;

	if ( !wide && ( n != 0 || ( imms & 0x20 ) ) )
		return false;

	if ( imms < 16 )
		return ( ( 16 - ( immr & 15 ) ) & 15 ) <= 15 - imms;

	if ( imms >= width - 15 )
		return ( immr & 15 ) <= imms - ( width - 15 );

	return false;

}

bool arm64::bfx_preferred ( bool wide, bool unsigned_form, uint32_t imms, uint32_t immr ) {

	if ( imms < immr )
		return false;

	if ( imms == ( wide ? 63u : 31u ) )
		return false;

	if ( immr == 0 ) {

		if ( !wide && ( imms == 7 || imms == 15 ) )
			return false;

		if ( wide && !unsigned_form && ( imms == 7 || imms == 15 || imms == 31 ) )
			return false;

	}

	return true;

}

bool arm64::decode ( const uint8_t* bytes, size_t size, uint64_t address, instruction& out ) {

	out = instruction ( );
	out.address = address;
	out.length = 4;

	if ( !bytes || size < 4 )
		return false;

	uint32_t code = static_cast < uint32_t > ( bytes [ 0 ] ) | ( static_cast < uint32_t > ( bytes [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( bytes [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ 3 ] ) << 24 );
	bool ok = false;

	out.code = code;

	if ( ( code >> 16 ) == 0 ) {

		set_name ( out, "udf" );
		add_imm ( out, code & 0xFFFF, true );
		out.control = flow::STOP;

		return true;

	}

	switch ( bits ( code, 25, 4 ) ) {

		case 8:
		case 9:
			ok = data_immediate ( code, out );
			break;

		case 10:
		case 11:
			ok = branch_system ( code, out );
			break;

		case 4:
		case 6:
		case 12:
		case 14:
			ok = load_store ( code, out );
			break;

		case 5:
		case 13:
			ok = data_register ( code, out );
			break;

		case 7:
		case 15:
			ok = simd_fp ( code, out );
			break;

		default:
			break;

	}

	if ( !ok ) {

		out = instruction ( );
		out.address = address;
		out.code = code;
		out.length = 4;

		return false;

	}

	return true;

}

bool arm64::data_immediate ( uint32_t code, instruction& out ) {

	switch ( bits ( code, 23, 3 ) ) {

		case 0:
		case 1: {

			bool page = bits ( code, 31, 1 ) != 0;
			int64_t offset = sign_extend ( ( bits ( code, 5, 19 ) << 2 ) | bits ( code, 29, 2 ), 21 );
			uint64_t target = page ? ( out.address & ~0xFFFull ) + ( static_cast < uint64_t > ( offset ) << 12 ) : out.address + static_cast < uint64_t > ( offset );

			set_name ( out, page ? "adrp" : "adr" );
			add_gpr ( out, true, bits ( code, 0, 5 ) );
			add_label ( out, target );

			return true;

		}

		case 2:
			return add_sub_immediate ( code, out );

		case 3:
			return bits ( code, 22, 1 ) ? minimum_maximum ( code, out ) : tag_arithmetic ( code, out );

		case 4:
			return logical_immediate ( code, out );

		case 5:
			return move_wide ( code, out );

		case 6:
			return bitfield ( code, out );

		case 7:
			return extract ( code, out );

		default:
			return false;

	}

}

bool arm64::add_sub_immediate ( uint32_t code, instruction& out ) {

	bool wide = bits ( code, 31, 1 ) != 0;
	bool subtract = bits ( code, 30, 1 ) != 0;
	bool flags = bits ( code, 29, 1 ) != 0;
	uint32_t shifted = bits ( code, 22, 1 );
	uint32_t value = bits ( code, 10, 12 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );

	if ( flags && rd == 31 ) {

		set_name ( out, subtract ? "cmp" : "cmn" );
		add_gpr ( out, wide, rn, true );

	} else if ( !subtract && !flags && !shifted && !value && ( rd == 31 || rn == 31 ) ) {

		set_name ( out, "mov" );
		add_gpr ( out, wide, rd, true );
		add_gpr ( out, wide, rn, true );

		return true;

	} else {

		static const char* const names [ 4 ] = { "add", "adds", "sub", "subs" };

		set_name ( out, names [ ( subtract ? 2 : 0 ) + ( flags ? 1 : 0 ) ] );
		add_gpr ( out, wide, rd, !flags );
		add_gpr ( out, wide, rn, true );

	}

	add_imm ( out, value, true );

	if ( shifted )
		shift_last ( out, shift::LSL, 12 );

	return true;

}

bool arm64::tag_arithmetic ( uint32_t code, instruction& out ) {

	if ( !bits ( code, 31, 1 ) || bits ( code, 29, 1 ) )
		return false;

	set_name ( out, bits ( code, 30, 1 ) ? "subg" : "addg" );
	add_gpr ( out, true, bits ( code, 0, 5 ), true );
	add_gpr ( out, true, bits ( code, 5, 5 ), true );
	add_imm ( out, bits ( code, 16, 6 ) * 16, true );
	add_imm ( out, bits ( code, 10, 4 ), true );

	return true;

}

bool arm64::minimum_maximum ( uint32_t code, instruction& out ) {

	static const char* const names [ 4 ] = { "smax", "umax", "smin", "umin" };

	bool wide = bits ( code, 31, 1 ) != 0;
	uint32_t opc = bits ( code, 18, 4 );
	uint32_t value = bits ( code, 10, 8 );

	if ( bits ( code, 29, 2 ) || opc > 3 )
		return false;

	set_name ( out, names [ opc ] );
	add_gpr ( out, wide, bits ( code, 0, 5 ) );
	add_gpr ( out, wide, bits ( code, 5, 5 ) );

	if ( opc & 1 )
		add_imm ( out, value, true );
	else
		add_imm ( out, sign_extend ( value, 8 ), false );

	return true;

}

bool arm64::logical_immediate ( uint32_t code, instruction& out ) {

	bool wide = bits ( code, 31, 1 ) != 0;
	uint32_t opc = bits ( code, 29, 2 );
	uint32_t n = bits ( code, 22, 1 );
	uint32_t immr = bits ( code, 16, 6 );
	uint32_t imms = bits ( code, 10, 6 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );
	uint64_t value = 0;

	if ( !wide && n )
		return false;

	if ( !decode_bitmask ( n, imms, immr, wide, value ) )
		return false;

	if ( opc == 1 && rn == 31 && !move_wide_preferred ( wide, n, imms, immr ) ) {

		set_name ( out, "mov" );
		add_gpr ( out, wide, rd, true );
		add_imm ( out, wide ? static_cast < int64_t > ( value ) : static_cast < int64_t > ( static_cast < int32_t > ( value ) ), false );

		return true;

	} else if ( opc == 3 && rd == 31 ) {

		set_name ( out, "tst" );
		add_gpr ( out, wide, rn );

	} else {

		static const char* const names [ 4 ] = { "and", "orr", "eor", "ands" };

		set_name ( out, names [ opc ] );
		add_gpr ( out, wide, rd, opc != 3 );
		add_gpr ( out, wide, rn );

	}

	add_imm ( out, static_cast < int64_t > ( value ), true );

	return true;

}

bool arm64::move_wide ( uint32_t code, instruction& out ) {

	bool wide = bits ( code, 31, 1 ) != 0;
	uint32_t opc = bits ( code, 29, 2 );
	uint32_t hw = bits ( code, 21, 2 );
	uint64_t value = bits ( code, 5, 16 );
	uint32_t rd = bits ( code, 0, 5 );
	uint32_t amount = hw * 16;

	if ( opc == 1 || ( !wide && hw >= 2 ) )
		return false;

	if ( opc == 3 ) {

		set_name ( out, "movk" );
		add_gpr ( out, wide, rd );
		add_imm ( out, static_cast < int64_t > ( value ), true );
		shift_last ( out, shift::LSL, amount );

		return true;

	}

	bool alias = !( value == 0 && hw != 0 );
	uint64_t result = value << amount;

	if ( opc == 0 ) {

		result = ~result;

		if ( !wide ) {

			result &= 0xFFFFFFFFull;
			alias = alias && value != 0xFFFF;

		}

	}

	if ( alias ) {

		set_name ( out, "mov" );
		add_gpr ( out, wide, rd );
		add_imm ( out, wide ? static_cast < int64_t > ( result ) : static_cast < int64_t > ( static_cast < int32_t > ( result ) ), false );

		return true;

	}

	set_name ( out, opc == 0 ? "movn" : "movz" );
	add_gpr ( out, wide, rd );
	add_imm ( out, static_cast < int64_t > ( value ), true );
	shift_last ( out, shift::LSL, amount );

	return true;

}

bool arm64::bitfield ( uint32_t code, instruction& out ) {

	bool wide = bits ( code, 31, 1 ) != 0;
	uint32_t opc = bits ( code, 29, 2 );
	uint32_t n = bits ( code, 22, 1 );
	uint32_t immr = bits ( code, 16, 6 );
	uint32_t imms = bits ( code, 10, 6 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );
	uint32_t width = wide ? 64 : 32;

	if ( opc == 3 || n != ( wide ? 1u : 0u ) )
		return false;

	if ( !wide && ( ( immr | imms ) & 0x20 ) )
		return false;

	auto form = [ & ] ( const char* name, int64_t first, int64_t second, bool two ) {

		set_name ( out, name );
		add_gpr ( out, wide, rd );
		add_gpr ( out, wide, rn );
		add_imm ( out, first, true );

		if ( two )
			add_imm ( out, second, true );

	};

	auto extend = [ & ] ( const char* name ) {

		set_name ( out, name );
		add_gpr ( out, wide, rd );
		add_gpr ( out, false, rn );

	};

	if ( opc == 0 ) {

		if ( imms == width - 1 )
			form ( "asr", immr, 0, false );
		else if ( imms < immr )
			form ( "sbfiz", ( width - immr ) & ( width - 1 ), imms + 1, true );
		else if ( bfx_preferred ( wide, false, imms, immr ) )
			form ( "sbfx", immr, imms - immr + 1, true );
		else if ( immr == 0 && imms == 7 )
			extend ( "sxtb" );
		else if ( immr == 0 && imms == 15 )
			extend ( "sxth" );
		else if ( immr == 0 && imms == 31 )
			extend ( "sxtw" );
		else
			form ( "sbfm", immr, imms, true );

		return true;

	}

	if ( opc == 1 ) {

		if ( imms < immr ) {

			if ( rn == 31 ) {

				set_name ( out, "bfc" );
				add_gpr ( out, wide, rd );
				add_imm ( out, ( width - immr ) & ( width - 1 ), true );
				add_imm ( out, imms + 1, true );

			} else
				form ( "bfi", ( width - immr ) & ( width - 1 ), imms + 1, true );

		} else
			form ( "bfxil", immr, imms - immr + 1, true );

		return true;

	}

	if ( imms != width - 1 && imms + 1 == immr )
		form ( "lsl", width - 1 - imms, 0, false );
	else if ( imms == width - 1 )
		form ( "lsr", immr, 0, false );
	else if ( imms < immr )
		form ( "ubfiz", ( width - immr ) & ( width - 1 ), imms + 1, true );
	else if ( bfx_preferred ( wide, true, imms, immr ) )
		form ( "ubfx", immr, imms - immr + 1, true );
	else if ( immr == 0 && imms == 7 )
		extend ( "uxtb" );
	else if ( immr == 0 && imms == 15 )
		extend ( "uxth" );
	else
		form ( "ubfm", immr, imms, true );

	return true;

}

bool arm64::extract ( uint32_t code, instruction& out ) {

	bool wide = bits ( code, 31, 1 ) != 0;
	uint32_t imms = bits ( code, 10, 6 );
	uint32_t rm = bits ( code, 16, 5 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );

	if ( bits ( code, 29, 2 ) || bits ( code, 21, 1 ) || bits ( code, 22, 1 ) != ( wide ? 1u : 0u ) )
		return false;

	if ( !wide && imms >= 32 )
		return false;

	set_name ( out, rn == rm ? "ror" : "extr" );
	add_gpr ( out, wide, rd );
	add_gpr ( out, wide, rn );

	if ( rn != rm )
		add_gpr ( out, wide, rm );

	add_imm ( out, imms, true );

	return true;

}

bool arm64::branch_system ( uint32_t code, instruction& out ) {

	uint32_t top = bits ( code, 29, 3 );

	if ( top == 0 || top == 4 ) {

		uint64_t target = out.address + static_cast < uint64_t > ( sign_extend ( static_cast < uint64_t > ( bits ( code, 0, 26 ) ) << 2, 28 ) );

		set_name ( out, top ? "bl" : "b" );
		add_label ( out, target );
		out.control = top ? flow::CALL : flow::JUMP;

		return true;

	}

	if ( top == 1 || top == 5 ) {

		uint32_t rt = bits ( code, 0, 5 );
		bool negate = bits ( code, 24, 1 ) != 0;

		if ( !bits ( code, 25, 1 ) ) {

			uint64_t target = out.address + static_cast < uint64_t > ( sign_extend ( static_cast < uint64_t > ( bits ( code, 5, 19 ) ) << 2, 21 ) );

			set_name ( out, negate ? "cbnz" : "cbz" );
			add_gpr ( out, top == 5, rt );
			add_label ( out, target );

		} else {

			uint64_t target = out.address + static_cast < uint64_t > ( sign_extend ( static_cast < uint64_t > ( bits ( code, 5, 14 ) ) << 2, 16 ) );
			uint32_t bit = ( bits ( code, 31, 1 ) << 5 ) | bits ( code, 19, 5 );

			set_name ( out, negate ? "tbnz" : "tbz" );
			add_gpr ( out, top == 5, rt );
			add_imm ( out, bit, true );
			add_label ( out, target );

		}

		out.control = flow::BRANCH;

		return true;

	}

	if ( top == 2 ) {

		if ( bits ( code, 24, 2 ) )
			return false;

		uint32_t cond = bits ( code, 0, 4 );
		uint64_t target = out.address + static_cast < uint64_t > ( sign_extend ( static_cast < uint64_t > ( bits ( code, 5, 19 ) ) << 2, 21 ) );

		set_name ( out, bits ( code, 4, 1 ) ? "bc." : "b." );
		append_name ( out, conditions [ cond ] );
		add_label ( out, target );
		out.condition = static_cast < uint8_t > ( cond );
		out.control = cond >= 14 ? flow::JUMP : flow::BRANCH;

		return true;

	}

	if ( top == 6 ) {

		if ( bits ( code, 25, 1 ) )
			return branch_register ( code, out );

		if ( !bits ( code, 24, 1 ) )
			return exception ( code, out );

		if ( bits ( code, 22, 2 ) == 0 )
			return system ( code, out );

	}

	return false;

}

bool arm64::exception ( uint32_t code, instruction& out ) {

	uint32_t opc = bits ( code, 21, 3 );
	uint32_t low = bits ( code, 0, 2 );
	uint32_t value = bits ( code, 5, 16 );

	if ( bits ( code, 2, 3 ) )
		return false;

	const char* name = nullptr;

	if ( opc == 0 && low == 1 )
		name = "svc";
	else if ( opc == 0 && low == 2 )
		name = "hvc";
	else if ( opc == 0 && low == 3 )
		name = "smc";
	else if ( opc == 1 && low == 0 )
		name = "brk";
	else if ( opc == 2 && low == 0 )
		name = "hlt";
	else if ( opc == 5 && low == 1 )
		name = "dcps1";
	else if ( opc == 5 && low == 2 )
		name = "dcps2";
	else if ( opc == 5 && low == 3 )
		name = "dcps3";

	if ( !name )
		return false;

	set_name ( out, name );

	if ( opc != 5 || value )
		add_imm ( out, value, true );

	return true;

}

bool arm64::system ( uint32_t code, instruction& out ) {

	uint32_t op0 = bits ( code, 19, 2 );
	uint32_t load = bits ( code, 21, 1 );
	uint32_t crn = bits ( code, 12, 4 );
	uint32_t op1 = bits ( code, 16, 3 );
	uint32_t rt = bits ( code, 0, 5 );

	if ( op0 == 0 && !load && rt == 31 ) {

		if ( crn == 2 && op1 == 3 )
			return hint ( code, out );

		if ( crn == 3 && op1 == 3 && barrier ( code, out ) )
			return true;

		if ( crn == 4 && pstate ( code, out ) )
			return true;

	}

	if ( op0 == 1 )
		return system_instruction ( code, out );

	operand item;

	item.type = kind::SYSREG;
	item.value = ( op0 << 14 ) | ( op1 << 11 ) | ( crn << 7 ) | ( bits ( code, 8, 4 ) << 3 ) | bits ( code, 5, 3 );

	if ( load ) {

		set_name ( out, "mrs" );
		add_gpr ( out, true, rt );
		add ( out, kind::SYSREG ) = item;

	} else {

		set_name ( out, "msr" );
		add ( out, kind::SYSREG ) = item;
		add_gpr ( out, true, rt );

	}

	return true;

}

bool arm64::hint ( uint32_t code, instruction& out ) {

	static const char* const names [ 32 ] = {
		"nop", "yield", "wfe", "wfi", "sev", "sevl", "dgh", "xpaclri",
		"pacia1716", nullptr, "pacib1716", nullptr, "autia1716", nullptr, "autib1716", nullptr,
		"esb", "psb", "tsb", nullptr, "csdb", nullptr, "clrbhb", nullptr,
		"paciaz", "paciasp", "pacibz", "pacibsp", "autiaz", "autiasp", "autibz", "autibsp"
	};

	uint32_t value = ( bits ( code, 8, 4 ) << 3 ) | bits ( code, 5, 3 );

	if ( value < 32 && names [ value ] ) {

		set_name ( out, names [ value ] );

		if ( value == 17 || value == 18 )
			add_text ( out, "csync" );

		return true;

	}

	if ( value >= 32 && value <= 38 && !( value & 1 ) ) {

		static const char* const targets [ 4 ] = { nullptr, "c", "j", "jc" };

		set_name ( out, "bti" );

		if ( targets [ ( value - 32 ) >> 1 ] )
			add_text ( out, targets [ ( value - 32 ) >> 1 ] );

		return true;

	}

	set_name ( out, "hint" );
	add_imm ( out, value, true );

	return true;

}

bool arm64::barrier ( uint32_t code, instruction& out ) {

	static const char* const options [ 16 ] = { nullptr, "oshld", "oshst", "osh", nullptr, "nshld", "nshst", "nsh", nullptr, "ishld", "ishst", "ish", nullptr, "ld", "st", "sy" };

	uint32_t crm = bits ( code, 8, 4 );
	uint32_t op2 = bits ( code, 5, 3 );

	switch ( op2 ) {

		case 2:
			set_name ( out, "clrex" );

			if ( crm != 15 )
				add_imm ( out, crm, true );

			return true;

		case 4:
		case 5:

			if ( op2 == 4 && crm == 0 ) {

				set_name ( out, "ssbb" );

				return true;

			}

			if ( op2 == 4 && crm == 4 ) {

				set_name ( out, "pssbb" );

				return true;

			}

			set_name ( out, op2 == 4 ? "dsb" : "dmb" );

			if ( options [ crm ] )
				add_text ( out, options [ crm ] );
			else
				add_imm ( out, crm, true );

			return true;

		case 6:
			set_name ( out, "isb" );

			if ( crm != 15 )
				add_imm ( out, crm, true );

			return true;

		case 7:

			if ( crm )
				return false;

			set_name ( out, "sb" );

			return true;

		default:
			return false;

	}

}

bool arm64::pstate ( uint32_t code, instruction& out ) {

	uint32_t op1 = bits ( code, 16, 3 );
	uint32_t op2 = bits ( code, 5, 3 );
	uint32_t crm = bits ( code, 8, 4 );

	if ( op1 == 0 && op2 <= 2 ) {

		static const char* const names [ 3 ] = { "cfinv", "xaflag", "axflag" };

		if ( crm )
			return false;

		set_name ( out, names [ op2 ] );

		return true;

	}

	const char* field = nullptr;

	if ( op1 == 0 && op2 == 3 )
		field = "uao";
	else if ( op1 == 0 && op2 == 4 )
		field = "pan";
	else if ( op1 == 0 && op2 == 5 )
		field = "spsel";
	else if ( op1 == 3 && op2 == 1 )
		field = "ssbs";
	else if ( op1 == 3 && op2 == 2 )
		field = "dit";
	else if ( op1 == 3 && op2 == 4 )
		field = "tco";
	else if ( op1 == 3 && op2 == 6 )
		field = "daifset";
	else if ( op1 == 3 && op2 == 7 )
		field = "daifclr";

	if ( !field )
		return false;

	set_name ( out, "msr" );
	add_text ( out, field );
	add_imm ( out, crm, true );

	return true;

}

bool arm64::system_instruction ( uint32_t code, instruction& out ) {

	uint32_t load = bits ( code, 21, 1 );
	uint32_t op1 = bits ( code, 16, 3 );
	uint32_t crn = bits ( code, 12, 4 );
	uint32_t crm = bits ( code, 8, 4 );
	uint32_t op2 = bits ( code, 5, 3 );
	uint32_t rt = bits ( code, 0, 5 );
	uint32_t key = ( op1 << 11 ) | ( crn << 7 ) | ( crm << 3 ) | op2;

	if ( !load ) {

		for ( int32_t i = 0; i < system_alias_count; i++ ) {

			const system_alias& item = system_aliases [ i ];

			if ( item.key != key || ( !item.reg && rt != 31 ) )
				continue;

			set_name ( out, item.group );
			add_text ( out, item.name );

			if ( item.reg )
				add_gpr ( out, true, rt );

			return true;

		}

	}

	set_name ( out, load ? "sysl" : "sys" );

	if ( load )
		add_gpr ( out, true, rt );

	add_imm ( out, op1, true );
	add ( out, kind::CONTROL ).value = crn;
	add ( out, kind::CONTROL ).value = crm;
	add_imm ( out, op2, true );

	if ( !load && rt != 31 )
		add_gpr ( out, true, rt );

	return true;

}

bool arm64::branch_register ( uint32_t code, instruction& out ) {

	uint32_t opc = bits ( code, 21, 4 );
	uint32_t op3 = bits ( code, 10, 6 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t op4 = bits ( code, 0, 5 );

	if ( bits ( code, 16, 5 ) != 31 )
		return false;

	bool plain = op3 == 0 && op4 == 0;
	bool keyed = ( op3 == 2 || op3 == 3 ) && op4 == 31;
	bool key_b = op3 == 3;

	switch ( opc ) {

		case 0:
		case 1:

			if ( plain )
				set_name ( out, opc ? "blr" : "br" );
			else if ( keyed )
				set_name ( out, opc ? ( key_b ? "blrabz" : "blraaz" ) : ( key_b ? "brabz" : "braaz" ) );
			else
				return false;

			add_gpr ( out, true, rn );
			out.control = opc ? flow::CALL : flow::JUMP;

			return true;

		case 2:

			if ( plain ) {

				set_name ( out, "ret" );

				if ( rn != 30 )
					add_gpr ( out, true, rn );

			} else if ( keyed && rn == 31 )
				set_name ( out, key_b ? "retab" : "retaa" );
			else
				return false;

			out.control = flow::RETURN;

			return true;

		case 4:

			if ( plain && rn == 31 )
				set_name ( out, "eret" );
			else if ( keyed && rn == 31 )
				set_name ( out, key_b ? "eretab" : "eretaa" );
			else
				return false;

			out.control = flow::RETURN;

			return true;

		case 5:

			if ( !plain || rn != 31 )
				return false;

			set_name ( out, "drps" );
			out.control = flow::RETURN;

			return true;

		case 8:
		case 9:

			if ( op3 != 2 && op3 != 3 )
				return false;

			set_name ( out, opc == 9 ? ( key_b ? "blrab" : "blraa" ) : ( key_b ? "brab" : "braa" ) );
			add_gpr ( out, true, rn );
			add_gpr ( out, true, op4, true );
			out.control = opc == 9 ? flow::CALL : flow::JUMP;

			return true;

		default:
			return false;

	}

}

bool arm64::load_store ( uint32_t code, instruction& out ) {

	uint32_t op0 = bits ( code, 28, 4 );
	uint32_t vector = bits ( code, 26, 1 );
	uint32_t op2 = bits ( code, 23, 2 );
	uint32_t op3 = bits ( code, 16, 6 );
	uint32_t op4 = bits ( code, 10, 2 );

	switch ( op0 & 3 ) {

		case 0:

			if ( vector )
				return ( op0 & 0xB ) == 0 ? structures ( code, out ) : false;

			if ( op2 >= 2 )
				return false;

			return exclusive ( code, out );

		case 1:

			if ( op2 < 2 )
				return literal ( code, out );

			if ( !( op3 & 0x20 ) && op4 == ( vector ? 2u : 0u ) )
				return ordered_unscaled ( code, out );

			if ( ( code & 0xFF200000 ) == 0xD9200000 )
				return memory_tags ( code, out );

			return false;

		case 2:
			return pair ( code, out );

		default:

			if ( op2 >= 2 )
				return single_register ( code, out );

			if ( !( op3 & 0x20 ) )
				return single_register ( code, out );

			if ( op4 == 0 )
				return atomic ( code, out );

			if ( op4 == 2 )
				return register_offset ( code, out );

			return pointer_load ( code, out );

	}

}

bool arm64::structures ( uint32_t code, instruction& out ) {

	static const char* const digits [ 5 ] = { "", "1", "2", "3", "4" };

	uint32_t q = bits ( code, 30, 1 );
	bool load = bits ( code, 22, 1 ) != 0;
	bool post = bits ( code, 23, 1 ) != 0;
	uint32_t rm = bits ( code, 16, 5 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rt = bits ( code, 0, 5 );
	uint32_t size = bits ( code, 10, 2 );
	uint32_t bytes = 0;

	if ( !post && rm != 0 )
		return false;

	if ( !bits ( code, 24, 1 ) ) {

		if ( bits ( code, 21, 1 ) )
			return false;

		uint32_t count = 0;
		uint32_t elements = 0;

		switch ( bits ( code, 12, 4 ) ) {

			case 0:
				count = 4;
				elements = 4;
				break;

			case 2:
				count = 4;
				elements = 1;
				break;

			case 4:
				count = 3;
				elements = 3;
				break;

			case 6:
				count = 3;
				elements = 1;
				break;

			case 7:
				count = 1;
				elements = 1;
				break;

			case 8:
				count = 2;
				elements = 2;
				break;

			case 10:
				count = 2;
				elements = 1;
				break;

			default:
				return false;

		}

		if ( size == 3 && !q && elements != 1 )
			return false;

		set_name ( out, load ? "ld" : "st" );
		append_name ( out, digits [ elements ] );
		add_list ( out, rt, count, vector_layout ( size, q ) );
		bytes = ( q ? 16 : 8 ) * count;

	} else {

		uint32_t opcode = bits ( code, 13, 3 );
		uint32_t s = bits ( code, 12, 1 );
		uint32_t scale = opcode >> 1;
		uint32_t elements = ( ( ( opcode & 1 ) << 1 ) | bits ( code, 21, 1 ) ) + 1;

		set_name ( out, load ? "ld" : "st" );
		append_name ( out, digits [ elements ] );

		if ( scale == 3 ) {

			if ( !load || s )
				return false;

			append_name ( out, "r" );
			add_list ( out, rt, elements, vector_layout ( size, q ) );
			bytes = elements << size;

		} else {

			uint32_t lane = 0;

			if ( scale == 0 )
				lane = ( q << 3 ) | ( s << 2 ) | size;
			else if ( scale == 1 ) {

				if ( size & 1 )
					return false;

				lane = ( q << 2 ) | ( s << 1 ) | ( size >> 1 );

			} else {

				if ( size & 2 )
					return false;

				if ( size & 1 ) {

					if ( s )
						return false;

					scale = 3;
					lane = q;

				} else
					lane = ( q << 1 ) | s;

			}

			operand& item = add_list ( out, rt, elements, layout::NONE );

			item.size = scalar_bank ( scale );
			item.indexed = true;
			item.lane = static_cast < uint8_t > ( lane );
			bytes = elements << scale;

		}

	}

	if ( !post )
		add_memory ( out, rn, 0, addressing::OFFSET );
	else if ( rm == 31 )
		add_memory ( out, rn, bytes, addressing::POST );
	else {

		operand& item = add_memory ( out, rn, 0, addressing::POST_REGISTER );

		item.index = static_cast < uint8_t > ( rm );
		item.index_size = bank::X;

	}

	return true;

}

bool arm64::exclusive ( uint32_t code, instruction& out ) {

	uint32_t size = bits ( code, 30, 2 );
	uint32_t o2 = bits ( code, 23, 1 );
	uint32_t load = bits ( code, 22, 1 );
	uint32_t o1 = bits ( code, 21, 1 );
	uint32_t rs = bits ( code, 16, 5 );
	uint32_t o0 = bits ( code, 15, 1 );
	uint32_t rt2 = bits ( code, 10, 5 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rt = bits ( code, 0, 5 );
	bool wide = size == 3;
	const char* suffix = size == 0 ? "b" : ( size == 1 ? "h" : "" );

	if ( !o2 && o1 && size < 2 ) {

		static const char* const names [ 4 ] = { "casp", "caspl", "caspa", "caspal" };

		if ( rt2 != 31 || ( rs & 1 ) || ( rt & 1 ) )
			return false;

		set_name ( out, names [ ( load << 1 ) | o0 ] );
		add_gpr ( out, size == 1, rs );
		add_gpr ( out, size == 1, rs + 1 );
		add_gpr ( out, size == 1, rt );
		add_gpr ( out, size == 1, rt + 1 );
		add_memory ( out, rn, 0, addressing::OFFSET );

		return true;

	}

	if ( !o2 ) {

		static const char* const names [ 8 ] = { "stxr", "stlxr", "ldxr", "ldaxr", "stxp", "stlxp", "ldxp", "ldaxp" };

		set_name ( out, names [ ( o1 << 2 ) | ( load << 1 ) | o0 ] );

		if ( !o1 )
			append_name ( out, suffix );

		if ( !load )
			add_gpr ( out, false, rs );

		add_gpr ( out, wide, rt );

		if ( o1 )
			add_gpr ( out, wide, rt2 );

		add_memory ( out, rn, 0, addressing::OFFSET );

		return true;

	}

	if ( !o1 ) {

		static const char* const names [ 4 ] = { "stllr", "stlr", "ldlar", "ldar" };

		set_name ( out, names [ ( load << 1 ) | o0 ] );
		append_name ( out, suffix );
		add_gpr ( out, wide, rt );
		add_memory ( out, rn, 0, addressing::OFFSET );

		return true;

	}

	static const char* const names [ 4 ] = { "cas", "casl", "casa", "casal" };

	if ( rt2 != 31 )
		return false;

	set_name ( out, names [ ( load << 1 ) | o0 ] );
	append_name ( out, suffix );
	add_gpr ( out, wide, rs );
	add_gpr ( out, wide, rt );
	add_memory ( out, rn, 0, addressing::OFFSET );

	return true;

}

bool arm64::literal ( uint32_t code, instruction& out ) {

	uint32_t opc = bits ( code, 30, 2 );
	bool vector = bits ( code, 26, 1 ) != 0;
	uint32_t rt = bits ( code, 0, 5 );
	uint64_t target = out.address + static_cast < uint64_t > ( sign_extend ( static_cast < uint64_t > ( bits ( code, 5, 19 ) ) << 2, 21 ) );

	if ( vector ) {

		if ( opc == 3 )
			return false;

		set_name ( out, "ldr" );
		add_fp ( out, opc == 0 ? bank::S : ( opc == 1 ? bank::D : bank::Q ), rt );

	} else if ( opc == 3 ) {

		set_name ( out, "prfm" );
		add_access_register ( out, bank::NONE, rt, true );

	} else {

		set_name ( out, opc == 2 ? "ldrsw" : "ldr" );
		add_gpr ( out, opc != 0, rt );

	}

	add_label ( out, target );

	return true;

}

bool arm64::ordered_unscaled ( uint32_t code, instruction& out ) {

	static const char* const names [ 4 ] [ 4 ] = {
		{ "stlurb", "ldapurb", "ldapursb", "ldapursb" },
		{ "stlurh", "ldapurh", "ldapursh", "ldapursh" },
		{ "stlur", "ldapur", "ldapursw", nullptr },
		{ "stlur", "ldapur", nullptr, nullptr }
	};

	uint32_t size = bits ( code, 30, 2 );
	uint32_t opc = bits ( code, 22, 2 );

	if ( bits ( code, 26, 1 ) ) {

		if ( opc >= 2 && size )
			return false;

		set_name ( out, ( opc & 1 ) ? "ldapur" : "stlur" );
		add_fp ( out, opc >= 2 ? bank::Q : scalar_bank ( size ), bits ( code, 0, 5 ) );
		add_memory ( out, bits ( code, 5, 5 ), sign_extend ( bits ( code, 12, 9 ), 9 ), addressing::OFFSET );

		return true;

	}

	const char* name = names [ size ] [ opc ];

	if ( !name )
		return false;

	bool wide = opc == 2 || ( opc < 2 && size == 3 );

	set_name ( out, name );
	add_gpr ( out, wide, bits ( code, 0, 5 ) );
	add_memory ( out, bits ( code, 5, 5 ), sign_extend ( bits ( code, 12, 9 ), 9 ), addressing::OFFSET );

	return true;

}

bool arm64::pair ( uint32_t code, instruction& out ) {

	uint32_t opc = bits ( code, 30, 2 );
	bool vector = bits ( code, 26, 1 ) != 0;
	uint32_t mode = bits ( code, 23, 2 );
	bool load = bits ( code, 22, 1 ) != 0;
	int64_t offset = sign_extend ( bits ( code, 15, 7 ), 7 );
	uint32_t rt2 = bits ( code, 10, 5 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rt = bits ( code, 0, 5 );
	bank reg = bank::NONE;
	int32_t scale = 0;
	const char* name = mode == 0 ? ( load ? "ldnp" : "stnp" ) : ( load ? "ldp" : "stp" );

	if ( vector ) {

		if ( opc == 3 )
			return false;

		reg = opc == 0 ? bank::S : ( opc == 1 ? bank::D : bank::Q );
		scale = 2 + static_cast < int32_t > ( opc );

	} else {

		if ( opc == 0 ) {

			reg = bank::W;
			scale = 2;

		} else if ( opc == 1 ) {

			if ( mode == 0 )
				return false;

			reg = bank::X;
			scale = load ? 2 : 4;
			name = load ? "ldpsw" : "stgp";

		} else if ( opc == 2 ) {

			reg = bank::X;
			scale = 3;

		} else
			return false;

	}

	static const addressing modes [ 4 ] = { addressing::OFFSET, addressing::POST, addressing::OFFSET, addressing::PRE };

	set_name ( out, name );
	add_fp ( out, reg, rt );
	add_fp ( out, reg, rt2 );
	add_memory ( out, rn, offset * ( 1ll << scale ), modes [ mode ] );

	return true;

}

bool arm64::access_form ( uint32_t size, bool vector, uint32_t opc, int32_t variant, const char*& name, bank& reg, int32_t& scale, bool& prefetch ) {

	prefetch = false;

	if ( vector ) {

		if ( variant == 2 )
			return false;

		if ( opc >= 2 ) {

			if ( size )
				return false;

			reg = bank::Q;
			scale = 4;

		} else {

			reg = scalar_bank ( size );
			scale = static_cast < int32_t > ( size );

		}

		name = ( opc & 1 ) ? ( variant ? "ldur" : "ldr" ) : ( variant ? "stur" : "str" );

		return true;

	}

	static const char* const names [ 3 ] [ 4 ] [ 4 ] = {
		{
			{ "strb", "ldrb", "ldrsb", "ldrsb" },
			{ "strh", "ldrh", "ldrsh", "ldrsh" },
			{ "str", "ldr", "ldrsw", nullptr },
			{ "str", "ldr", "prfm", nullptr }
		},
		{
			{ "sturb", "ldurb", "ldursb", "ldursb" },
			{ "sturh", "ldurh", "ldursh", "ldursh" },
			{ "stur", "ldur", "ldursw", nullptr },
			{ "stur", "ldur", "prfum", nullptr }
		},
		{
			{ "sttrb", "ldtrb", "ldtrsb", "ldtrsb" },
			{ "sttrh", "ldtrh", "ldtrsh", "ldtrsh" },
			{ "sttr", "ldtr", "ldtrsw", nullptr },
			{ "sttr", "ldtr", nullptr, nullptr }
		}
	};

	name = names [ variant ] [ size ] [ opc ];

	if ( !name )
		return false;

	scale = static_cast < int32_t > ( size );
	prefetch = size == 3 && opc == 2;

	if ( opc == 2 )
		reg = bank::X;
	else if ( opc == 3 )
		reg = bank::W;
	else
		reg = size == 3 ? bank::X : bank::W;

	return true;

}

arm64::operand& arm64::add_access_register ( instruction& out, bank reg, uint32_t number, bool prefetch ) {

	if ( prefetch ) {

		static const char* const operations [ 24 ] = {
			"pldl1keep", "pldl1strm", "pldl2keep", "pldl2strm", "pldl3keep", "pldl3strm", "pldslckeep", "pldslcstrm",
			"plil1keep", "plil1strm", "plil2keep", "plil2strm", "plil3keep", "plil3strm", "plislckeep", "plislcstrm",
			"pstl1keep", "pstl1strm", "pstl2keep", "pstl2strm", "pstl3keep", "pstl3strm", "pstslckeep", "pstslcstrm"
		};

		if ( number < 24 && operations [ number ] )
			return add_text ( out, operations [ number ] );

		return add_imm ( out, number, true );

	}

	return add_fp ( out, reg, number );

}

bool arm64::single_register ( uint32_t code, instruction& out ) {

	uint32_t size = bits ( code, 30, 2 );
	bool vector = bits ( code, 26, 1 ) != 0;
	uint32_t opc = bits ( code, 22, 2 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rt = bits ( code, 0, 5 );
	const char* name = nullptr;
	bank reg = bank::NONE;
	int32_t scale = 0;
	bool prefetch = false;

	if ( bits ( code, 24, 1 ) ) {

		if ( !access_form ( size, vector, opc, 0, name, reg, scale, prefetch ) )
			return false;

		set_name ( out, name );
		add_access_register ( out, reg, rt, prefetch );
		add_memory ( out, rn, static_cast < int64_t > ( bits ( code, 10, 12 ) ) << scale, addressing::OFFSET );

		return true;

	}

	uint32_t mode = bits ( code, 10, 2 );
	int64_t offset = sign_extend ( bits ( code, 12, 9 ), 9 );
	int32_t variant = mode == 0 ? 1 : ( mode == 2 ? 2 : 0 );

	if ( !access_form ( size, vector, opc, variant, name, reg, scale, prefetch ) )
		return false;

	if ( prefetch && variant == 0 )
		return false;

	set_name ( out, name );
	add_access_register ( out, reg, rt, prefetch );
	add_memory ( out, rn, offset, mode == 1 ? addressing::POST : ( mode == 3 ? addressing::PRE : addressing::OFFSET ) );

	return true;

}

bool arm64::atomic ( uint32_t code, instruction& out ) {

	static const char* const orders [ 4 ] = { "", "l", "a", "al" };
	static const char* const names [ 8 ] = { "ldadd", "ldclr", "ldeor", "ldset", "ldsmax", "ldsmin", "ldumax", "ldumin" };

	uint32_t size = bits ( code, 30, 2 );
	uint32_t acquire = bits ( code, 23, 1 );
	uint32_t release = bits ( code, 22, 1 );
	uint32_t rs = bits ( code, 16, 5 );
	uint32_t o3 = bits ( code, 15, 1 );
	uint32_t opc = bits ( code, 12, 3 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rt = bits ( code, 0, 5 );
	bool wide = size == 3;
	const char* suffix = size == 0 ? "b" : ( size == 1 ? "h" : "" );

	if ( bits ( code, 26, 1 ) )
		return false;

	if ( !o3 ) {

		if ( rt == 31 && !acquire ) {

			set_name ( out, "st" );
			append_name ( out, names [ opc ] + 2 );
			append_name ( out, orders [ release ] );
			append_name ( out, suffix );
			add_gpr ( out, wide, rs );
			add_memory ( out, rn, 0, addressing::OFFSET );

			return true;

		}

		set_name ( out, names [ opc ] );

	} else if ( opc == 0 )
		set_name ( out, "swp" );
	else if ( opc == 4 && acquire && !release && rs == 31 ) {

		set_name ( out, "ldapr" );
		append_name ( out, suffix );
		add_gpr ( out, wide, rt );
		add_memory ( out, rn, 0, addressing::OFFSET );

		return true;

	} else
		return false;

	append_name ( out, orders [ ( acquire << 1 ) | release ] );
	append_name ( out, suffix );
	add_gpr ( out, wide, rs );
	add_gpr ( out, wide, rt );
	add_memory ( out, rn, 0, addressing::OFFSET );

	return true;

}

bool arm64::register_offset ( uint32_t code, instruction& out ) {

	static const shift extends [ 8 ] = { shift::NONE, shift::NONE, shift::UXTW, shift::LSL, shift::NONE, shift::NONE, shift::SXTW, shift::SXTX };

	uint32_t size = bits ( code, 30, 2 );
	bool vector = bits ( code, 26, 1 ) != 0;
	uint32_t opc = bits ( code, 22, 2 );
	uint32_t rm = bits ( code, 16, 5 );
	uint32_t option = bits ( code, 13, 3 );
	uint32_t s = bits ( code, 12, 1 );
	const char* name = nullptr;
	bank reg = bank::NONE;
	int32_t scale = 0;
	bool prefetch = false;

	if ( !( option & 2 ) )
		return false;

	if ( !access_form ( size, vector, opc, 0, name, reg, scale, prefetch ) )
		return false;

	set_name ( out, name );
	add_access_register ( out, reg, bits ( code, 0, 5 ), prefetch );

	operand& item = add_memory ( out, bits ( code, 5, 5 ), 0, addressing::REGISTER );

	item.index = static_cast < uint8_t > ( rm );
	item.index_size = ( option & 1 ) ? bank::X : bank::W;
	item.modifier = extends [ option ];
	item.amount = static_cast < uint8_t > ( s ? scale : 0 );
	item.explicit_amount = s != 0;

	if ( item.modifier == shift::LSL && !s )
		item.modifier = shift::NONE;

	return true;

}

bool arm64::pointer_load ( uint32_t code, instruction& out ) {

	if ( bits ( code, 30, 2 ) != 3 || bits ( code, 26, 1 ) )
		return false;

	int64_t offset = sign_extend ( ( bits ( code, 22, 1 ) << 9 ) | bits ( code, 12, 9 ), 10 ) * 8;

	set_name ( out, bits ( code, 23, 1 ) ? "ldrab" : "ldraa" );
	add_gpr ( out, true, bits ( code, 0, 5 ) );
	add_memory ( out, bits ( code, 5, 5 ), offset, bits ( code, 11, 1 ) ? addressing::PRE : addressing::OFFSET );

	return true;

}

bool arm64::memory_tags ( uint32_t code, instruction& out ) {

	static const char* const stores [ 4 ] = { "stg", "stzg", "st2g", "stz2g" };
	static const char* const bulk [ 4 ] = { "stzgm", nullptr, "stgm", "ldgm" };
	static const addressing modes [ 4 ] = { addressing::OFFSET, addressing::POST, addressing::OFFSET, addressing::PRE };

	uint32_t opc = bits ( code, 22, 2 );
	uint32_t value = bits ( code, 12, 9 );
	uint32_t mode = bits ( code, 10, 2 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rt = bits ( code, 0, 5 );
	int64_t offset = sign_extend ( value, 9 ) * 16;

	if ( mode == 0 ) {

		if ( opc == 1 ) {

			set_name ( out, "ldg" );
			add_gpr ( out, true, rt );
			add_memory ( out, rn, offset, addressing::OFFSET );

			return true;

		}

		if ( value )
			return false;

		set_name ( out, bulk [ opc ] );
		add_gpr ( out, true, rt );
		add_memory ( out, rn, 0, addressing::OFFSET );

		return true;

	}

	set_name ( out, stores [ opc ] );
	add_gpr ( out, true, rt, true );
	add_memory ( out, rn, offset, modes [ mode ] );

	return true;

}

bool arm64::data_register ( uint32_t code, instruction& out ) {

	uint32_t op1 = bits ( code, 28, 1 );
	uint32_t op2 = bits ( code, 21, 4 );

	if ( !op1 ) {

		if ( !( op2 & 8 ) )
			return logical_shifted ( code, out );

		if ( !( op2 & 1 ) )
			return add_sub_shifted ( code, out );

		return add_sub_extended ( code, out );

	}

	if ( op2 & 8 )
		return source_three ( code, out );

	switch ( op2 ) {

		case 0:
			return bits ( code, 10, 6 ) == 0 ? carry ( code, out ) : false;

		case 2:
			return conditional_compare ( code, out );

		case 4:
			return conditional_select ( code, out );

		case 6:
			return bits ( code, 30, 1 ) ? source_one ( code, out ) : source_two ( code, out );

		default:
			return false;

	}

}

bool arm64::logical_shifted ( uint32_t code, instruction& out ) {

	static const char* const names [ 8 ] = { "and", "bic", "orr", "orn", "eor", "eon", "ands", "bics" };
	static const shift shifts [ 4 ] = { shift::LSL, shift::LSR, shift::ASR, shift::ROR };

	bool wide = bits ( code, 31, 1 ) != 0;
	uint32_t opc = bits ( code, 29, 2 );
	uint32_t type = bits ( code, 22, 2 );
	uint32_t n = bits ( code, 21, 1 );
	uint32_t rm = bits ( code, 16, 5 );
	uint32_t amount = bits ( code, 10, 6 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );

	if ( !wide && ( amount & 32 ) )
		return false;

	if ( opc == 1 && !n && rn == 31 && type == 0 && amount == 0 ) {

		set_name ( out, "mov" );
		add_gpr ( out, wide, rd );
		add_gpr ( out, wide, rm );

		return true;

	}

	if ( opc == 1 && n && rn == 31 ) {

		set_name ( out, "mvn" );
		add_gpr ( out, wide, rd );

	} else if ( opc == 3 && !n && rd == 31 ) {

		set_name ( out, "tst" );
		add_gpr ( out, wide, rn );

	} else {

		set_name ( out, names [ ( opc << 1 ) | n ] );
		add_gpr ( out, wide, rd );
		add_gpr ( out, wide, rn );

	}

	add_gpr ( out, wide, rm );

	if ( amount || type ) {

		shift_last ( out, shifts [ type ], amount );
		out.operands [ out.count - 1 ].explicit_amount = true;

	}

	return true;

}

bool arm64::add_sub_shifted ( uint32_t code, instruction& out ) {

	static const shift shifts [ 4 ] = { shift::LSL, shift::LSR, shift::ASR, shift::NONE };

	bool wide = bits ( code, 31, 1 ) != 0;
	bool subtract = bits ( code, 30, 1 ) != 0;
	bool flags = bits ( code, 29, 1 ) != 0;
	uint32_t type = bits ( code, 22, 2 );
	uint32_t rm = bits ( code, 16, 5 );
	uint32_t amount = bits ( code, 10, 6 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );

	if ( type == 3 || ( !wide && ( amount & 32 ) ) )
		return false;

	if ( flags && rd == 31 ) {

		set_name ( out, subtract ? "cmp" : "cmn" );
		add_gpr ( out, wide, rn );

	} else if ( subtract && rn == 31 ) {

		set_name ( out, flags ? "negs" : "neg" );
		add_gpr ( out, wide, rd );

	} else {

		static const char* const names [ 4 ] = { "add", "adds", "sub", "subs" };

		set_name ( out, names [ ( subtract ? 2 : 0 ) + ( flags ? 1 : 0 ) ] );
		add_gpr ( out, wide, rd );
		add_gpr ( out, wide, rn );

	}

	add_gpr ( out, wide, rm );

	if ( amount || type ) {

		shift_last ( out, shifts [ type ], amount );
		out.operands [ out.count - 1 ].explicit_amount = true;

	}

	return true;

}

bool arm64::add_sub_extended ( uint32_t code, instruction& out ) {

	static const shift extends [ 8 ] = { shift::UXTB, shift::UXTH, shift::UXTW, shift::UXTX, shift::SXTB, shift::SXTH, shift::SXTW, shift::SXTX };

	bool wide = bits ( code, 31, 1 ) != 0;
	bool subtract = bits ( code, 30, 1 ) != 0;
	bool flags = bits ( code, 29, 1 ) != 0;
	uint32_t rm = bits ( code, 16, 5 );
	uint32_t option = bits ( code, 13, 3 );
	uint32_t amount = bits ( code, 10, 3 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );

	if ( bits ( code, 22, 2 ) || amount > 4 )
		return false;

	bool stack = rn == 31 || ( !flags && rd == 31 );
	bool use_lsl = stack && option == ( wide ? 3u : 2u );

	if ( flags && rd == 31 ) {

		set_name ( out, subtract ? "cmp" : "cmn" );
		add_gpr ( out, wide, rn, true );

	} else {

		static const char* const names [ 4 ] = { "add", "adds", "sub", "subs" };

		set_name ( out, names [ ( subtract ? 2 : 0 ) + ( flags ? 1 : 0 ) ] );
		add_gpr ( out, wide, rd, !flags );
		add_gpr ( out, wide, rn, true );

	}

	add_gpr ( out, wide && ( option & 3 ) == 3, rm );

	if ( use_lsl ) {

		if ( amount )
			shift_last ( out, shift::LSL, amount );

	} else
		shift_last ( out, extends [ option ], amount );

	return true;

}

bool arm64::carry ( uint32_t code, instruction& out ) {

	static const char* const names [ 4 ] = { "adc", "adcs", "sbc", "sbcs" };

	bool wide = bits ( code, 31, 1 ) != 0;
	uint32_t subtract = bits ( code, 30, 1 );
	uint32_t flags = bits ( code, 29, 1 );
	uint32_t rn = bits ( code, 5, 5 );

	if ( subtract && rn == 31 ) {

		set_name ( out, flags ? "ngcs" : "ngc" );
		add_gpr ( out, wide, bits ( code, 0, 5 ) );
		add_gpr ( out, wide, bits ( code, 16, 5 ) );

		return true;

	}

	set_name ( out, names [ ( subtract << 1 ) | flags ] );
	add_gpr ( out, wide, bits ( code, 0, 5 ) );
	add_gpr ( out, wide, rn );
	add_gpr ( out, wide, bits ( code, 16, 5 ) );

	return true;

}

bool arm64::conditional_compare ( uint32_t code, instruction& out ) {

	bool wide = bits ( code, 31, 1 ) != 0;

	if ( !bits ( code, 29, 1 ) || bits ( code, 10, 1 ) || bits ( code, 4, 1 ) )
		return false;

	set_name ( out, bits ( code, 30, 1 ) ? "ccmp" : "ccmn" );
	add_gpr ( out, wide, bits ( code, 5, 5 ) );

	if ( bits ( code, 11, 1 ) )
		add_imm ( out, bits ( code, 16, 5 ), true );
	else
		add_gpr ( out, wide, bits ( code, 16, 5 ) );

	add_imm ( out, bits ( code, 0, 4 ), true );
	add_cond ( out, bits ( code, 12, 4 ) );

	return true;

}

bool arm64::conditional_select ( uint32_t code, instruction& out ) {

	static const char* const names [ 4 ] = { "csel", "csinc", "csinv", "csneg" };

	bool wide = bits ( code, 31, 1 ) != 0;
	uint32_t op = bits ( code, 30, 1 );
	uint32_t op2 = bits ( code, 10, 2 );
	uint32_t cond = bits ( code, 12, 4 );
	uint32_t rm = bits ( code, 16, 5 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );

	if ( bits ( code, 29, 1 ) || op2 > 1 )
		return false;

	uint32_t form = ( op << 1 ) | op2;
	bool usable = cond < 14;

	if ( usable && ( form == 1 || form == 2 ) && rn == 31 && rm == 31 ) {

		set_name ( out, form == 1 ? "cset" : "csetm" );
		add_gpr ( out, wide, rd );
		add_cond ( out, cond ^ 1 );

		return true;

	}

	if ( usable && form != 0 && rn == rm && ( form == 3 || rn != 31 ) ) {

		set_name ( out, form == 1 ? "cinc" : ( form == 2 ? "cinv" : "cneg" ) );
		add_gpr ( out, wide, rd );
		add_gpr ( out, wide, rn );
		add_cond ( out, cond ^ 1 );

		return true;

	}

	set_name ( out, names [ form ] );
	add_gpr ( out, wide, rd );
	add_gpr ( out, wide, rn );
	add_gpr ( out, wide, rm );
	add_cond ( out, cond );

	return true;

}

bool arm64::source_two ( uint32_t code, instruction& out ) {

	bool wide = bits ( code, 31, 1 ) != 0;
	uint32_t opcode = bits ( code, 10, 6 );
	uint32_t rm = bits ( code, 16, 5 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );

	if ( bits ( code, 29, 1 ) )
		return false;

	const char* name = nullptr;

	switch ( opcode ) {

		case 2:
			name = "udiv";
			break;

		case 3:
			name = "sdiv";
			break;

		case 8:
			name = "lsl";
			break;

		case 9:
			name = "lsr";
			break;

		case 10:
			name = "asr";
			break;

		case 11:
			name = "ror";
			break;

		case 24:
			name = "smax";
			break;

		case 25:
			name = "umax";
			break;

		case 26:
			name = "smin";
			break;

		case 27:
			name = "umin";
			break;

		case 12:

			if ( !wide )
				return false;

			set_name ( out, "pacga" );
			add_gpr ( out, true, rd );
			add_gpr ( out, true, rn );
			add_gpr ( out, true, rm, true );

			return true;

		default:
			break;

	}

	if ( name ) {

		set_name ( out, name );
		add_gpr ( out, wide, rd );
		add_gpr ( out, wide, rn );
		add_gpr ( out, wide, rm );

		return true;

	}

	if ( opcode >= 16 && opcode <= 23 ) {

		static const char* const sizes [ 4 ] = { "b", "h", "w", "x" };

		uint32_t size = opcode & 3;

		if ( ( size == 3 ) != wide )
			return false;

		set_name ( out, ( opcode & 4 ) ? "crc32c" : "crc32" );
		append_name ( out, sizes [ size ] );
		add_gpr ( out, false, rd );
		add_gpr ( out, false, rn );
		add_gpr ( out, size == 3, rm );

		return true;

	}

	return false;

}

bool arm64::source_one ( uint32_t code, instruction& out ) {

	bool wide = bits ( code, 31, 1 ) != 0;
	uint32_t group = bits ( code, 16, 5 );
	uint32_t opcode = bits ( code, 10, 6 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );

	if ( bits ( code, 29, 1 ) )
		return false;

	if ( group == 0 ) {

		const char* name = nullptr;

		switch ( opcode ) {

			case 0:
				name = "rbit";
				break;

			case 1:
				name = "rev16";
				break;

			case 2:
				name = wide ? "rev32" : "rev";
				break;

			case 3:
				name = wide ? "rev" : nullptr;
				break;

			case 4:
				name = "clz";
				break;

			case 5:
				name = "cls";
				break;

			case 6:
				name = "ctz";
				break;

			case 7:
				name = "cnt";
				break;

			case 8:
				name = "abs";
				break;

			default:
				break;

		}

		if ( !name )
			return false;

		set_name ( out, name );
		add_gpr ( out, wide, rd );
		add_gpr ( out, wide, rn );

		return true;

	}

	if ( group != 1 || !wide )
		return false;

	static const char* const keyed [ 8 ] = { "pacia", "pacib", "pacda", "pacdb", "autia", "autib", "autda", "autdb" };
	static const char* const zero [ 8 ] = { "paciza", "pacizb", "pacdza", "pacdzb", "autiza", "autizb", "autdza", "autdzb" };

	if ( opcode < 8 ) {

		set_name ( out, keyed [ opcode ] );
		add_gpr ( out, true, rd );
		add_gpr ( out, true, rn, true );

		return true;

	}

	if ( rn != 31 )
		return false;

	if ( opcode < 16 )
		set_name ( out, zero [ opcode - 8 ] );
	else if ( opcode == 16 )
		set_name ( out, "xpaci" );
	else if ( opcode == 17 )
		set_name ( out, "xpacd" );
	else
		return false;

	add_gpr ( out, true, rd );

	return true;

}

bool arm64::source_three ( uint32_t code, instruction& out ) {

	bool wide = bits ( code, 31, 1 ) != 0;
	uint32_t op31 = bits ( code, 21, 3 );
	uint32_t o0 = bits ( code, 15, 1 );
	uint32_t rm = bits ( code, 16, 5 );
	uint32_t ra = bits ( code, 10, 5 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );

	if ( bits ( code, 29, 2 ) )
		return false;

	if ( op31 == 0 ) {

		if ( ra == 31 ) {

			set_name ( out, o0 ? "mneg" : "mul" );
			add_gpr ( out, wide, rd );
			add_gpr ( out, wide, rn );
			add_gpr ( out, wide, rm );

			return true;

		}

		set_name ( out, o0 ? "msub" : "madd" );
		add_gpr ( out, wide, rd );
		add_gpr ( out, wide, rn );
		add_gpr ( out, wide, rm );
		add_gpr ( out, wide, ra );

		return true;

	}

	if ( !wide )
		return false;

	if ( op31 == 2 || op31 == 6 ) {

		if ( o0 )
			return false;

		set_name ( out, op31 == 2 ? "smulh" : "umulh" );
		add_gpr ( out, true, rd );
		add_gpr ( out, true, rn );
		add_gpr ( out, true, rm );

		return true;

	}

	if ( op31 != 1 && op31 != 5 )
		return false;

	bool sign = op31 == 1;

	if ( ra == 31 ) {

		set_name ( out, sign ? ( o0 ? "smnegl" : "smull" ) : ( o0 ? "umnegl" : "umull" ) );
		add_gpr ( out, true, rd );
		add_gpr ( out, false, rn );
		add_gpr ( out, false, rm );

		return true;

	}

	set_name ( out, sign ? ( o0 ? "smsubl" : "smaddl" ) : ( o0 ? "umsubl" : "umaddl" ) );
	add_gpr ( out, true, rd );
	add_gpr ( out, false, rn );
	add_gpr ( out, false, rm );
	add_gpr ( out, true, ra );

	return true;

}

bool arm64::simd_fp ( uint32_t code, instruction& out ) {

	if ( bits ( code, 28, 1 ) ) {

		if ( !bits ( code, 30, 1 ) )
			return bits ( code, 24, 1 ) ? float_three ( code, out ) : float_scalar ( code, out );

		if ( bits ( code, 31, 1 ) )
			return false;

		return scalar_simd ( code, out );

	}

	if ( bits ( code, 31, 1 ) )
		return false;

	if ( !bits ( code, 24, 1 ) ) {

		if ( bits ( code, 21, 1 ) ) {

			if ( bits ( code, 10, 1 ) )
				return vector_same ( code, out );

			if ( !bits ( code, 11, 1 ) )
				return vector_different ( code, out );

			if ( ( code & 0xFFFE0C00 ) == 0x4E280800 )
				return crypto ( code, out );

			if ( bits ( code, 17, 4 ) == 0 )
				return vector_misc ( code, out );

			if ( bits ( code, 17, 4 ) == 8 )
				return vector_across ( code, out );

			return false;

		}

		if ( bits ( code, 15, 1 ) )
			return bits ( code, 10, 1 ) ? vector_dot ( code, out ) : false;

		if ( bits ( code, 29, 1 ) ) {

			if ( ( code & 0x1FE00400 ) == 0x0E000400 )
				return vector_copy ( code, out );

			if ( !bits ( code, 10, 1 ) && bits ( code, 22, 2 ) == 0 )
				return vector_extract ( code, out );

			return false;

		}

		if ( ( code & 0x1FE00400 ) == 0x0E000400 )
			return vector_copy ( code, out );

		if ( bits ( code, 10, 2 ) == 2 )
			return vector_permute ( code, out );

		if ( bits ( code, 10, 2 ) == 0 && bits ( code, 22, 2 ) == 0 )
			return vector_table ( code, out );

		return false;

	}

	if ( bits ( code, 10, 1 ) ) {

		if ( bits ( code, 23, 1 ) )
			return false;

		return bits ( code, 19, 4 ) ? vector_shift ( code, out ) : vector_immediate ( code, out );

	}

	return vector_element ( code, out );

}

bool arm64::float_scalar ( uint32_t code, instruction& out ) {

	if ( bits ( code, 29, 1 ) )
		return false;

	if ( !bits ( code, 21, 1 ) )
		return float_fixed ( code, out );

	if ( bits ( code, 10, 6 ) == 0 )
		return float_integer ( code, out );

	bank size = float_bank ( bits ( code, 22, 2 ) );
	uint32_t rm = bits ( code, 16, 5 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );

	if ( bits ( code, 31, 1 ) || size == bank::NONE )
		return false;

	switch ( bits ( code, 10, 2 ) ) {

		case 0:

			if ( bits ( code, 10, 5 ) == 0x10 )
				return float_one ( code, out );

			if ( bits ( code, 10, 4 ) == 8 ) {

				uint32_t form = bits ( code, 0, 5 );

				if ( bits ( code, 14, 2 ) || ( form & 7 ) )
					return false;

				set_name ( out, ( form & 16 ) ? "fcmpe" : "fcmp" );
				add_fp ( out, size, rn );

				if ( form & 8 )
					add_float ( out, -1 );
				else
					add_fp ( out, size, rm );

				return true;

			}

			if ( bits ( code, 10, 3 ) == 4 ) {

				if ( bits ( code, 5, 5 ) )
					return false;

				set_name ( out, "fmov" );
				add_fp ( out, size, rd );
				add_float ( out, bits ( code, 13, 8 ) );

				return true;

			}

			return false;

		case 1:
			set_name ( out, bits ( code, 4, 1 ) ? "fccmpe" : "fccmp" );
			add_fp ( out, size, rn );
			add_fp ( out, size, rm );
			add_imm ( out, bits ( code, 0, 4 ), true );
			add_cond ( out, bits ( code, 12, 4 ) );

			return true;

		case 2: {

			static const char* const names [ 9 ] = { "fmul", "fdiv", "fadd", "fsub", "fmax", "fmin", "fmaxnm", "fminnm", "fnmul" };

			uint32_t opcode = bits ( code, 12, 4 );

			if ( opcode > 8 )
				return false;

			set_name ( out, names [ opcode ] );
			add_fp ( out, size, rd );
			add_fp ( out, size, rn );
			add_fp ( out, size, rm );

			return true;

		}

		default:
			set_name ( out, "fcsel" );
			add_fp ( out, size, rd );
			add_fp ( out, size, rn );
			add_fp ( out, size, rm );
			add_cond ( out, bits ( code, 12, 4 ) );

			return true;

	}

}

bool arm64::float_integer ( uint32_t code, instruction& out ) {

	bool wide = bits ( code, 31, 1 ) != 0;
	uint32_t type = bits ( code, 22, 2 );
	uint32_t rmode = bits ( code, 19, 2 );
	uint32_t opcode = bits ( code, 16, 3 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );
	bank size = float_bank ( type );

	if ( type == 2 ) {

		if ( rmode != 1 || !wide || opcode < 6 )
			return false;

		set_name ( out, "fmov" );

		if ( opcode == 6 ) {

			add_gpr ( out, true, rd );
			add_element ( out, rn, bank::D, 1 );

		} else {

			add_element ( out, rd, bank::D, 1 );
			add_gpr ( out, true, rn );

		}

		return true;

	}

	if ( size == bank::NONE )
		return false;

	switch ( opcode ) {

		case 0:
		case 1: {

			static const char* const names [ 2 ] [ 4 ] = { { "fcvtns", "fcvtps", "fcvtms", "fcvtzs" }, { "fcvtnu", "fcvtpu", "fcvtmu", "fcvtzu" } };

			set_name ( out, names [ opcode ] [ rmode ] );
			add_gpr ( out, wide, rd );
			add_fp ( out, size, rn );

			return true;

		}

		case 2:
		case 3:

			if ( rmode )
				return false;

			set_name ( out, opcode == 2 ? "scvtf" : "ucvtf" );
			add_fp ( out, size, rd );
			add_gpr ( out, wide, rn );

			return true;

		case 4:
		case 5:

			if ( rmode )
				return false;

			set_name ( out, opcode == 4 ? "fcvtas" : "fcvtau" );
			add_gpr ( out, wide, rd );
			add_fp ( out, size, rn );

			return true;

		default: {

			if ( opcode == 6 && rmode == 3 && type == 1 && !wide ) {

				set_name ( out, "fjcvtzs" );
				add_gpr ( out, false, rd );
				add_fp ( out, bank::D, rn );

				return true;

			}

			if ( rmode )
				return false;

			if ( ( type == 0 && wide ) || ( type == 1 && !wide ) )
				return false;

			set_name ( out, "fmov" );

			if ( opcode == 6 ) {

				add_gpr ( out, wide, rd );
				add_fp ( out, size, rn );

			} else {

				add_fp ( out, size, rd );
				add_gpr ( out, wide, rn );

			}

			return true;

		}

	}

}

bool arm64::float_fixed ( uint32_t code, instruction& out ) {

	bool wide = bits ( code, 31, 1 ) != 0;
	bank size = float_bank ( bits ( code, 22, 2 ) );
	uint32_t rmode = bits ( code, 19, 2 );
	uint32_t opcode = bits ( code, 16, 3 );
	uint32_t scale = bits ( code, 10, 6 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );

	if ( size == bank::NONE || ( !wide && scale < 32 ) )
		return false;

	if ( rmode == 0 && ( opcode == 2 || opcode == 3 ) ) {

		set_name ( out, opcode == 2 ? "scvtf" : "ucvtf" );
		add_fp ( out, size, rd );
		add_gpr ( out, wide, rn );

	} else if ( rmode == 3 && opcode < 2 ) {

		set_name ( out, opcode == 0 ? "fcvtzs" : "fcvtzu" );
		add_gpr ( out, wide, rd );
		add_fp ( out, size, rn );

	} else
		return false;

	add_imm ( out, 64 - scale, true );

	return true;

}

bool arm64::float_one ( uint32_t code, instruction& out ) {

	static const char* const names [ 20 ] = {
		"fmov", "fabs", "fneg", "fsqrt", nullptr, nullptr, nullptr, nullptr,
		"frintn", "frintp", "frintm", "frintz", "frinta", nullptr, "frintx", "frinti",
		"frint32z", "frint32x", "frint64z", "frint64x"
	};

	uint32_t type = bits ( code, 22, 2 );
	uint32_t opcode = bits ( code, 15, 6 );
	bank size = float_bank ( type );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );

	if ( opcode >= 4 && opcode <= 7 ) {

		if ( opcode == 6 )
			return false;

		uint32_t target = opcode & 3;

		if ( target == type )
			return false;

		set_name ( out, "fcvt" );
		add_fp ( out, float_bank ( target ), rd );
		add_fp ( out, size, rn );

		return true;

	}

	if ( opcode >= 20 || !names [ opcode ] )
		return false;

	if ( opcode >= 16 && type == 3 )
		return false;

	set_name ( out, names [ opcode ] );
	add_fp ( out, size, rd );
	add_fp ( out, size, rn );

	return true;

}

bool arm64::float_three ( uint32_t code, instruction& out ) {

	static const char* const names [ 4 ] = { "fmadd", "fmsub", "fnmadd", "fnmsub" };

	bank size = float_bank ( bits ( code, 22, 2 ) );

	if ( bits ( code, 29, 3 ) || size == bank::NONE )
		return false;

	set_name ( out, names [ ( bits ( code, 21, 1 ) << 1 ) | bits ( code, 15, 1 ) ] );
	add_fp ( out, size, bits ( code, 0, 5 ) );
	add_fp ( out, size, bits ( code, 5, 5 ) );
	add_fp ( out, size, bits ( code, 16, 5 ) );
	add_fp ( out, size, bits ( code, 10, 5 ) );

	return true;

}

bool arm64::vector_same ( uint32_t code, instruction& out ) {

	static const char* const integers [ 2 ] [ 24 ] = {
		{ "shadd", "sqadd", "srhadd", nullptr, "shsub", "sqsub", "cmgt", "cmge", "sshl", "sqshl", "srshl", "sqrshl", "smax", "smin", "sabd", "saba", "add", "cmtst", "mla", "mul", "smaxp", "sminp", "sqdmulh", "addp" },
		{ "uhadd", "uqadd", "urhadd", nullptr, "uhsub", "uqsub", "cmhi", "cmhs", "ushl", "uqshl", "urshl", "uqrshl", "umax", "umin", "uabd", "uaba", "sub", "cmeq", "mls", "pmul", "umaxp", "uminp", "sqrdmulh", nullptr }
	};

	static const char* const floats [ 2 ] [ 2 ] [ 8 ] = {
		{ { "fmaxnm", "fmla", "fadd", "fmulx", "fcmeq", nullptr, "fmax", "frecps" }, { "fminnm", "fmls", "fsub", nullptr, nullptr, nullptr, "fmin", "frsqrts" } },
		{ { "fmaxnmp", nullptr, "faddp", "fmul", "fcmge", "facge", "fmaxp", "fdiv" }, { "fminnmp", nullptr, "fabd", nullptr, "fcmgt", "facgt", "fminp", nullptr } }
	};

	static const char* const logic [ 2 ] [ 4 ] = { { "and", "bic", "orr", "orn" }, { "eor", "bsl", "bit", "bif" } };

	uint32_t q = bits ( code, 30, 1 );
	uint32_t u = bits ( code, 29, 1 );
	uint32_t size = bits ( code, 22, 2 );
	uint32_t rm = bits ( code, 16, 5 );
	uint32_t opcode = bits ( code, 11, 5 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );
	layout form = layout::NONE;

	if ( opcode == 3 ) {

		form = q ? layout::B16 : layout::B8;

		if ( !u && size == 2 && rm == rn ) {

			set_name ( out, "mov" );
			add_vector ( out, rd, form );
			add_vector ( out, rn, form );

			return true;

		}

		set_name ( out, logic [ u ] [ size ] );

	} else if ( opcode >= 24 ) {

		uint32_t single = size & 1;
		const char* name = floats [ u ] [ size >> 1 ] [ opcode - 24 ];

		if ( !name || ( single && !q ) )
			return false;

		form = single ? layout::D2 : ( q ? layout::S4 : layout::S2 );
		set_name ( out, name );

	} else {

		const char* name = integers [ u ] [ opcode ];

		if ( !name || ( size == 3 && !q ) )
			return false;

		if ( size == 3 && ( ( 0x7CF015u >> opcode ) & 1 ) )
			return false;

		if ( opcode == 19 && u && size != 0 )
			return false;

		if ( opcode == 22 && ( size == 0 || size == 3 ) )
			return false;

		form = vector_layout ( size, q );
		set_name ( out, name );

	}

	add_vector ( out, rd, form );
	add_vector ( out, rn, form );
	add_vector ( out, rm, form );

	return true;

}

bool arm64::vector_different ( uint32_t code, instruction& out ) {

	static const char* const names [ 2 ] [ 16 ] = {
		{ "saddl", "saddw", "ssubl", "ssubw", "addhn", "sabal", "subhn", "sabdl", "smlal", "sqdmlal", "smlsl", "sqdmlsl", "smull", "sqdmull", "pmull", nullptr },
		{ "uaddl", "uaddw", "usubl", "usubw", "raddhn", "uabal", "rsubhn", "uabdl", "umlal", nullptr, "umlsl", nullptr, "umull", nullptr, nullptr, nullptr }
	};

	uint32_t q = bits ( code, 30, 1 );
	uint32_t u = bits ( code, 29, 1 );
	uint32_t size = bits ( code, 22, 2 );
	uint32_t opcode = bits ( code, 12, 4 );
	const char* name = names [ u ] [ opcode ];

	if ( !name )
		return false;

	if ( size == 3 ) {

		if ( opcode != 14 || u )
			return false;

		set_name ( out, name );

		if ( q )
			append_name ( out, "2" );

		add_vector ( out, bits ( code, 0, 5 ), layout::Q1 );
		add_vector ( out, bits ( code, 5, 5 ), q ? layout::D2 : layout::D1 );
		add_vector ( out, bits ( code, 16, 5 ), q ? layout::D2 : layout::D1 );

		return true;

	}

	if ( opcode == 14 && size != 0 )
		return false;

	if ( ( opcode == 9 || opcode == 11 || opcode == 13 ) && size == 0 )
		return false;

	layout wide = vector_layout ( size + 1, 1 );
	layout narrow = vector_layout ( size, q );
	bool high = opcode == 4 || opcode == 6;
	bool widened = opcode == 1 || opcode == 3;

	set_name ( out, name );

	if ( q )
		append_name ( out, "2" );

	add_vector ( out, bits ( code, 0, 5 ), high ? narrow : wide );
	add_vector ( out, bits ( code, 5, 5 ), high || widened ? wide : narrow );
	add_vector ( out, bits ( code, 16, 5 ), high ? wide : narrow );

	return true;

}

bool arm64::vector_misc ( uint32_t code, instruction& out ) {

	static const char* const integers [ 2 ] [ 12 ] = {
		{ "rev64", "rev16", "saddlp", "suqadd", "cls", "cnt", "sadalp", "sqabs", "cmgt", "cmeq", "cmlt", "abs" },
		{ "rev32", nullptr, "uaddlp", "usqadd", "clz", "mvn", "uadalp", "sqneg", "cmge", "cmle", nullptr, "neg" }
	};

	static const char* const floats [ 2 ] [ 2 ] [ 20 ] = {
		{
			{ nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "frintn", "frintm", "fcvtns", "fcvtms", "fcvtas", "scvtf", nullptr, nullptr },
			{ "fcmgt", "fcmeq", "fcmlt", "fabs", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "frintp", "frintz", "fcvtps", "fcvtzs", nullptr, "frecpe", nullptr, nullptr }
		},
		{
			{ nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "frinta", "frintx", "fcvtnu", "fcvtmu", "fcvtau", "ucvtf", nullptr, nullptr },
			{ "fcmge", "fcmle", nullptr, "fneg", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "frinti", "fcvtpu", "fcvtzu", nullptr, "frsqrte", nullptr, "fsqrt" }
		}
	};

	uint32_t q = bits ( code, 30, 1 );
	uint32_t u = bits ( code, 29, 1 );
	uint32_t size = bits ( code, 22, 2 );
	uint32_t opcode = bits ( code, 12, 5 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );

	if ( opcode == 18 || opcode == 20 ) {

		if ( size == 3 )
			return false;

		set_name ( out, opcode == 18 ? ( u ? "sqxtun" : "xtn" ) : ( u ? "uqxtn" : "sqxtn" ) );

		if ( q )
			append_name ( out, "2" );

		add_vector ( out, rd, vector_layout ( size, q ) );
		add_vector ( out, rn, vector_layout ( size + 1, 1 ) );

		return true;

	}

	if ( opcode < 12 ) {

		const char* name = integers [ u ] [ opcode ];

		if ( !name )
			return false;

		if ( opcode == 2 || opcode == 6 ) {

			if ( size == 3 )
				return false;

			set_name ( out, name );
			add_vector ( out, rd, vector_layout ( size + 1, q ) );
			add_vector ( out, rn, vector_layout ( size, q ) );

			return true;

		}

		if ( opcode == 0 && size >= ( u ? 2u : 3u ) )
			return false;

		if ( ( opcode == 1 || ( opcode == 5 && !u ) ) && size != 0 )
			return false;

		if ( opcode == 5 && u ) {

			if ( size > 1 )
				return false;

			if ( size == 1 )
				name = "rbit";

			size = 0;

		}

		if ( opcode == 4 && size == 3 )
			return false;

		if ( size == 3 && !q )
			return false;

		set_name ( out, name );
		add_vector ( out, rd, vector_layout ( size, q ) );
		add_vector ( out, rn, vector_layout ( size, q ) );

		if ( opcode >= 8 && opcode <= 10 )
			add_imm ( out, 0, true );

		return true;

	}

	uint32_t single = size & 1;
	const char* name = floats [ u ] [ size >> 1 ] [ opcode - 12 ];

	if ( !name || ( single && !q ) )
		return false;

	layout form = single ? layout::D2 : ( q ? layout::S4 : layout::S2 );

	set_name ( out, name );
	add_vector ( out, rd, form );
	add_vector ( out, rn, form );

	if ( opcode >= 12 && opcode <= 14 )
		add_float ( out, -1 );

	return true;

}

bool arm64::vector_across ( uint32_t code, instruction& out ) {

	uint32_t q = bits ( code, 30, 1 );
	uint32_t u = bits ( code, 29, 1 );
	uint32_t size = bits ( code, 22, 2 );
	uint32_t opcode = bits ( code, 12, 5 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );

	if ( u && ( opcode == 12 || opcode == 15 ) ) {

		if ( ( size & 1 ) || !q )
			return false;

		bool minimum = ( size & 2 ) != 0;

		set_name ( out, opcode == 12 ? ( minimum ? "fminnmv" : "fmaxnmv" ) : ( minimum ? "fminv" : "fmaxv" ) );
		add_fp ( out, bank::S, rd );
		add_vector ( out, rn, layout::S4 );

		return true;

	}

	const char* name = nullptr;
	bool longer = false;

	if ( opcode == 3 ) {

		name = u ? "uaddlv" : "saddlv";
		longer = true;

	} else if ( opcode == 10 )
		name = u ? "umaxv" : "smaxv";
	else if ( opcode == 26 )
		name = u ? "uminv" : "sminv";
	else if ( opcode == 27 && !u )
		name = "addv";

	if ( !name || size == 3 || ( size == 2 && !q ) )
		return false;

	set_name ( out, name );
	add_fp ( out, scalar_bank ( size + ( longer ? 1 : 0 ) ), rd );
	add_vector ( out, rn, vector_layout ( size, q ) );

	return true;

}

bool arm64::vector_copy ( uint32_t code, instruction& out ) {

	uint32_t q = bits ( code, 30, 1 );
	uint32_t op = bits ( code, 29, 1 );
	uint32_t imm5 = bits ( code, 16, 5 );
	uint32_t imm4 = bits ( code, 11, 4 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );
	uint32_t low = 0;

	if ( !( imm5 & 15 ) )
		return false;

	while ( !( imm5 & ( 1u << low ) ) )
		low++;

	bank element = scalar_bank ( low );
	uint32_t lane = imm5 >> ( low + 1 );

	if ( op ) {

		if ( !q )
			return false;

		set_name ( out, "mov" );
		add_element ( out, rd, element, lane );
		add_element ( out, rn, element, imm4 >> low );

		return true;

	}

	switch ( imm4 ) {

		case 0:
		case 1:

			if ( low == 3 && !q )
				return false;

			set_name ( out, "dup" );
			add_vector ( out, rd, vector_layout ( low, q ) );

			if ( imm4 == 0 )
				add_element ( out, rn, element, lane );
			else
				add_gpr ( out, low == 3, rn );

			return true;

		case 3:

			if ( !q )
				return false;

			set_name ( out, "mov" );
			add_element ( out, rd, element, lane );
			add_gpr ( out, low == 3, rn );

			return true;

		case 5:

			if ( low >= ( q ? 3u : 2u ) )
				return false;

			set_name ( out, "smov" );
			add_gpr ( out, q != 0, rd );
			add_element ( out, rn, element, lane );

			return true;

		case 7:

			if ( q ? low != 3 : low > 2 )
				return false;

			set_name ( out, low >= 2 ? "mov" : "umov" );
			add_gpr ( out, q != 0, rd );
			add_element ( out, rn, element, lane );

			return true;

		default:
			return false;

	}

}

bool arm64::vector_permute ( uint32_t code, instruction& out ) {

	static const char* const names [ 8 ] = { nullptr, "uzp1", "trn1", "zip1", nullptr, "uzp2", "trn2", "zip2" };

	uint32_t q = bits ( code, 30, 1 );
	uint32_t size = bits ( code, 22, 2 );
	const char* name = names [ bits ( code, 12, 3 ) ];

	if ( !name || ( size == 3 && !q ) )
		return false;

	layout form = vector_layout ( size, q );

	set_name ( out, name );
	add_vector ( out, bits ( code, 0, 5 ), form );
	add_vector ( out, bits ( code, 5, 5 ), form );
	add_vector ( out, bits ( code, 16, 5 ), form );

	return true;

}

bool arm64::vector_extract ( uint32_t code, instruction& out ) {

	uint32_t q = bits ( code, 30, 1 );
	uint32_t index = bits ( code, 11, 4 );

	if ( !q && ( index & 8 ) )
		return false;

	layout form = q ? layout::B16 : layout::B8;

	set_name ( out, "ext" );
	add_vector ( out, bits ( code, 0, 5 ), form );
	add_vector ( out, bits ( code, 5, 5 ), form );
	add_vector ( out, bits ( code, 16, 5 ), form );
	add_imm ( out, index, true );

	return true;

}

bool arm64::vector_table ( uint32_t code, instruction& out ) {

	layout form = bits ( code, 30, 1 ) ? layout::B16 : layout::B8;

	set_name ( out, bits ( code, 12, 1 ) ? "tbx" : "tbl" );
	add_vector ( out, bits ( code, 0, 5 ), form );
	add_list ( out, bits ( code, 5, 5 ), bits ( code, 13, 2 ) + 1, layout::B16 );
	add_vector ( out, bits ( code, 16, 5 ), form );

	return true;

}

bool arm64::vector_immediate ( uint32_t code, instruction& out ) {

	uint32_t q = bits ( code, 30, 1 );
	uint32_t op = bits ( code, 29, 1 );
	uint32_t cmode = bits ( code, 12, 4 );
	uint32_t rd = bits ( code, 0, 5 );
	uint32_t imm8 = ( bits ( code, 16, 3 ) << 5 ) | bits ( code, 5, 5 );

	if ( bits ( code, 11, 1 ) )
		return false;

	if ( cmode < 12 ) {

		bool halves = cmode >= 8;
		bool merge = ( cmode & 1 ) != 0;
		uint32_t amount = halves ? ( ( cmode >> 1 ) & 1 ) * 8 : ( cmode >> 1 ) * 8;

		if ( merge )
			set_name ( out, op ? "bic" : "orr" );
		else
			set_name ( out, op ? "mvni" : "movi" );

		add_vector ( out, rd, halves ? ( q ? layout::H8 : layout::H4 ) : ( q ? layout::S4 : layout::S2 ) );
		add_imm ( out, imm8, true );

		if ( amount )
			shift_last ( out, shift::LSL, amount );

		return true;

	}

	if ( cmode < 14 ) {

		set_name ( out, op ? "mvni" : "movi" );
		add_vector ( out, rd, q ? layout::S4 : layout::S2 );
		add_imm ( out, imm8, true );
		shift_last ( out, shift::MSL, ( cmode & 1 ) ? 16 : 8 );

		return true;

	}

	if ( cmode == 14 ) {

		set_name ( out, "movi" );

		if ( !op ) {

			add_vector ( out, rd, q ? layout::B16 : layout::B8 );
			add_imm ( out, imm8, true );

			return true;

		}

		uint64_t value = 0;

		for ( int32_t i = 0; i < 8; i++ ) {

			if ( imm8 & ( 1u << i ) )
				value |= 0xFFull << ( i * 8 );

		}

		if ( q )
			add_vector ( out, rd, layout::D2 );
		else
			add_fp ( out, bank::D, rd );

		add_imm ( out, static_cast < int64_t > ( value ), true );

		return true;

	}

	if ( op && !q )
		return false;

	set_name ( out, "fmov" );
	add_vector ( out, rd, op ? layout::D2 : ( q ? layout::S4 : layout::S2 ) );
	add_float ( out, imm8 );

	return true;

}

bool arm64::vector_shift ( uint32_t code, instruction& out ) {

	uint32_t q = bits ( code, 30, 1 );
	uint32_t u = bits ( code, 29, 1 );
	uint32_t immh = bits ( code, 19, 4 );
	uint32_t opcode = bits ( code, 11, 5 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );
	uint32_t high = 3;

	while ( !( immh & ( 1u << high ) ) )
		high--;

	int32_t element = 8 << high;
	int32_t combined = static_cast < int32_t > ( ( immh << 3 ) | bits ( code, 16, 3 ) );
	int32_t right = 2 * element - combined;
	int32_t left = combined - element;

	if ( opcode >= 16 && opcode <= 19 ) {

		static const char* const names [ 2 ] [ 4 ] = { { "shrn", "rshrn", "sqshrn", "sqrshrn" }, { "sqshrun", "sqrshrun", "uqshrn", "uqrshrn" } };

		if ( high == 3 )
			return false;

		set_name ( out, names [ u ] [ opcode - 16 ] );

		if ( q )
			append_name ( out, "2" );

		add_vector ( out, rd, vector_layout ( high, q ) );
		add_vector ( out, rn, vector_layout ( high + 1, 1 ) );
		add_imm ( out, right, true );

		return true;

	}

	if ( opcode == 20 ) {

		if ( high == 3 )
			return false;

		set_name ( out, left ? ( u ? "ushll" : "sshll" ) : ( u ? "uxtl" : "sxtl" ) );

		if ( q )
			append_name ( out, "2" );

		add_vector ( out, rd, vector_layout ( high + 1, 1 ) );
		add_vector ( out, rn, vector_layout ( high, q ) );

		if ( left )
			add_imm ( out, left, true );

		return true;

	}

	if ( opcode == 28 || opcode == 31 ) {

		if ( high < 2 || ( high == 3 && !q ) )
			return false;

		set_name ( out, opcode == 28 ? ( u ? "ucvtf" : "scvtf" ) : ( u ? "fcvtzu" : "fcvtzs" ) );
		add_vector ( out, rd, vector_layout ( high, q ) );
		add_vector ( out, rn, vector_layout ( high, q ) );
		add_imm ( out, right, true );

		return true;

	}

	const char* name = nullptr;
	bool shift_left = false;

	switch ( opcode ) {

		case 0:
			name = u ? "ushr" : "sshr";
			break;

		case 2:
			name = u ? "usra" : "ssra";
			break;

		case 4:
			name = u ? "urshr" : "srshr";
			break;

		case 6:
			name = u ? "ursra" : "srsra";
			break;

		case 8:
			name = u ? "sri" : nullptr;
			break;

		case 10:
			name = u ? "sli" : "shl";
			shift_left = true;
			break;

		case 12:
			name = u ? "sqshlu" : nullptr;
			shift_left = true;
			break;

		case 14:
			name = u ? "uqshl" : "sqshl";
			shift_left = true;
			break;

		default:
			break;

	}

	if ( !name || ( high == 3 && !q ) )
		return false;

	set_name ( out, name );
	add_vector ( out, rd, vector_layout ( high, q ) );
	add_vector ( out, rn, vector_layout ( high, q ) );
	add_imm ( out, shift_left ? left : right, true );

	return true;

}

bool arm64::vector_element ( uint32_t code, instruction& out ) {

	uint32_t q = bits ( code, 30, 1 );
	uint32_t u = bits ( code, 29, 1 );
	uint32_t size = bits ( code, 22, 2 );
	uint32_t l = bits ( code, 21, 1 );
	uint32_t m = bits ( code, 20, 1 );
	uint32_t low = bits ( code, 16, 4 );
	uint32_t opcode = bits ( code, 12, 4 );
	uint32_t h = bits ( code, 11, 1 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );
	const char* name = nullptr;
	int32_t group = 0;

	if ( !u && opcode == 1 )
		name = "fmla";
	else if ( !u && opcode == 5 )
		name = "fmls";
	else if ( opcode == 9 )
		name = u ? "fmulx" : "fmul";

	if ( name )
		group = 1;
	else {

		if ( !u && opcode == 8 )
			name = "mul";
		else if ( u && opcode == 0 )
			name = "mla";
		else if ( u && opcode == 4 )
			name = "mls";
		else if ( !u && opcode == 12 )
			name = "sqdmulh";
		else if ( !u && opcode == 13 )
			name = "sqrdmulh";

		group = 2;

		if ( !name ) {

			if ( opcode == 10 )
				name = u ? "umull" : "smull";
			else if ( opcode == 2 )
				name = u ? "umlal" : "smlal";
			else if ( opcode == 6 )
				name = u ? "umlsl" : "smlsl";
			else if ( !u && opcode == 3 )
				name = "sqdmlal";
			else if ( !u && opcode == 7 )
				name = "sqdmlsl";
			else if ( !u && opcode == 11 )
				name = "sqdmull";

			group = 3;

		}

	}

	if ( opcode == 14 && size == 2 ) {

		set_name ( out, u ? "udot" : "sdot" );
		add_vector ( out, rd, q ? layout::S4 : layout::S2 );
		add_vector ( out, rn, q ? layout::B16 : layout::B8 );
		add_element ( out, ( m << 4 ) | low, bank::B, ( h << 1 ) | l ).form = layout::B4;

		return true;

	}

	if ( !name )
		return false;

	if ( group == 1 ) {

		if ( !( size & 2 ) )
			return false;

		bool doubles = ( size & 1 ) != 0;

		if ( doubles && ( l || !q ) )
			return false;

		set_name ( out, name );
		add_vector ( out, rd, doubles ? layout::D2 : ( q ? layout::S4 : layout::S2 ) );
		add_vector ( out, rn, doubles ? layout::D2 : ( q ? layout::S4 : layout::S2 ) );
		add_element ( out, ( m << 4 ) | low, doubles ? bank::D : bank::S, doubles ? h : ( ( h << 1 ) | l ) );

		return true;

	}

	uint32_t rm = 0;
	uint32_t lane = 0;

	if ( size == 1 ) {

		rm = low;
		lane = ( h << 2 ) | ( l << 1 ) | m;

	} else if ( size == 2 ) {

		rm = ( m << 4 ) | low;
		lane = ( h << 1 ) | l;

	} else
		return false;

	set_name ( out, name );

	if ( group == 3 ) {

		if ( q )
			append_name ( out, "2" );

		add_vector ( out, rd, vector_layout ( size + 1, 1 ) );

	} else
		add_vector ( out, rd, vector_layout ( size, q ) );

	add_vector ( out, rn, vector_layout ( size, q ) );
	add_element ( out, rm, scalar_bank ( size ), lane );

	return true;

}

bool arm64::crypto ( uint32_t code, instruction& out ) {

	static const char* const names [ 4 ] = { "aese", "aesd", "aesmc", "aesimc" };

	uint32_t opcode = bits ( code, 12, 5 );

	if ( opcode < 4 || opcode > 7 )
		return false;

	set_name ( out, names [ opcode - 4 ] );
	add_vector ( out, bits ( code, 0, 5 ), layout::B16 );
	add_vector ( out, bits ( code, 5, 5 ), layout::B16 );

	return true;

}

bool arm64::scalar_simd ( uint32_t code, instruction& out ) {

	uint32_t rm = bits ( code, 16, 5 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );

	if ( ( code & 0xFFE08C00 ) == 0x5E000000 ) {

		static const char* const names [ 7 ] = { "sha1c", "sha1p", "sha1m", "sha1su0", "sha256h", "sha256h2", "sha256su1" };

		uint32_t opcode = bits ( code, 12, 3 );

		if ( opcode > 6 )
			return false;

		set_name ( out, names [ opcode ] );

		if ( opcode == 3 || opcode == 6 ) {

			add_vector ( out, rd, layout::S4 );
			add_vector ( out, rn, layout::S4 );

		} else {

			add_fp ( out, bank::Q, rd );
			add_fp ( out, opcode >= 4 ? bank::Q : bank::S, rn );

		}

		add_vector ( out, rm, layout::S4 );

		return true;

	}

	if ( ( code & 0xFFFE0C00 ) == 0x5E280800 ) {

		uint32_t opcode = bits ( code, 12, 5 );

		if ( opcode == 0 ) {

			set_name ( out, "sha1h" );
			add_fp ( out, bank::S, rd );
			add_fp ( out, bank::S, rn );

			return true;

		}

		if ( opcode > 2 )
			return false;

		set_name ( out, opcode == 1 ? "sha1su1" : "sha256su0" );
		add_vector ( out, rd, layout::S4 );
		add_vector ( out, rn, layout::S4 );

		return true;

	}

	if ( !bits ( code, 24, 1 ) ) {

		if ( bits ( code, 21, 1 ) ) {

			if ( bits ( code, 10, 1 ) )
				return scalar_same ( code, out );

			if ( !bits ( code, 11, 1 ) )
				return scalar_different ( code, out );

			if ( bits ( code, 17, 4 ) == 0 )
				return scalar_misc ( code, out );

			if ( bits ( code, 17, 4 ) == 8 )
				return scalar_pairwise ( code, out );

			return false;

		}

		if ( ( code & 0xFFE0FC00 ) == 0x5E000400 ) {

			uint32_t imm5 = bits ( code, 16, 5 );
			uint32_t low = 0;

			if ( !( imm5 & 15 ) )
				return false;

			while ( !( imm5 & ( 1u << low ) ) )
				low++;

			set_name ( out, "mov" );
			add_fp ( out, scalar_bank ( low ), rd );
			add_element ( out, rn, scalar_bank ( low ), imm5 >> ( low + 1 ) );

			return true;

		}

		return false;

	}

	if ( bits ( code, 10, 1 ) ) {

		if ( bits ( code, 23, 1 ) || !bits ( code, 19, 4 ) )
			return false;

		return scalar_shift ( code, out );

	}

	return scalar_element ( code, out );

}

bool arm64::scalar_same ( uint32_t code, instruction& out ) {

	uint32_t u = bits ( code, 29, 1 );
	uint32_t size = bits ( code, 22, 2 );
	uint32_t opcode = bits ( code, 11, 5 );
	const char* name = nullptr;
	bank reg = scalar_bank ( size );

	if ( opcode >= 24 ) {

		uint32_t form = ( u << 1 ) | ( size >> 1 );

		reg = ( size & 1 ) ? bank::D : bank::S;

		switch ( opcode ) {

			case 26:
				name = form == 3 ? "fabd" : nullptr;
				break;

			case 27:
				name = form == 0 ? "fmulx" : nullptr;
				break;

			case 28:
				name = form == 0 ? "fcmeq" : ( form == 2 ? "fcmge" : ( form == 3 ? "fcmgt" : nullptr ) );
				break;

			case 29:
				name = form == 2 ? "facge" : ( form == 3 ? "facgt" : nullptr );
				break;

			case 31:
				name = form == 0 ? "frecps" : ( form == 1 ? "frsqrts" : nullptr );
				break;

			default:
				break;

		}

	} else {

		switch ( opcode ) {

			case 1:
				name = u ? "uqadd" : "sqadd";
				break;

			case 5:
				name = u ? "uqsub" : "sqsub";
				break;

			case 9:
				name = u ? "uqshl" : "sqshl";
				break;

			case 11:
				name = u ? "uqrshl" : "sqrshl";
				break;

			case 6:
				name = size == 3 ? ( u ? "cmhi" : "cmgt" ) : nullptr;
				break;

			case 7:
				name = size == 3 ? ( u ? "cmhs" : "cmge" ) : nullptr;
				break;

			case 8:
				name = size == 3 ? ( u ? "ushl" : "sshl" ) : nullptr;
				break;

			case 10:
				name = size == 3 ? ( u ? "urshl" : "srshl" ) : nullptr;
				break;

			case 16:
				name = size == 3 ? ( u ? "sub" : "add" ) : nullptr;
				break;

			case 17:
				name = size == 3 ? ( u ? "cmeq" : "cmtst" ) : nullptr;
				break;

			case 22:
				name = size == 1 || size == 2 ? ( u ? "sqrdmulh" : "sqdmulh" ) : nullptr;
				break;

			default:
				break;

		}

	}

	if ( !name )
		return false;

	set_name ( out, name );
	add_fp ( out, reg, bits ( code, 0, 5 ) );
	add_fp ( out, reg, bits ( code, 5, 5 ) );
	add_fp ( out, reg, bits ( code, 16, 5 ) );

	return true;

}

bool arm64::scalar_different ( uint32_t code, instruction& out ) {

	uint32_t size = bits ( code, 22, 2 );
	uint32_t opcode = bits ( code, 12, 4 );
	const char* name = nullptr;

	if ( bits ( code, 29, 1 ) || size == 0 || size == 3 )
		return false;

	if ( opcode == 9 )
		name = "sqdmlal";
	else if ( opcode == 11 )
		name = "sqdmlsl";
	else if ( opcode == 13 )
		name = "sqdmull";

	if ( !name )
		return false;

	set_name ( out, name );
	add_fp ( out, scalar_bank ( size + 1 ), bits ( code, 0, 5 ) );
	add_fp ( out, scalar_bank ( size ), bits ( code, 5, 5 ) );
	add_fp ( out, scalar_bank ( size ), bits ( code, 16, 5 ) );

	return true;

}

bool arm64::scalar_misc ( uint32_t code, instruction& out ) {

	static const char* const floats [ 2 ] [ 2 ] [ 20 ] = {
		{
			{ nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "fcvtns", "fcvtms", "fcvtas", "scvtf", nullptr, nullptr },
			{ "fcmgt", "fcmeq", "fcmlt", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "fcvtps", "fcvtzs", nullptr, "frecpe", nullptr, "frecpx" }
		},
		{
			{ nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "fcvtnu", "fcvtmu", "fcvtau", "ucvtf", nullptr, nullptr },
			{ "fcmge", "fcmle", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "fcvtpu", "fcvtzu", nullptr, "frsqrte", nullptr, nullptr }
		}
	};

	uint32_t u = bits ( code, 29, 1 );
	uint32_t size = bits ( code, 22, 2 );
	uint32_t opcode = bits ( code, 12, 5 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );
	const char* name = nullptr;

	if ( opcode == 18 || opcode == 20 ) {

		if ( size == 3 || ( opcode == 18 && !u ) )
			return false;

		set_name ( out, opcode == 18 ? "sqxtun" : ( u ? "uqxtn" : "sqxtn" ) );
		add_fp ( out, scalar_bank ( size ), rd );
		add_fp ( out, scalar_bank ( size + 1 ), rn );

		return true;

	}

	if ( opcode < 12 ) {

		bool zero = false;

		switch ( opcode ) {

			case 3:
				name = u ? "usqadd" : "suqadd";
				break;

			case 7:
				name = u ? "sqneg" : "sqabs";
				break;

			case 8:
				name = size == 3 ? ( u ? "cmge" : "cmgt" ) : nullptr;
				zero = true;
				break;

			case 9:
				name = size == 3 ? ( u ? "cmle" : "cmeq" ) : nullptr;
				zero = true;
				break;

			case 10:
				name = size == 3 && !u ? "cmlt" : nullptr;
				zero = true;
				break;

			case 11:
				name = size == 3 ? ( u ? "neg" : "abs" ) : nullptr;
				break;

			default:
				break;

		}

		if ( !name )
			return false;

		set_name ( out, name );
		add_fp ( out, scalar_bank ( size ), rd );
		add_fp ( out, scalar_bank ( size ), rn );

		if ( zero )
			add_imm ( out, 0, true );

		return true;

	}

	name = floats [ u ] [ size >> 1 ] [ opcode - 12 ];

	if ( !name )
		return false;

	bank reg = ( size & 1 ) ? bank::D : bank::S;

	set_name ( out, name );
	add_fp ( out, reg, rd );
	add_fp ( out, reg, rn );

	if ( opcode <= 14 )
		add_float ( out, -1 );

	return true;

}

bool arm64::scalar_pairwise ( uint32_t code, instruction& out ) {

	uint32_t u = bits ( code, 29, 1 );
	uint32_t size = bits ( code, 22, 2 );
	uint32_t opcode = bits ( code, 12, 5 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );

	if ( !u && opcode == 27 ) {

		if ( size != 3 )
			return false;

		set_name ( out, "addp" );
		add_fp ( out, bank::D, rd );
		add_vector ( out, rn, layout::D2 );

		return true;

	}

	if ( !u )
		return false;

	bool doubles = ( size & 1 ) != 0;
	bool minimum = ( size & 2 ) != 0;
	const char* name = nullptr;

	if ( opcode == 12 )
		name = minimum ? "fminnmp" : "fmaxnmp";
	else if ( opcode == 13 && !minimum )
		name = "faddp";
	else if ( opcode == 15 )
		name = minimum ? "fminp" : "fmaxp";

	if ( !name )
		return false;

	set_name ( out, name );
	add_fp ( out, doubles ? bank::D : bank::S, rd );
	add_vector ( out, rn, doubles ? layout::D2 : layout::S2 );

	return true;

}

bool arm64::scalar_shift ( uint32_t code, instruction& out ) {

	uint32_t u = bits ( code, 29, 1 );
	uint32_t immh = bits ( code, 19, 4 );
	uint32_t opcode = bits ( code, 11, 5 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );
	uint32_t high = 3;

	while ( !( immh & ( 1u << high ) ) )
		high--;

	int32_t element = 8 << high;
	int32_t combined = static_cast < int32_t > ( ( immh << 3 ) | bits ( code, 16, 3 ) );
	int32_t right = 2 * element - combined;
	int32_t left = combined - element;
	const char* name = nullptr;
	bank source = scalar_bank ( high );
	bool shift_left = false;
	bool doubles = false;

	switch ( opcode ) {

		case 0:
			name = u ? "ushr" : "sshr";
			doubles = true;
			break;

		case 2:
			name = u ? "usra" : "ssra";
			doubles = true;
			break;

		case 4:
			name = u ? "urshr" : "srshr";
			doubles = true;
			break;

		case 6:
			name = u ? "ursra" : "srsra";
			doubles = true;
			break;

		case 8:
			name = u ? "sri" : nullptr;
			doubles = true;
			break;

		case 10:
			name = u ? "sli" : "shl";
			doubles = true;
			shift_left = true;
			break;

		case 12:
			name = u ? "sqshlu" : nullptr;
			shift_left = true;
			break;

		case 14:
			name = u ? "uqshl" : "sqshl";
			shift_left = true;
			break;

		case 16:
		case 17:
		case 18:
		case 19: {

			static const char* const names [ 2 ] [ 4 ] = { { nullptr, nullptr, "sqshrn", "sqrshrn" }, { "sqshrun", "sqrshrun", "uqshrn", "uqrshrn" } };

			name = high < 3 ? names [ u ] [ opcode - 16 ] : nullptr;
			source = scalar_bank ( high + 1 );

			break;

		}

		case 28:
			name = high >= 2 ? ( u ? "ucvtf" : "scvtf" ) : nullptr;
			break;

		case 31:
			name = high >= 2 ? ( u ? "fcvtzu" : "fcvtzs" ) : nullptr;
			break;

		default:
			break;

	}

	if ( !name || ( doubles && high != 3 ) )
		return false;

	set_name ( out, name );
	add_fp ( out, scalar_bank ( high ), rd );
	add_fp ( out, source, rn );
	add_imm ( out, shift_left ? left : right, true );

	return true;

}

bool arm64::scalar_element ( uint32_t code, instruction& out ) {

	uint32_t u = bits ( code, 29, 1 );
	uint32_t size = bits ( code, 22, 2 );
	uint32_t l = bits ( code, 21, 1 );
	uint32_t m = bits ( code, 20, 1 );
	uint32_t low = bits ( code, 16, 4 );
	uint32_t opcode = bits ( code, 12, 4 );
	uint32_t h = bits ( code, 11, 1 );
	uint32_t rn = bits ( code, 5, 5 );
	uint32_t rd = bits ( code, 0, 5 );
	const char* name = nullptr;

	if ( !u && opcode == 1 )
		name = "fmla";
	else if ( !u && opcode == 5 )
		name = "fmls";
	else if ( opcode == 9 )
		name = u ? "fmulx" : "fmul";

	if ( name ) {

		if ( !( size & 2 ) )
			return false;

		bool doubles = ( size & 1 ) != 0;

		if ( doubles && l )
			return false;

		bank reg = doubles ? bank::D : bank::S;

		set_name ( out, name );
		add_fp ( out, reg, rd );
		add_fp ( out, reg, rn );
		add_element ( out, ( m << 4 ) | low, reg, doubles ? h : ( ( h << 1 ) | l ) );

		return true;

	}

	bool longer = false;

	if ( u )
		return false;

	if ( opcode == 12 )
		name = "sqdmulh";
	else if ( opcode == 13 )
		name = "sqrdmulh";
	else {

		longer = true;

		if ( opcode == 3 )
			name = "sqdmlal";
		else if ( opcode == 7 )
			name = "sqdmlsl";
		else if ( opcode == 11 )
			name = "sqdmull";

	}

	if ( !name )
		return false;

	uint32_t rm = 0;
	uint32_t lane = 0;

	if ( size == 1 ) {

		rm = low;
		lane = ( h << 2 ) | ( l << 1 ) | m;

	} else if ( size == 2 ) {

		rm = ( m << 4 ) | low;
		lane = ( h << 1 ) | l;

	} else
		return false;

	set_name ( out, name );
	add_fp ( out, scalar_bank ( size + ( longer ? 1 : 0 ) ), rd );
	add_fp ( out, scalar_bank ( size ), rn );
	add_element ( out, rm, scalar_bank ( size ), lane );

	return true;

}

bool arm64::vector_dot ( uint32_t code, instruction& out ) {

	uint32_t q = bits ( code, 30, 1 );
	uint32_t u = bits ( code, 29, 1 );
	uint32_t opcode = bits ( code, 11, 4 );

	if ( bits ( code, 22, 2 ) != 2 )
		return false;

	if ( opcode == 2 )
		set_name ( out, u ? "udot" : "sdot" );
	else if ( opcode == 3 && !u )
		set_name ( out, "usdot" );
	else
		return false;

	add_vector ( out, bits ( code, 0, 5 ), q ? layout::S4 : layout::S2 );
	add_vector ( out, bits ( code, 5, 5 ), q ? layout::B16 : layout::B8 );
	add_vector ( out, bits ( code, 16, 5 ), q ? layout::B16 : layout::B8 );

	return true;

}
