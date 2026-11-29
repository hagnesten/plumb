#include "arm32/thumb/thumb.h"
#include "arm32/vector/vector.h"

uint8_t arm32::advance_it ( uint8_t it ) {

	if ( !( it & 7 ) )
		return 0;

	return static_cast < uint8_t > ( ( it & 0xE0 ) | ( ( it << 1 ) & 0x1F ) );

}

bool arm32::decode_thumb ( draft& d, const uint8_t* bytes, size_t size, uint8_t it ) {

	d.ins.length = 2;
	d.pc = d.ins.address + 4;

	if ( it & 15 ) {

		d.in_it = true;
		d.cond = it >> 4;

	}

	if ( !bytes || size < 2 )
		return false;

	uint32_t first = static_cast < uint32_t > ( bytes [ 0 ] ) | ( static_cast < uint32_t > ( bytes [ 1 ] ) << 8 );
	bool ok = false;

	if ( ( first >> 11 ) >= 0x1D ) {

		d.ins.length = 4;

		if ( size < 4 )
			return false;

		uint32_t second = static_cast < uint32_t > ( bytes [ 2 ] ) | ( static_cast < uint32_t > ( bytes [ 3 ] ) << 8 );
		uint32_t code = ( first << 16 ) | second;

		d.ins.code = code;
		ok = thumb_wide ( d, code );

	} else {

		d.ins.code = first;
		ok = thumb_narrow ( d, first );

	}

	if ( !d.starts_it )
		d.ins.it = d.in_it ? advance_it ( it ) : 0;

	return ok;

}

bool arm32::thumb_narrow ( draft& d, uint32_t code ) {

	switch ( bits ( code, 12, 4 ) ) {

		case 0:
		case 1:
		case 2:
		case 3:
			return thumb_shift_add ( d, code );

		case 4:

			if ( bits ( code, 11, 1 ) ) {

				set_name ( d, "ldr" );
				add_reg ( d, bits ( code, 8, 3 ) );
				add_literal ( d, true, bits ( code, 0, 8 ) * 4 );

				return true;

			}

			return bits ( code, 10, 1 ) ? thumb_special ( d, code ) : thumb_logic ( d, code );

		case 5:
		case 6:
		case 7:
		case 8:
		case 9:
			return thumb_single ( d, code );

		case 10:

			set_name ( d, bits ( code, 11, 1 ) ? "add" : "adr" );
			add_reg ( d, bits ( code, 8, 3 ) );

			if ( bits ( code, 11, 1 ) ) {

				add_reg ( d, 13 );
				add_imm ( d, bits ( code, 0, 8 ) * 4 );

			} else
				add_literal ( d, true, bits ( code, 0, 8 ) * 4 );

			return true;

		case 11:
			return thumb_misc ( d, code );

		case 12: {

			bool load = bits ( code, 11, 1 ) != 0;
			uint32_t rn = bits ( code, 8, 3 );
			uint32_t list = bits ( code, 0, 8 );

			if ( !list )
				return false;

			set_name ( d, load ? "ldm" : "stm" );
			add_reg ( d, rn ).writeback = !load || !( list & ( 1u << rn ) );
			add_list ( d, list );

			return true;

		}

		case 13: {

			uint32_t cond = bits ( code, 8, 4 );

			if ( cond == 14 ) {

				set_name ( d, code == 0xDEFE ? "trap" : "udf" );

				if ( code != 0xDEFE )
					add_imm ( d, bits ( code, 0, 8 ) );

				d.cond = 14;
				set_flow ( d, flow::STOP );

				return true;

			}

			if ( cond == 15 ) {

				set_name ( d, "svc" );
				add_imm ( d, bits ( code, 0, 8 ) );

				return true;

			}

			if ( !d.in_it )
				d.cond = cond;

			set_name ( d, "b" );
			branch_to ( d, d.pc + static_cast < uint64_t > ( sign_extend ( bits ( code, 0, 8 ) << 1, 9 ) ), false );

			return true;

		}

		case 14:

			if ( bits ( code, 11, 1 ) )
				return false;

			set_name ( d, "b" );
			branch_to ( d, d.pc + static_cast < uint64_t > ( sign_extend ( bits ( code, 0, 11 ) << 1, 12 ) ), false );

			return true;

		default:
			return false;

	}

}

bool arm32::thumb_shift_add ( draft& d, uint32_t code ) {

	uint32_t op = bits ( code, 11, 3 );
	uint32_t rd = bits ( code, 0, 3 );
	uint32_t rm = bits ( code, 3, 3 );
	uint32_t imm5 = bits ( code, 6, 5 );
	bool flags = !d.in_it;

	switch ( op ) {

		case 0:

			if ( !imm5 ) {

				set_name ( d, "mov" );
				d.ins.flags = true;
				d.cond = 14;
				add_reg ( d, rd );
				add_reg ( d, rm );

				return true;

			}

			set_name ( d, "lsl" );
			d.ins.flags = flags;
			add_reg ( d, rd );
			add_reg ( d, rm );
			add_imm ( d, imm5 );

			return true;

		case 1:
		case 2:
			set_name ( d, op == 1 ? "lsr" : "asr" );
			d.ins.flags = flags;
			add_reg ( d, rd );
			add_reg ( d, rm );
			add_imm ( d, imm5 ? imm5 : 32 );

			return true;

		case 3: {

			uint32_t form = bits ( code, 9, 2 );

			set_name ( d, form & 1 ? "sub" : "add" );
			d.ins.flags = flags;
			add_reg ( d, rd );
			add_reg ( d, rm );

			if ( form & 2 )
				add_imm ( d, bits ( code, 6, 3 ) );
			else
				add_reg ( d, bits ( code, 6, 3 ) );

			return true;

		}

		default: {

			static const char* const names [ 4 ] = { "mov", "cmp", "add", "sub" };

			uint32_t rdn = bits ( code, 8, 3 );

			set_name ( d, names [ op - 4 ] );
			d.ins.flags = op != 5 && flags;
			add_reg ( d, rdn );
			add_imm ( d, bits ( code, 0, 8 ) );

			return true;

		}

	}

}

bool arm32::thumb_logic ( draft& d, uint32_t code ) {

	static const char* const names [ 16 ] = { "and", "eor", "lsl", "lsr", "asr", "adc", "sbc", "ror", "tst", "rsb", "cmp", "cmn", "orr", "mul", "bic", "mvn" };

	uint32_t op = bits ( code, 6, 4 );
	uint32_t rm = bits ( code, 3, 3 );
	uint32_t rdn = bits ( code, 0, 3 );

	set_name ( d, names [ op ] );

	if ( op == 8 || op == 10 || op == 11 ) {

		add_reg ( d, rdn );
		add_reg ( d, rm );

		return true;

	}

	d.ins.flags = !d.in_it;
	add_reg ( d, rdn );

	if ( op == 9 ) {

		add_reg ( d, rm );
		add_imm ( d, 0 );

		return true;

	}

	add_reg ( d, rm );

	if ( op == 13 )
		add_reg ( d, rdn );

	return true;

}

bool arm32::thumb_special ( draft& d, uint32_t code ) {

	uint32_t op = bits ( code, 8, 2 );
	uint32_t rm = bits ( code, 3, 4 );
	uint32_t rdn = ( bits ( code, 7, 1 ) << 3 ) | bits ( code, 0, 3 );

	switch ( op ) {

		case 0:
			set_name ( d, "add" );
			add_reg ( d, rdn );

			if ( rm == 13 ) {

				add_reg ( d, 13 );
				add_reg ( d, rdn );

			} else
				add_reg ( d, rm );

			if ( rdn == 15 )
				write_pc ( d, false );

			return true;

		case 1:
			set_name ( d, "cmp" );
			add_reg ( d, rdn );
			add_reg ( d, rm );

			return true;

		case 2:
			set_name ( d, "mov" );
			add_reg ( d, rdn );
			add_reg ( d, rm );

			if ( rdn == 15 )
				write_pc ( d, rm == 14 );

			return true;

		default: {

			bool link = bits ( code, 7, 1 ) != 0;

			if ( link && bits ( code, 0, 3 ) )
				return false;

			set_name ( d, link ? "blx" : "bx" );
			add_reg ( d, rm );

			if ( link )
				set_flow ( d, flow::CALL );
			else
				write_pc ( d, rm == 14 );

			return true;

		}

	}

}

bool arm32::thumb_single ( draft& d, uint32_t code ) {

	uint32_t rt = bits ( code, 0, 3 );
	uint32_t rn = bits ( code, 3, 3 );

	switch ( bits ( code, 12, 4 ) ) {

		case 5: {

			static const char* const names [ 8 ] = { "str", "strh", "strb", "ldrsb", "ldr", "ldrh", "ldrb", "ldrsh" };

			set_name ( d, names [ bits ( code, 9, 3 ) ] );
			add_reg ( d, rt );
			add_memory_index ( d, rn, bits ( code, 6, 3 ), true, 0, 0, addressing::OFFSET );

			return true;

		}

		case 6:
		case 7: {

			bool byte = bits ( code, 12, 1 ) != 0;
			bool load = bits ( code, 11, 1 ) != 0;
			uint32_t imm5 = bits ( code, 6, 5 );

			set_name ( d, load ? ( byte ? "ldrb" : "ldr" ) : ( byte ? "strb" : "str" ) );
			add_reg ( d, rt );
			add_memory ( d, rn, true, byte ? imm5 : imm5 * 4, addressing::OFFSET );

			return true;

		}

		case 8:
			set_name ( d, bits ( code, 11, 1 ) ? "ldrh" : "strh" );
			add_reg ( d, rt );
			add_memory ( d, rn, true, bits ( code, 6, 5 ) * 2, addressing::OFFSET );

			return true;

		default:
			set_name ( d, bits ( code, 11, 1 ) ? "ldr" : "str" );
			add_reg ( d, bits ( code, 8, 3 ) );
			add_memory ( d, 13, true, bits ( code, 0, 8 ) * 4, addressing::OFFSET );

			return true;

	}

}

bool arm32::thumb_misc ( draft& d, uint32_t code ) {

	uint32_t op = bits ( code, 8, 4 );

	switch ( op ) {

		case 0:
			set_name ( d, bits ( code, 7, 1 ) ? "sub" : "add" );
			add_reg ( d, 13 );
			add_imm ( d, bits ( code, 0, 7 ) * 4 );

			return true;

		case 1:
		case 3:
		case 9:
		case 11: {

			uint32_t offset = ( bits ( code, 9, 1 ) << 6 ) | ( bits ( code, 3, 5 ) << 1 );

			set_name ( d, bits ( code, 11, 1 ) ? "cbnz" : "cbz" );
			add_reg ( d, bits ( code, 0, 3 ) );
			add_label ( d, d.pc + offset, false );
			d.ins.control = flow::BRANCH;
			d.cond = 14;

			return true;

		}

		case 2: {

			static const char* const names [ 4 ] = { "sxth", "sxtb", "uxth", "uxtb" };

			set_name ( d, names [ bits ( code, 6, 2 ) ] );
			add_reg ( d, bits ( code, 0, 3 ) );
			add_reg ( d, bits ( code, 3, 3 ) );

			return true;

		}

		case 4:
		case 5: {

			uint32_t list = bits ( code, 0, 8 ) | ( bits ( code, 8, 1 ) << 14 );

			if ( !list )
				return false;

			set_name ( d, "push" );
			add_list ( d, list );

			return true;

		}

		case 6: {

			uint32_t form = bits ( code, 5, 3 );

			d.cond = 14;

			if ( form == 2 ) {

				if ( bits ( code, 4, 1 ) != 1 || bits ( code, 0, 3 ) )
					return false;

				set_name ( d, "setend" );
				add_text ( d, bits ( code, 3, 1 ) ? "be" : "le" );

				return true;

			}

			if ( form == 3 && !bits ( code, 3, 1 ) )
				return cps ( d, bits ( code, 4, 1 ) ? 3 : 2, false, bits ( code, 0, 3 ), 0 );

			return false;

		}

		case 10: {

			static const char* const names [ 4 ] = { "rev", "rev16", nullptr, "revsh" };

			uint32_t form = bits ( code, 6, 2 );

			if ( form == 2 ) {

				set_name ( d, "hlt" );
				add_imm ( d, bits ( code, 0, 6 ) );

				return true;

			}

			set_name ( d, names [ form ] );
			add_reg ( d, bits ( code, 0, 3 ) );
			add_reg ( d, bits ( code, 3, 3 ) );

			return true;

		}

		case 12:
		case 13: {

			uint32_t list = bits ( code, 0, 8 ) | ( bits ( code, 8, 1 ) << 15 );

			if ( !list )
				return false;

			set_name ( d, "pop" );
			add_list ( d, list );

			if ( list & 0x8000 )
				load_pc ( d, 13 );

			return true;

		}

		case 14:
			set_name ( d, "bkpt" );
			add_imm ( d, bits ( code, 0, 8 ) );
			d.cond = 14;

			return true;

		case 15:
			return thumb_if_then ( d, code );

		default:
			return false;

	}

}

bool arm32::thumb_if_then ( draft& d, uint32_t code ) {

	uint32_t first = bits ( code, 4, 4 );
	uint32_t mask = bits ( code, 0, 4 );

	if ( !mask ) {

		hint ( d, first );

		return true;

	}

	if ( first == 15 || ( first == 14 && mask != 8 ) )
		return false;

	set_name ( d, "it" );
	d.cond = 14;

	uint32_t length = mask & 1 ? 4 : ( mask & 2 ? 3 : ( mask & 4 ? 2 : 1 ) );

	for ( uint32_t i = 1; i < length; i++ )
		append_letter ( d, ( ( mask >> ( 4 - i ) ) & 1 ) == ( first & 1 ) ? 't' : 'e' );

	add_cond ( d, first );
	d.starts_it = true;
	d.ins.it = static_cast < uint8_t > ( ( first << 4 ) | mask );

	return true;

}

bool arm32::thumb_wide ( draft& d, uint32_t code ) {

	uint32_t high = code >> 16;
	uint32_t op1 = bits ( high, 11, 2 );
	uint32_t op2 = bits ( high, 4, 7 );

	switch ( op1 ) {

		case 1:

			if ( ( op2 & 0x64 ) == 0x00 )
				return thumb_multiple ( d, code );

			if ( ( op2 & 0x64 ) == 0x04 )
				return thumb_dual ( d, code );

			if ( ( op2 & 0x60 ) == 0x20 )
				return thumb_shifted ( d, code );

			return thumb_coprocessor ( d, code );

		case 2:

			if ( bits ( code, 15, 1 ) )
				return thumb_branch ( d, code );

			return ( op2 & 0x20 ) ? thumb_plain ( d, code ) : thumb_modified ( d, code );

		case 3:

			if ( ( op2 & 0x71 ) == 0x00 )
				return thumb_store ( d, code );

			if ( ( op2 & 0x61 ) == 0x01 )
				return thumb_load ( d, code );

			if ( ( op2 & 0x71 ) == 0x10 )
				return neon_memory ( d, 0xF4000000u | ( code & 0x00FFFFFFu ) );

			if ( ( op2 & 0x70 ) == 0x20 )
				return thumb_register ( d, code );

			if ( ( op2 & 0x78 ) == 0x30 )
				return thumb_multiply ( d, code );

			if ( ( op2 & 0x78 ) == 0x38 )
				return thumb_long_multiply ( d, code );

			if ( op2 & 0x40 )
				return thumb_coprocessor ( d, code );

			return false;

		default:
			return false;

	}

}

bool arm32::thumb_multiple ( draft& d, uint32_t code ) {

	uint32_t high = code >> 16;
	uint32_t op = bits ( high, 7, 2 );
	bool w = bits ( high, 5, 1 ) != 0;
	bool load = bits ( high, 4, 1 ) != 0;
	uint32_t rn = bits ( high, 0, 4 );
	uint32_t list = bits ( code, 0, 16 );

	if ( op == 0 || op == 3 ) {

		if ( load ? list != 0xC000 : ( rn != 13 || ( list & 0xFFE0 ) != 0xC000 ) )
			return false;

		if ( load ) {

			set_name ( d, op == 0 ? "rfedb" : "rfeia" );
			add_reg ( d, rn ).writeback = w;
			set_flow ( d, flow::RETURN );

			return true;

		}

		set_name ( d, op == 0 ? "srsdb" : "srsia" );
		add_reg ( d, 13 ).writeback = w;
		add_imm ( d, bits ( code, 0, 5 ) );

		return true;

	}

	if ( !list || ( !load && ( list & 0xA000 ) ) )
		return false;

	if ( rn == 13 && w && bit_count ( list ) >= 2 && ( ( load && op == 1 ) || ( !load && op == 2 ) ) ) {

		set_name ( d, load ? "pop" : "push" );
		d.wide = true;
		add_list ( d, list );

	} else {

		set_name ( d, load ? ( op == 1 ? "ldm" : "ldmdb" ) : ( op == 1 ? "stm" : "stmdb" ) );
		d.wide = op == 1;
		add_reg ( d, rn ).writeback = w;
		add_list ( d, list );

	}

	if ( load && ( list & 0x8000 ) )
		load_pc ( d, rn );

	return true;

}

bool arm32::thumb_dual ( draft& d, uint32_t code ) {

	uint32_t high = code >> 16;
	uint32_t op1 = bits ( high, 7, 2 );
	uint32_t op2 = bits ( high, 4, 2 );
	uint32_t op3 = bits ( code, 4, 4 );
	uint32_t rn = bits ( high, 0, 4 );
	uint32_t rt = bits ( code, 12, 4 );
	uint32_t rd = bits ( code, 8, 4 );
	uint32_t imm8 = bits ( code, 0, 8 );

	if ( op1 == 0 && op2 == 0 ) {

		set_name ( d, "strex" );
		add_reg ( d, rd );
		add_reg ( d, rt );
		add_memory ( d, rn, true, imm8 * 4, addressing::OFFSET );

		return true;

	}

	if ( op1 == 0 && op2 == 1 ) {

		if ( rd != 15 )
			return false;

		set_name ( d, "ldrex" );
		add_reg ( d, rt );
		add_memory ( d, rn, true, imm8 * 4, addressing::OFFSET );

		return true;

	}

	if ( ( op1 & 2 ) || ( op2 & 2 ) ) {

		bool p = bits ( high, 8, 1 ) != 0;
		bool up = bits ( high, 7, 1 ) != 0;
		bool w = bits ( high, 5, 1 ) != 0;
		bool load = bits ( high, 4, 1 ) != 0;

		set_name ( d, load ? "ldrd" : "strd" );
		add_reg ( d, rt );
		add_reg ( d, rd );

		if ( rn == 15 && load && p && !w )
			add_literal ( d, up, imm8 * 4 );
		else
			add_memory ( d, rn, up, imm8 * 4, p ? ( w ? addressing::PRE : addressing::OFFSET ) : addressing::POST );

		return true;

	}

	uint32_t rs = bits ( code, 0, 4 );

	if ( op1 == 1 && op2 == 1 && op3 < 2 ) {

		if ( bits ( code, 8, 8 ) != 0xF0 )
			return false;

		set_name ( d, op3 ? "tbh" : "tbb" );

		operand& item = add_memory_index ( d, rn, rs, true, 0, op3, addressing::OFFSET );

		item.amount = static_cast < uint8_t > ( op3 );
		set_flow ( d, flow::JUMP );

		return true;

	}

	static const char* const stores [ 16 ] = { nullptr, nullptr, nullptr, nullptr, "strexb", "strexh", nullptr, "strexd", "stlb", "stlh", "stl", nullptr, "stlexb", "stlexh", "stlex", "stlexd" };
	static const char* const loads [ 16 ] = { nullptr, nullptr, nullptr, nullptr, "ldrexb", "ldrexh", nullptr, "ldrexd", "ldab", "ldah", "lda", nullptr, "ldaexb", "ldaexh", "ldaex", "ldaexd" };

	if ( op1 != 1 )
		return false;

	bool load = op2 == 1;
	const char* name = load ? loads [ op3 ] : stores [ op3 ];

	if ( !name )
		return false;

	set_name ( d, name );

	bool exclusive = op3 < 8 || op3 >= 12;
	bool pair = op3 == 7 || op3 == 15;

	if ( ( !pair && rd != 15 ) || ( ( load || !exclusive ) && rs != 15 ) )
		return false;

	if ( !load && exclusive )
		add_reg ( d, rs );

	add_reg ( d, rt );

	if ( pair )
		add_reg ( d, rd );

	add_memory ( d, rn, true, 0, addressing::OFFSET );

	return true;

}

bool arm32::thumb_shifted ( draft& d, uint32_t code ) {

	uint32_t high = code >> 16;
	uint32_t op = bits ( high, 5, 4 );
	bool s = bits ( high, 4, 1 ) != 0;
	uint32_t rn = bits ( high, 0, 4 );
	uint32_t rd = bits ( code, 8, 4 );
	uint32_t type = bits ( code, 4, 2 );
	uint32_t rm = bits ( code, 0, 4 );
	uint32_t imm5 = ( bits ( code, 12, 3 ) << 2 ) | bits ( code, 6, 2 );

	if ( op == 2 && bits ( code, 15, 1 ) )
		return false;

	auto compare = [ & ] ( const char* name ) {

		set_name ( d, name );
		d.wide = true;
		add_reg ( d, rn );
		add_shifted ( d, rm, type, imm5 );

		return true;

	};

	auto binary = [ & ] ( const char* name, bool wide ) {

		set_name ( d, name );
		d.ins.flags = s;
		d.wide = wide;
		add_reg ( d, rd );
		add_reg ( d, rn );
		add_shifted ( d, rm, type, imm5 );

		if ( rd == 15 )
			write_pc ( d, false );

		return true;

	};

	switch ( op ) {

		case 0:
			return rd == 15 && s ? compare ( "tst" ) : binary ( "and", true );

		case 1:
			return binary ( "bic", true );

		case 2:

			if ( rn == 15 ) {

				static const char* const names [ 4 ] = { "lsl", "lsr", "asr", "ror" };

				shift modifier = shift::NONE;
				uint32_t amount = 0;

				decode_shift ( type, imm5, modifier, amount );
				d.ins.flags = s;
				add_reg ( d, rd );
				add_reg ( d, rm );

				if ( modifier == shift::NONE ) {

					set_name ( d, "mov" );
					d.wide = true;

				} else if ( modifier == shift::RRX )
					set_name ( d, "rrx" );
				else {

					set_name ( d, names [ type ] );
					d.wide = true;
					add_imm ( d, amount );

				}

				return true;

			}

			return binary ( "orr", true );

		case 3:

			if ( rn == 15 ) {

				set_name ( d, "mvn" );
				d.ins.flags = s;
				d.wide = true;
				add_reg ( d, rd );
				add_shifted ( d, rm, type, imm5 );

				return true;

			}

			return binary ( "orn", false );

		case 4:
			return rd == 15 && s ? compare ( "teq" ) : binary ( "eor", true );

		case 6: {

			if ( s || ( type & 1 ) )
				return false;

			bool tb = ( type & 2 ) != 0;

			set_name ( d, tb ? "pkhtb" : "pkhbt" );
			add_reg ( d, rd );
			add_reg ( d, rn );
			add_shifted ( d, rm, type, imm5 );

			return true;

		}

		case 8:
			return rd == 15 && s ? compare ( "cmn" ) : binary ( "add", true );

		case 10:
			return binary ( "adc", true );

		case 11:
			return binary ( "sbc", true );

		case 13:
			return rd == 15 && s ? compare ( "cmp" ) : binary ( "sub", true );

		case 14:
			return binary ( "rsb", false );

		default:
			return false;

	}

}

bool arm32::thumb_modified ( draft& d, uint32_t code ) {

	uint32_t high = code >> 16;
	uint32_t op = bits ( high, 5, 4 );
	bool s = bits ( high, 4, 1 ) != 0;
	uint32_t rn = bits ( high, 0, 4 );
	uint32_t rd = bits ( code, 8, 4 );
	uint32_t imm12 = ( bits ( high, 10, 1 ) << 11 ) | ( bits ( code, 12, 3 ) << 8 ) | bits ( code, 0, 8 );
	uint32_t value = 0;

	expand_thumb ( imm12, value );

	auto compare = [ & ] ( const char* name ) {

		set_name ( d, name );
		d.wide = true;
		add_reg ( d, rn );
		add_imm ( d, value );

		return true;

	};

	auto binary = [ & ] ( const char* name, bool wide ) {

		set_name ( d, name );
		d.ins.flags = s;
		d.wide = wide;
		add_reg ( d, rd );
		add_reg ( d, rn );
		add_imm ( d, value );

		return true;

	};

	auto move = [ & ] ( const char* name, bool wide ) {

		set_name ( d, name );
		d.ins.flags = s;
		d.wide = wide;
		add_reg ( d, rd );
		add_imm ( d, value );

		return true;

	};

	switch ( op ) {

		case 0:
			return rd == 15 && s ? compare ( "tst" ) : binary ( "and", false );

		case 1:
			return binary ( "bic", false );

		case 2:
			return rn == 15 ? move ( "mov", true ) : binary ( "orr", false );

		case 3:
			return rn == 15 ? move ( "mvn", false ) : binary ( "orn", false );

		case 4:
			return rd == 15 && s ? compare ( "teq" ) : binary ( "eor", false );

		case 8:
			return rd == 15 && s ? compare ( "cmn" ) : binary ( "add", true );

		case 10:
			return binary ( "adc", false );

		case 11:
			return binary ( "sbc", false );

		case 13:
			return rd == 15 && s ? compare ( "cmp" ) : binary ( "sub", true );

		case 14:
			return binary ( "rsb", true );

		default:
			return false;

	}

}

bool arm32::thumb_plain ( draft& d, uint32_t code ) {

	uint32_t high = code >> 16;
	uint32_t op = bits ( high, 4, 5 );
	uint32_t rn = bits ( high, 0, 4 );
	uint32_t rd = bits ( code, 8, 4 );
	uint32_t imm12 = ( bits ( high, 10, 1 ) << 11 ) | ( bits ( code, 12, 3 ) << 8 ) | bits ( code, 0, 8 );
	uint32_t lsb = ( bits ( code, 12, 3 ) << 2 ) | bits ( code, 6, 2 );
	uint32_t field = bits ( code, 0, 5 );

	switch ( op ) {

		case 0:
		case 10:

			if ( rn == 15 ) {

				set_name ( d, "adr" );
				d.wide = true;
				add_reg ( d, rd );
				add_literal ( d, op == 0, imm12 );

				return true;

			}

			set_name ( d, op == 0 ? "addw" : "subw" );
			add_reg ( d, rd );
			add_reg ( d, rn );
			add_imm ( d, imm12 );

			return true;

		case 4:
		case 12:
			set_name ( d, op == 4 ? "movw" : "movt" );
			add_reg ( d, rd );
			add_imm ( d, ( rn << 12 ) | imm12 );

			return true;

		case 16:
		case 18:
		case 24:
		case 26: {

			bool usat = op >= 24;

			if ( op & 2 && !lsb ) {

				set_name ( d, usat ? "usat16" : "ssat16" );
				add_reg ( d, rd );
				add_imm ( d, usat ? bits ( code, 0, 4 ) : bits ( code, 0, 4 ) + 1 );
				add_reg ( d, rn );

				return true;

			}

			set_name ( d, usat ? "usat" : "ssat" );
			add_reg ( d, rd );
			add_imm ( d, usat ? field : field + 1 );
			add_shifted ( d, rn, op & 2 ? 2 : 0, lsb );

			return true;

		}

		case 20:
		case 28:
			set_name ( d, op == 20 ? "sbfx" : "ubfx" );
			add_reg ( d, rd );
			add_reg ( d, rn );
			add_imm ( d, lsb );
			add_imm ( d, field + 1 );

			return true;

		case 22:

			if ( field < lsb )
				lsb = field;

			set_name ( d, rn == 15 ? "bfc" : "bfi" );
			add_reg ( d, rd );

			if ( rn != 15 )
				add_reg ( d, rn );

			add_imm ( d, lsb );
			add_imm ( d, field - lsb + 1 );

			return true;

		default:
			return false;

	}

}

bool arm32::thumb_branch ( draft& d, uint32_t code ) {

	uint32_t high = code >> 16;
	uint32_t op1 = bits ( code, 12, 3 );
	uint32_t op = bits ( high, 4, 7 );
	uint32_t s = bits ( high, 10, 1 );
	uint32_t j1 = bits ( code, 13, 1 );
	uint32_t j2 = bits ( code, 11, 1 );

	if ( ( op1 & 5 ) == 0 ) {

		if ( ( op & 0x38 ) != 0x38 ) {

			uint32_t offset = ( s << 20 ) | ( j2 << 19 ) | ( j1 << 18 ) | ( bits ( high, 0, 6 ) << 12 ) | ( bits ( code, 0, 11 ) << 1 );

			if ( !d.in_it )
				d.cond = bits ( high, 6, 4 );

			set_name ( d, "b" );
			d.wide = true;
			branch_to ( d, d.pc + static_cast < uint64_t > ( sign_extend ( offset, 21 ) ), false );

			return true;

		}

		if ( op == 0x7F && op1 == 2 ) {

			set_name ( d, "udf" );
			d.wide = true;
			d.cond = 14;
			add_imm ( d, ( bits ( high, 0, 4 ) << 12 ) | bits ( code, 0, 12 ) );
			set_flow ( d, flow::STOP );

			return true;

		}

		if ( op1 != 0 )
			return false;

		return thumb_control ( d, code );

	}

	uint32_t i1 = ( j1 ^ s ) ^ 1;
	uint32_t i2 = ( j2 ^ s ) ^ 1;
	uint32_t offset = ( s << 24 ) | ( i1 << 23 ) | ( i2 << 22 ) | ( bits ( high, 0, 10 ) << 12 ) | ( bits ( code, 0, 11 ) << 1 );
	int64_t delta = sign_extend ( offset, 25 );

	if ( ( op1 & 5 ) == 1 ) {

		set_name ( d, "b" );
		d.wide = true;
		branch_to ( d, d.pc + static_cast < uint64_t > ( delta ), false );

		return true;

	}

	if ( ( op1 & 5 ) == 4 ) {

		if ( code & 1 )
			return false;

		set_name ( d, "blx" );
		branch_to ( d, ( d.pc & ~3ull ) + static_cast < uint64_t > ( delta ), true );

		return true;

	}

	set_name ( d, "bl" );
	branch_to ( d, d.pc + static_cast < uint64_t > ( delta ), true );

	return true;

}

bool arm32::thumb_control ( draft& d, uint32_t code ) {

	uint32_t high = code >> 16;
	uint32_t op = bits ( high, 4, 7 );
	uint32_t rn = bits ( high, 0, 4 );
	uint32_t r = bits ( high, 4, 1 );

	switch ( op ) {

		case 0x38:
		case 0x39:

			set_name ( d, "msr" );

			if ( bits ( code, 5, 1 ) ) {

				const char* name = banked_name ( r, ( bits ( code, 4, 1 ) << 4 ) | bits ( code, 8, 4 ) );

				if ( !name )
					return false;

				add_text ( d, name );

			} else {

				if ( !r && !bits ( code, 8, 4 ) )
					return false;

				add_text ( d, status_name ( r, bits ( code, 8, 4 ) ) );

			}

			add_reg ( d, rn );

			return true;

		case 0x3A:

			if ( !bits ( code, 8, 3 ) ) {

				uint32_t value = bits ( code, 0, 8 );

				hint ( d, value );
				d.wide = ( value & 0xF0 ) != 0xF0;

				return true;

			}

			d.cond = 14;

			if ( !cps ( d, bits ( code, 9, 2 ), bits ( code, 8, 1 ) != 0, bits ( code, 5, 3 ), bits ( code, 0, 5 ) ) )
				return false;

			d.wide = bits ( code, 9, 2 ) >= 2 && !bits ( code, 8, 1 );

			return true;

		case 0x3B:

			switch ( bits ( code, 4, 4 ) ) {

				case 2:
					set_name ( d, "clrex" );

					return true;

				case 4:
					barrier ( d, 0, bits ( code, 0, 4 ) );

					return true;

				case 5:
					barrier ( d, 1, bits ( code, 0, 4 ) );

					return true;

				case 6:
					barrier ( d, 2, bits ( code, 0, 4 ) );

					return true;

				default:
					return false;

			}

		case 0x3C:
			set_name ( d, "bxj" );
			add_reg ( d, rn );
			write_pc ( d, false );

			return true;

		case 0x3D: {

			uint32_t imm8 = bits ( code, 0, 8 );

			if ( !imm8 )
				set_name ( d, "eret" );
			else {

				set_name ( d, "sub" );
				d.ins.flags = true;
				add_reg ( d, 15 );
				add_reg ( d, 14 );
				add_imm ( d, imm8 );

			}

			set_flow ( d, flow::RETURN );

			return true;

		}

		case 0x3E:
		case 0x3F: {

			uint32_t rd = bits ( code, 8, 4 );

			set_name ( d, "mrs" );
			add_reg ( d, rd );

			if ( bits ( code, 5, 1 ) ) {

				const char* name = banked_name ( r, ( bits ( code, 4, 1 ) << 4 ) | rn );

				if ( !name )
					return false;

				add_text ( d, name );

			} else
				add_text ( d, r ? "spsr" : "apsr" );

			return true;

		}

		case 0x7E:
			d.cond = 14;
			set_name ( d, "hvc" );
			add_imm ( d, ( rn << 12 ) | bits ( code, 0, 12 ) );

			return true;

		case 0x7F:
			set_name ( d, "smc" );
			add_imm ( d, rn );

			return true;

		default:
			return false;

	}

}

bool arm32::thumb_store ( draft& d, uint32_t code ) {

	static const char* const names [ 3 ] = { "strb", "strh", "str" };
	static const char* const users [ 3 ] = { "strbt", "strht", "strt" };

	uint32_t high = code >> 16;
	uint32_t size = bits ( high, 5, 2 );
	uint32_t rn = bits ( high, 0, 4 );
	uint32_t rt = bits ( code, 12, 4 );

	if ( size == 3 || rn == 15 )
		return false;

	if ( bits ( high, 7, 1 ) ) {

		set_name ( d, names [ size ] );
		d.wide = true;
		add_reg ( d, rt );
		add_memory ( d, rn, true, bits ( code, 0, 12 ), addressing::OFFSET );

		return true;

	}

	if ( bits ( code, 11, 1 ) ) {

		uint32_t puw = bits ( code, 8, 3 );
		uint32_t imm8 = bits ( code, 0, 8 );
		bool up = ( puw & 2 ) != 0;

		if ( puw == 6 ) {

			set_name ( d, users [ size ] );
			add_reg ( d, rt );
			add_memory ( d, rn, true, imm8, addressing::OFFSET );

			return true;

		}

		if ( puw == 4 ) {

			set_name ( d, names [ size ] );
			add_reg ( d, rt );
			add_memory ( d, rn, false, imm8, addressing::OFFSET );

			return true;

		}

		if ( !( puw & 1 ) )
			return false;

		set_name ( d, names [ size ] );
		add_reg ( d, rt );
		add_memory ( d, rn, up, imm8, puw & 4 ? addressing::PRE : addressing::POST );

		return true;

	}

	if ( bits ( code, 6, 6 ) )
		return false;

	set_name ( d, names [ size ] );
	d.wide = true;
	add_reg ( d, rt );
	add_memory_index ( d, rn, bits ( code, 0, 4 ), true, 0, bits ( code, 4, 2 ), addressing::OFFSET );

	return true;

}

bool arm32::thumb_load ( draft& d, uint32_t code ) {

	static const char* const names [ 2 ] [ 3 ] = { { "ldrb", "ldrh", "ldr" }, { "ldrsb", "ldrsh", nullptr } };
	static const char* const users [ 2 ] [ 3 ] = { { "ldrbt", "ldrht", "ldrt" }, { "ldrsbt", "ldrsht", nullptr } };
	static const char* const hints [ 2 ] [ 2 ] = { { "pld", "pldw" }, { "pli", nullptr } };

	uint32_t high = code >> 16;
	uint32_t sign = bits ( high, 8, 1 );
	uint32_t size = bits ( high, 5, 2 );
	uint32_t rn = bits ( high, 0, 4 );
	uint32_t rt = bits ( code, 12, 4 );
	bool hinted = rt == 15 && size < 2;

	if ( size == 3 || !names [ sign ] [ size ] )
		return false;

	auto start = [ & ] ( bool wide ) {

		if ( hinted ) {

			if ( !hints [ sign ] [ size ] )
				return false;

			set_name ( d, hints [ sign ] [ size ] );

			return true;

		}

		set_name ( d, names [ sign ] [ size ] );
		d.wide = wide;
		add_reg ( d, rt );

		return true;

	};

	if ( rn == 15 ) {

		if ( hinted && size == 1 )
			return false;

		if ( !start ( true ) )
			return false;

		add_literal ( d, bits ( high, 7, 1 ) != 0, bits ( code, 0, 12 ) );

		if ( rt == 15 && size == 2 )
			write_pc ( d, false );

		return true;

	}

	if ( bits ( high, 7, 1 ) ) {

		if ( !start ( true ) )
			return false;

		add_memory ( d, rn, true, bits ( code, 0, 12 ), addressing::OFFSET );

		if ( rt == 15 && size == 2 )
			load_pc ( d, rn );

		return true;

	}

	if ( bits ( code, 11, 1 ) ) {

		uint32_t puw = bits ( code, 8, 3 );
		uint32_t imm8 = bits ( code, 0, 8 );

		if ( puw == 6 ) {

			if ( hinted || !users [ sign ] [ size ] )
				return false;

			set_name ( d, users [ sign ] [ size ] );
			add_reg ( d, rt );
			add_memory ( d, rn, true, imm8, addressing::OFFSET );

			return true;

		}

		if ( puw == 4 ) {

			if ( !start ( false ) )
				return false;

			add_memory ( d, rn, false, imm8, addressing::OFFSET );

			if ( rt == 15 && size == 2 )
				load_pc ( d, rn );

			return true;

		}

		if ( !( puw & 1 ) || hinted )
			return false;

		start ( false );
		add_memory ( d, rn, ( puw & 2 ) != 0, imm8, puw & 4 ? addressing::PRE : addressing::POST );

		if ( rt == 15 && size == 2 )
			load_pc ( d, rn );

		return true;

	}

	if ( bits ( code, 6, 6 ) )
		return false;

	if ( !start ( true ) )
		return false;

	add_memory_index ( d, rn, bits ( code, 0, 4 ), true, 0, bits ( code, 4, 2 ), addressing::OFFSET );

	if ( rt == 15 && size == 2 )
		load_pc ( d, rn );

	return true;

}

bool arm32::thumb_register ( draft& d, uint32_t code ) {

	uint32_t high = code >> 16;
	uint32_t op1 = bits ( high, 4, 4 );
	uint32_t op2 = bits ( code, 4, 4 );
	uint32_t rn = bits ( high, 0, 4 );
	uint32_t rd = bits ( code, 8, 4 );
	uint32_t rm = bits ( code, 0, 4 );

	if ( bits ( code, 12, 4 ) != 15 )
		return false;

	if ( !( op1 & 8 ) ) {

		if ( op2 == 0 ) {

			static const char* const names [ 4 ] = { "lsl", "lsr", "asr", "ror" };

			set_name ( d, names [ op1 >> 1 ] );
			d.ins.flags = op1 & 1;
			d.wide = true;
			add_reg ( d, rd );
			add_reg ( d, rn );
			add_reg ( d, rm );

			return true;

		}

		if ( ( op2 & 8 ) && op1 < 6 ) {

			static const uint32_t forms [ 6 ] = { 2, 5, 0, 3, 1, 4 };

			uint32_t form = forms [ op1 ];

			extend ( d, form, rd, rn, rm, bits ( code, 4, 2 ) );
			d.wide = rn == 15 && form != 0 && form != 3;

			return true;

		}

		return false;

	}

	if ( !( op2 & 8 ) ) {

		static const uint32_t ops [ 8 ] = { 4, 0, 1, 9, 5, 3, 2, 9 };

		uint32_t kind_of = bits ( code, 4, 2 );

		if ( kind_of == 3 || !parallel ( d, bits ( code, 6, 1 ) * 3 + kind_of, ops [ op1 & 7 ] ) )
			return false;

		add_reg ( d, rd );
		add_reg ( d, rn );
		add_reg ( d, rm );

		return true;

	}

	if ( ( op1 & 0xC ) == 8 && ( op2 & 0xC ) == 8 ) {

		uint32_t a = op1 & 3;
		uint32_t b = op2 & 3;

		if ( a == 0 ) {

			static const char* const names [ 4 ] = { "qadd", "qdadd", "qsub", "qdsub" };

			set_name ( d, names [ b ] );
			add_reg ( d, rd );
			add_reg ( d, rm );
			add_reg ( d, rn );

			return true;

		}

		if ( a == 1 ) {

			static const char* const names [ 4 ] = { "rev", "rev16", "rbit", "revsh" };

			set_name ( d, names [ b ] );
			d.wide = b != 2;
			add_reg ( d, rd );
			add_reg ( d, rm );

			return true;

		}

		if ( a == 2 && b == 0 ) {

			set_name ( d, "sel" );
			add_reg ( d, rd );
			add_reg ( d, rn );
			add_reg ( d, rm );

			return true;

		}

		if ( a == 3 && b == 0 ) {

			set_name ( d, "clz" );
			add_reg ( d, rd );
			add_reg ( d, rm );

			return true;

		}

	}

	return false;

}

bool arm32::thumb_multiply ( draft& d, uint32_t code ) {

	uint32_t high = code >> 16;
	uint32_t op1 = bits ( high, 4, 3 );
	uint32_t op2 = bits ( code, 4, 2 );
	uint32_t rn = bits ( high, 0, 4 );
	uint32_t ra = bits ( code, 12, 4 );
	uint32_t rd = bits ( code, 8, 4 );
	uint32_t rm = bits ( code, 0, 4 );
	bool accumulate = ra != 15;

	auto finish = [ & ] ( bool with_accumulator ) {

		add_reg ( d, rd );
		add_reg ( d, rn );
		add_reg ( d, rm );

		if ( with_accumulator )
			add_reg ( d, ra );

		return true;

	};

	auto flagged = [ & ] ( const char* plain, const char* summed, char letter ) {

		if ( op2 > 1 )
			return false;

		set_name ( d, accumulate || !plain ? summed : plain );

		if ( op2 & 1 )
			append_letter ( d, letter );

		return finish ( accumulate || !plain );

	};

	switch ( op1 ) {

		case 0:

			if ( op2 == 0 ) {

				set_name ( d, accumulate ? "mla" : "mul" );

				return finish ( accumulate );

			}

			if ( op2 == 1 ) {

				set_name ( d, "mls" );

				return finish ( true );

			}

			return false;

		case 1:
			set_name ( d, accumulate ? "smla" : "smul" );
			append_letter ( d, bits ( code, 5, 1 ) ? 't' : 'b' );
			append_letter ( d, bits ( code, 4, 1 ) ? 't' : 'b' );

			return finish ( accumulate );

		case 2:
			return flagged ( "smuad", "smlad", 'x' );

		case 3:

			if ( op2 > 1 )
				return false;

			set_name ( d, accumulate ? "smlaw" : "smulw" );
			append_letter ( d, op2 ? 't' : 'b' );

			return finish ( accumulate );

		case 4:
			return flagged ( "smusd", "smlsd", 'x' );

		case 5:
			return flagged ( "smmul", "smmla", 'r' );

		case 6:
			return flagged ( nullptr, "smmls", 'r' );

		default:

			if ( op2 )
				return false;

			set_name ( d, accumulate ? "usada8" : "usad8" );

			return finish ( accumulate );

	}

}

bool arm32::thumb_long_multiply ( draft& d, uint32_t code ) {

	uint32_t high = code >> 16;
	uint32_t op1 = bits ( high, 4, 3 );
	uint32_t op2 = bits ( code, 4, 4 );
	uint32_t rn = bits ( high, 0, 4 );
	uint32_t low = bits ( code, 12, 4 );
	uint32_t top = bits ( code, 8, 4 );
	uint32_t rm = bits ( code, 0, 4 );

	auto quad = [ & ] ( const char* name ) {

		set_name ( d, name );
		add_reg ( d, low );
		add_reg ( d, top );
		add_reg ( d, rn );
		add_reg ( d, rm );

		return true;

	};

	switch ( op1 ) {

		case 0:
			return op2 == 0 && quad ( "smull" );

		case 1:
		case 3:

			if ( op2 != 15 || low != 15 )
				return false;

			set_name ( d, op1 == 1 ? "sdiv" : "udiv" );
			add_reg ( d, top );
			add_reg ( d, rn );
			add_reg ( d, rm );

			return true;

		case 2:
			return op2 == 0 && quad ( "umull" );

		case 4:

			if ( op2 == 0 )
				return quad ( "smlal" );

			if ( ( op2 & 0xC ) == 8 ) {

				quad ( "smlal" );
				append_letter ( d, op2 & 2 ? 't' : 'b' );
				append_letter ( d, op2 & 1 ? 't' : 'b' );

				return true;

			}

			if ( ( op2 & 0xE ) == 0xC ) {

				quad ( "smlald" );

				if ( op2 & 1 )
					append_letter ( d, 'x' );

				return true;

			}

			return false;

		case 5:

			if ( ( op2 & 0xE ) == 0xC ) {

				quad ( "smlsld" );

				if ( op2 & 1 )
					append_letter ( d, 'x' );

				return true;

			}

			return false;

		case 6:

			if ( op2 == 0 )
				return quad ( "umlal" );

			if ( op2 == 6 )
				return quad ( "umaal" );

			return false;

		default:
			return false;

	}

}

bool arm32::thumb_coprocessor ( draft& d, uint32_t code ) {

	uint32_t high = code >> 16;
	bool two = bits ( high, 12, 1 ) != 0;
	uint32_t coproc = bits ( code, 8, 4 );

	if ( ( high & 0xEF00 ) == 0xEF00 )
		return neon_data ( d, 0xF2000000u | ( bits ( high, 12, 1 ) << 24 ) | ( code & 0x00FFFFFFu ) );

	uint32_t arm = ( code & 0x0FFFFFFFu ) | ( two ? 0xF0000000u : 0xE0000000u );

	if ( ( coproc & 14 ) == 10 )
		return two ? vector_extra ( d, arm ) : vector_arm ( d, arm );

	return coprocessor ( d, arm, two );

}
