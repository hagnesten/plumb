#include "arm32/decoder/decoder.h"
#include "arm32/thumb/thumb.h"
#include "arm32/vector/vector.h"

const char* const arm32::conditions [ 16 ] = { "eq", "ne", "hs", "lo", "mi", "pl", "vs", "vc", "hi", "ls", "ge", "lt", "gt", "le", "al", "nv" };

uint32_t arm32::bits ( uint32_t code, int32_t low, int32_t width ) {

	return width >= 32 ? code >> low : ( code >> low ) & ( ( 1u << width ) - 1 );

}

int64_t arm32::sign_extend ( uint64_t value, int32_t width ) {

	int32_t shift = 64 - width;

	return static_cast < int64_t > ( value << shift ) >> shift;

}

uint32_t arm32::rotate_right ( uint32_t value, uint32_t amount ) {

	amount &= 31;

	return amount ? ( value >> amount ) | ( value << ( 32 - amount ) ) : value;

}

uint32_t arm32::bit_count ( uint32_t value ) {

	uint32_t count = 0;

	for ( ; value; value &= value - 1 )
		count++;

	return count;

}

uint32_t arm32::expand_arm ( uint32_t imm12 ) {

	return rotate_right ( imm12 & 0xFF, ( imm12 >> 8 ) * 2 );

}

bool arm32::canonical_arm ( uint32_t imm12 ) {

	uint32_t value = expand_arm ( imm12 );
	uint32_t rotate = 0;

	auto trailing = [ ] ( uint32_t v ) {

		uint32_t count = 0;

		if ( !v )
			return 32u;

		while ( !( v & 1 ) ) {

			v >>= 1;
			count++;

		}

		return count;

	};

	if ( value & ~0xFFu ) {

		uint32_t amount = trailing ( value ) & ~1u;

		rotate = ( 32 - amount ) & 31;

		if ( rotate_right ( value, amount ) & ~0xFFu ) {

			if ( value & 63 ) {

				uint32_t second = trailing ( value & ~63u ) & ~1u;

				if ( !( rotate_right ( value, second ) & ~0xFFu ) )
					rotate = ( 32 - second ) & 31;

			}

		}

	}

	uint32_t encoded = rotate_right ( value, ( 32 - rotate ) & 31 ) | ( ( rotate >> 1 ) << 8 );

	return encoded == imm12;

}

bool arm32::expand_thumb ( uint32_t imm12, uint32_t& value ) {

	uint32_t imm8 = imm12 & 0xFF;

	if ( !( imm12 & 0xC00 ) ) {

		switch ( bits ( imm12, 8, 2 ) ) {

			case 0:
				value = imm8;

				break;

			case 1:
				value = ( imm8 << 16 ) | imm8;

				break;

			case 2:
				value = ( imm8 << 24 ) | ( imm8 << 8 );

				break;

			default:
				value = imm8 * 0x01010101u;

				break;

		}

		return true;

	}

	value = rotate_right ( 0x80 | ( imm12 & 0x7F ), bits ( imm12, 7, 5 ) );

	return true;

}

void arm32::set_name ( draft& d, const char* text ) {

	int32_t i = 0;

	for ( ; text [ i ] && i < 15; i++ )
		d.ins.name [ i ] = text [ i ];

	d.ins.name [ i ] = 0;

}

void arm32::append_name ( draft& d, const char* text ) {

	int32_t i = 0;

	while ( d.ins.name [ i ] )
		i++;

	for ( ; *text && i < 15; text++ )
		d.ins.name [ i++ ] = *text;

	d.ins.name [ i ] = 0;

}

void arm32::append_letter ( draft& d, char letter ) {

	char text [ 2 ] = { letter, 0 };

	append_name ( d, text );

}

void arm32::set_suffix ( draft& d, const char* text ) {

	int32_t i = 0;

	for ( ; text [ i ] && i < 15; i++ )
		d.suffix [ i ] = text [ i ];

	d.suffix [ i ] = 0;

}

void arm32::append_suffix ( draft& d, const char* text ) {

	int32_t i = 0;

	while ( d.suffix [ i ] )
		i++;

	for ( ; *text && i < 15; text++ )
		d.suffix [ i++ ] = *text;

	d.suffix [ i ] = 0;

}

void arm32::set_type ( draft& d, char letter, uint32_t size ) {

	d.suffix [ 0 ] = 0;
	append_type ( d, letter, size );

}

void arm32::append_type ( draft& d, char letter, uint32_t size ) {

	char text [ 8 ];
	int32_t i = 0;

	text [ i++ ] = '.';

	if ( letter )
		text [ i++ ] = letter;

	if ( size >= 10 )
		text [ i++ ] = static_cast < char > ( '0' + size / 10 );

	text [ i++ ] = static_cast < char > ( '0' + size % 10 );
	text [ i ] = 0;
	append_suffix ( d, text );

}

void arm32::compose ( draft& d ) {

	char text [ 24 ];
	int32_t length = 0;

	auto put = [ & ] ( const char* part ) {

		while ( *part && length < 23 )
			text [ length++ ] = *part++;

	};

	put ( d.ins.name );

	if ( d.ins.flags )
		put ( "s" );

	if ( d.cond < 14 )
		put ( conditions [ d.cond ] );

	if ( d.wide )
		put ( ".w" );

	put ( d.suffix );
	text [ length ] = 0;

	for ( int32_t i = 0; i <= length; i++ )
		d.ins.name [ i ] = text [ i ];

}

arm32::operand& arm32::add ( draft& d, kind type ) {

	operand& item = d.ins.operands [ d.ins.count < 6 ? d.ins.count++ : 5 ];

	item = operand ( );
	item.type = type;

	return item;

}

arm32::operand& arm32::add_reg ( draft& d, uint32_t number ) {

	operand& item = add ( d, kind::REG );

	item.size = bank::R;
	item.reg = static_cast < uint8_t > ( number & 15 );

	return item;

}

void arm32::decode_shift ( uint32_t type, uint32_t imm5, shift& modifier, uint32_t& amount ) {

	amount = imm5;

	switch ( type & 3 ) {

		case 0:
			modifier = imm5 ? shift::LSL : shift::NONE;

			break;

		case 1:
			modifier = shift::LSR;
			amount = imm5 ? imm5 : 32;

			break;

		case 2:
			modifier = shift::ASR;
			amount = imm5 ? imm5 : 32;

			break;

		default:
			modifier = imm5 ? shift::ROR : shift::RRX;

			break;

	}

}

arm32::operand& arm32::add_shifted ( draft& d, uint32_t rm, uint32_t type, uint32_t imm5 ) {

	operand& item = add_reg ( d, rm );
	uint32_t amount = 0;

	decode_shift ( type, imm5, item.modifier, amount );
	item.amount = static_cast < uint8_t > ( amount );

	return item;

}

arm32::operand& arm32::add_shifted_register ( draft& d, uint32_t rm, uint32_t type, uint32_t rs ) {

	static const shift kinds [ 4 ] = { shift::LSL, shift::LSR, shift::ASR, shift::ROR };

	operand& item = add_reg ( d, rm );

	item.modifier = kinds [ type & 3 ];
	item.shift_register = true;
	item.shift_reg = static_cast < uint8_t > ( rs & 15 );

	return item;

}

arm32::operand& arm32::add_imm ( draft& d, int64_t value, bool plain ) {

	operand& item = add ( d, kind::IMM );

	item.value = value;
	item.plain = plain;

	return item;

}

arm32::operand& arm32::add_float ( draft& d, uint32_t imm8 ) {

	operand& item = add ( d, kind::FLOAT );

	item.value = imm8 & 0xFF;

	return item;

}

arm32::operand& arm32::add_list ( draft& d, uint32_t mask ) {

	operand& item = add ( d, kind::LIST );

	item.mask = static_cast < uint16_t > ( mask );
	item.count = static_cast < uint8_t > ( bit_count ( mask & 0xFFFF ) );

	return item;

}

arm32::operand& arm32::add_label ( draft& d, uint64_t target, bool reference ) {

	operand& item = add ( d, kind::LABEL );

	item.value = static_cast < int64_t > ( target & 0xFFFFFFFFull );
	item.reference = reference;

	return item;

}

arm32::operand& arm32::add_cond ( draft& d, uint32_t cond ) {

	operand& item = add ( d, kind::COND );

	item.value = cond & 15;

	return item;

}

arm32::operand& arm32::add_text ( draft& d, const char* text ) {

	operand& item = add ( d, kind::NAME );

	item.text = text;

	return item;

}

arm32::operand& arm32::add_fp ( draft& d, bank size, uint32_t number ) {

	operand& item = add ( d, kind::FP );

	item.size = size;
	item.reg = static_cast < uint8_t > ( number & 31 );

	return item;

}

arm32::operand& arm32::add_scalar ( draft& d, uint32_t number, uint32_t lane ) {

	operand& item = add ( d, kind::SCALAR );

	item.size = bank::D;
	item.reg = static_cast < uint8_t > ( number & 31 );
	item.lane = static_cast < uint8_t > ( lane );

	return item;

}

arm32::operand& arm32::add_vector_list ( draft& d, bank size, uint32_t first, uint32_t count, uint32_t stride ) {

	operand& item = add ( d, kind::VLIST );

	item.size = size;
	item.reg = static_cast < uint8_t > ( first );
	item.count = static_cast < uint8_t > ( count );
	item.stride = static_cast < uint8_t > ( stride );

	return item;

}

arm32::operand& arm32::add_memory ( draft& d, uint32_t rn, bool up, uint32_t offset, addressing mode ) {

	operand& item = add ( d, kind::MEM );

	item.size = bank::R;
	item.reg = static_cast < uint8_t > ( rn & 15 );
	item.mode = mode;
	item.value = up ? static_cast < int64_t > ( offset ) : -static_cast < int64_t > ( offset );
	item.negative_zero = !up && !offset;

	return item;

}

arm32::operand& arm32::add_memory_index ( draft& d, uint32_t rn, uint32_t rm, bool up, uint32_t type, uint32_t imm5, addressing mode ) {

	operand& item = add ( d, kind::MEM );
	uint32_t amount = 0;

	item.size = bank::R;
	item.reg = static_cast < uint8_t > ( rn & 15 );
	item.mode = mode;
	item.has_index = true;
	item.index = static_cast < uint8_t > ( rm & 15 );
	item.subtract = !up;
	decode_shift ( type, imm5, item.modifier, amount );
	item.amount = static_cast < uint8_t > ( amount );

	return item;

}

arm32::operand& arm32::add_literal ( draft& d, bool up, uint32_t offset ) {

	uint64_t base = d.pc & ~3ull;

	return add_label ( d, up ? base + offset : base - offset, true );

}

arm32::operand& arm32::add_coproc ( draft& d, uint32_t number ) {

	operand& item = add ( d, kind::COPROC );

	item.value = number & 15;

	return item;

}

arm32::operand& arm32::add_control ( draft& d, uint32_t number ) {

	operand& item = add ( d, kind::CONTROL );

	item.value = number & 15;

	return item;

}

void arm32::set_flow ( draft& d, flow control ) {

	if ( control == flow::JUMP && d.cond < 14 )
		control = flow::BRANCH;

	d.ins.control = control;

}

void arm32::branch_to ( draft& d, uint64_t target, bool call ) {

	add_label ( d, target, false );
	set_flow ( d, call ? flow::CALL : flow::JUMP );

}

void arm32::load_pc ( draft& d, uint32_t rn ) {

	set_flow ( d, rn == 13 ? flow::RETURN : flow::JUMP );

}

void arm32::write_pc ( draft& d, bool returns ) {

	set_flow ( d, returns ? flow::RETURN : flow::JUMP );

}

const char* arm32::barrier_name ( uint32_t option ) {

	static const char* const names [ 16 ] = { nullptr, "oshld", "oshst", "osh", nullptr, "nshld", "nshst", "nsh", nullptr, "ishld", "ishst", "ish", nullptr, "ld", "st", "sy" };

	return names [ option & 15 ];

}

const char* arm32::banked_name ( uint32_t r, uint32_t sysm ) {

	static const char* const plain [ 32 ] = {
		"r8_usr", "r9_usr", "r10_usr", "r11_usr", "r12_usr", "sp_usr", "lr_usr", nullptr,
		"r8_fiq", "r9_fiq", "r10_fiq", "r11_fiq", "r12_fiq", "sp_fiq", "lr_fiq", nullptr,
		"lr_irq", "sp_irq", "lr_svc", "sp_svc", "lr_abt", "sp_abt", "lr_und", "sp_und",
		nullptr, nullptr, nullptr, nullptr, "lr_mon", "sp_mon", "elr_hyp", "sp_hyp",
	};

	static const char* const saved [ 32 ] = {
		nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
		nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "spsr_fiq", nullptr,
		"spsr_irq", nullptr, "spsr_svc", nullptr, "spsr_abt", nullptr, "spsr_und", nullptr,
		nullptr, nullptr, nullptr, nullptr, "spsr_mon", nullptr, "spsr_hyp", nullptr,
	};

	return r ? saved [ sysm & 31 ] : plain [ sysm & 31 ];

}

const char* arm32::status_name ( uint32_t r, uint32_t mask ) {

	static const char* const current [ 16 ] = { "cpsr", "cpsr_c", "cpsr_x", "cpsr_xc", "apsr_g", "cpsr_sc", "cpsr_sx", "cpsr_sxc", "apsr_nzcvq", "cpsr_fc", "cpsr_fx", "cpsr_fxc", "apsr_nzcvqg", "cpsr_fsc", "cpsr_fsx", "cpsr_fsxc" };
	static const char* const saved [ 16 ] = { "spsr", "spsr_c", "spsr_x", "spsr_xc", "spsr_s", "spsr_sc", "spsr_sx", "spsr_sxc", "spsr_f", "spsr_fc", "spsr_fx", "spsr_fxc", "spsr_fs", "spsr_fsc", "spsr_fsx", "spsr_fsxc" };

	return r ? saved [ mask & 15 ] : current [ mask & 15 ];

}

const char* arm32::data_name ( uint32_t op ) {

	static const char* const names [ 16 ] = { "and", "eor", "sub", "rsb", "add", "adc", "sbc", "rsc", "tst", "teq", "cmp", "cmn", "orr", "mov", "bic", "mvn" };

	return names [ op & 15 ];

}

bool arm32::data_operation ( draft& d, uint32_t op, bool s, uint32_t rd, uint32_t rn, bool immediate ) {

	set_name ( d, data_name ( op ) );

	if ( op >= 8 && op <= 11 ) {

		add_reg ( d, rn );

		return true;

	}

	d.ins.flags = s;
	add_reg ( d, rd );

	if ( op != 13 && op != 15 )
		add_reg ( d, rn );

	return true;

}

void arm32::hint ( draft& d, uint32_t op ) {

	static const char* const names [ 6 ] = { "nop", "yield", "wfe", "wfi", "sev", "sevl" };

	if ( op < 6 ) {

		set_name ( d, names [ op ] );

		return;

	}

	if ( op == 0x14 ) {

		set_name ( d, "csdb" );

		return;

	}

	if ( ( op & 0xF0 ) == 0xF0 ) {

		set_name ( d, "dbg" );
		add_imm ( d, op & 15 );

		return;

	}

	set_name ( d, "hint" );
	add_imm ( d, op );

}

void arm32::barrier ( draft& d, uint32_t op, uint32_t option ) {

	static const char* const names [ 3 ] = { "dsb", "dmb", "isb" };

	set_name ( d, names [ op ] );

	const char* text = op == 2 ? ( option == 15 ? "sy" : nullptr ) : barrier_name ( option );

	if ( text )
		add_text ( d, text );
	else
		add_imm ( d, option );

}

bool arm32::parallel ( draft& d, uint32_t prefix, uint32_t op ) {

	static const char* const names [ 36 ] = {
		"sadd16", "sasx", "ssax", "ssub16", "sadd8", "ssub8",
		"qadd16", "qasx", "qsax", "qsub16", "qadd8", "qsub8",
		"shadd16", "shasx", "shsax", "shsub16", "shadd8", "shsub8",
		"uadd16", "uasx", "usax", "usub16", "uadd8", "usub8",
		"uqadd16", "uqasx", "uqsax", "uqsub16", "uqadd8", "uqsub8",
		"uhadd16", "uhasx", "uhsax", "uhsub16", "uhadd8", "uhsub8",
	};

	if ( prefix > 5 || op > 5 )
		return false;

	set_name ( d, names [ prefix * 6 + op ] );

	return true;

}

void arm32::extend ( draft& d, uint32_t op, uint32_t rd, uint32_t rn, uint32_t rm, uint32_t rotate ) {

	static const char* const accumulate [ 6 ] = { "sxtab16", "sxtab", "sxtah", "uxtab16", "uxtab", "uxtah" };
	static const char* const plain [ 6 ] = { "sxtb16", "sxtb", "sxth", "uxtb16", "uxtb", "uxth" };

	set_name ( d, rn == 15 ? plain [ op ] : accumulate [ op ] );
	add_reg ( d, rd );

	if ( rn != 15 )
		add_reg ( d, rn );

	operand& item = add_reg ( d, rm );

	if ( rotate ) {

		item.modifier = shift::ROR;
		item.amount = static_cast < uint8_t > ( rotate * 8 );

	}

}

bool arm32::cps ( draft& d, uint32_t imod, bool change, uint32_t flags, uint32_t number ) {

	static const char* const names [ 8 ] = { "none", "f", "i", "if", "a", "af", "ai", "aif" };

	if ( imod == 1 || ( imod == 0 && !change ) )
		return false;

	if ( imod == 0 ) {

		set_name ( d, "cps" );
		add_imm ( d, number );

		return true;

	}

	set_name ( d, imod == 2 ? "cpsie" : "cpsid" );
	add_text ( d, names [ flags & 7 ] );

	if ( change )
		add_imm ( d, number );

	return true;

}

bool arm32::coprocessor ( draft& d, uint32_t code, bool two ) {

	uint32_t coproc = bits ( code, 8, 4 );
	char text [ 16 ];

	auto named = [ & ] ( const char* base, bool extra ) {

		int32_t i = 0;

		for ( ; *base; base++ )
			text [ i++ ] = *base;

		if ( two )
			text [ i++ ] = '2';

		if ( extra )
			text [ i++ ] = 'l';

		text [ i ] = 0;
		set_name ( d, text );

	};

	if ( bits ( code, 25, 3 ) == 6 ) {

		if ( bits ( code, 21, 4 ) == 2 ) {

			bool load = bits ( code, 20, 1 ) != 0;

			named ( load ? "mrrc" : "mcrr", false );
			add_coproc ( d, coproc );
			add_imm ( d, bits ( code, 4, 4 ) );
			add_reg ( d, bits ( code, 12, 4 ) );
			add_reg ( d, bits ( code, 16, 4 ) );
			add_control ( d, bits ( code, 0, 4 ) );

			return true;

		}

		uint32_t p = bits ( code, 24, 1 );
		uint32_t u = bits ( code, 23, 1 );
		uint32_t w = bits ( code, 21, 1 );
		uint32_t rn = bits ( code, 16, 4 );
		uint32_t imm8 = bits ( code, 0, 8 );

		if ( !p && !u && !w )
			return false;

		named ( bits ( code, 20, 1 ) ? "ldc" : "stc", bits ( code, 22, 1 ) != 0 );
		add_coproc ( d, coproc );
		add_control ( d, bits ( code, 12, 4 ) );

		if ( !p && !w ) {

			add_memory ( d, rn, true, 0, addressing::OFFSET );
			add ( d, kind::OPTION ).value = imm8;

			return true;

		}

		if ( rn == 15 && p && !w ) {

			add_literal ( d, u != 0, imm8 * 4 );

			return true;

		}

		add_memory ( d, rn, u != 0, imm8 * 4, p ? ( w ? addressing::PRE : addressing::OFFSET ) : addressing::POST );

		return true;

	}

	if ( bits ( code, 24, 4 ) != 14 )
		return false;

	if ( !bits ( code, 4, 1 ) ) {

		named ( "cdp", false );
		add_coproc ( d, coproc );
		add_imm ( d, bits ( code, 20, 4 ) );
		add_control ( d, bits ( code, 12, 4 ) );
		add_control ( d, bits ( code, 16, 4 ) );
		add_control ( d, bits ( code, 0, 4 ) );
		add_imm ( d, bits ( code, 5, 3 ) );

		return true;

	}

	bool load = bits ( code, 20, 1 ) != 0;
	uint32_t rt = bits ( code, 12, 4 );

	named ( load ? "mrc" : "mcr", false );
	add_coproc ( d, coproc );
	add_imm ( d, bits ( code, 21, 3 ) );

	if ( load && rt == 15 )
		add_text ( d, "apsr_nzcv" );
	else
		add_reg ( d, rt );

	add_control ( d, bits ( code, 16, 4 ) );
	add_control ( d, bits ( code, 0, 4 ) );
	add_imm ( d, bits ( code, 5, 3 ) );

	return true;

}

bool arm32::decode ( const uint8_t* bytes, size_t size, uint64_t address, mode state, instruction& out ) {

	return decode ( bytes, size, address, state, 0, out );

}

bool arm32::decode ( const uint8_t* bytes, size_t size, uint64_t address, mode state, uint8_t it, instruction& out ) {

	draft d = { };
	bool ok = false;

	d.ins.address = address;
	d.ins.thumb = state == mode::THUMB;
	d.thumb = d.ins.thumb;
	d.cond = 14;

	if ( d.thumb ) {

		ok = decode_thumb ( d, bytes, size, it );

	} else {

		d.ins.length = 4;

		if ( bytes && size >= 4 ) {

			uint32_t code = static_cast < uint32_t > ( bytes [ 0 ] ) | ( static_cast < uint32_t > ( bytes [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( bytes [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ 3 ] ) << 24 );

			d.ins.code = code;
			d.pc = address + 8;
			d.cond = bits ( code, 28, 4 );
			ok = decode_arm ( d, code );

		}

	}

	if ( !ok ) {

		out = instruction ( );
		out.address = address;
		out.code = d.ins.code;
		out.length = d.ins.length ? d.ins.length : ( d.thumb ? 2 : 4 );
		out.thumb = d.thumb;
		out.it = d.thumb ? it : 0;

		return false;

	}

	compose ( d );
	d.ins.condition = static_cast < uint8_t > ( d.cond < 14 ? d.cond : 0xFF );
	out = d.ins;

	return true;

}

bool arm32::decode_arm ( draft& d, uint32_t code ) {

	if ( d.cond == 15 )
		return arm_unconditional ( d, code );

	switch ( bits ( code, 25, 3 ) ) {

		case 0:
		case 1:
			return arm_data ( d, code );

		case 2:
			return arm_load_store ( d, code );

		case 3:
			return bits ( code, 4, 1 ) ? arm_media ( d, code ) : arm_load_store ( d, code );

		case 4:
			return arm_block ( d, code );

		case 5: {

			bool call = bits ( code, 24, 1 ) != 0;

			set_name ( d, call ? "bl" : "b" );
			branch_to ( d, d.pc + static_cast < uint64_t > ( sign_extend ( bits ( code, 0, 24 ), 24 ) * 4 ), call );

			return true;

		}

		default:

			if ( bits ( code, 24, 4 ) == 15 )
				return arm_supervisor ( d, code );

			if ( ( bits ( code, 8, 4 ) & 14 ) == 10 )
				return vector_arm ( d, code );

			return coprocessor ( d, code, false );

	}

}

bool arm32::arm_supervisor ( draft& d, uint32_t code ) {

	set_name ( d, "svc" );
	add_imm ( d, bits ( code, 0, 24 ) );

	return true;

}

bool arm32::arm_unconditional ( draft& d, uint32_t code ) {

	uint32_t op1 = bits ( code, 20, 8 );
	uint32_t rn = bits ( code, 16, 4 );
	bool up = bits ( code, 23, 1 ) != 0;

	if ( ( op1 >> 5 ) == 1 )
		return neon_data ( d, code );

	if ( ( op1 & 0xF1 ) == 0x40 )
		return neon_memory ( d, code );

	if ( ( op1 & 0xC0 ) == 0x40 && ( op1 & 3 ) == 1 && bits ( code, 12, 4 ) != 15 )
		return false;

	if ( op1 == 0x57 && ( bits ( code, 8, 12 ) != 0xFF0 || ( bits ( code, 4, 4 ) == 1 && bits ( code, 0, 4 ) != 15 ) ) )
		return false;

	if ( ( op1 & 0xE5 ) == 0x84 && bits ( code, 5, 15 ) != 0x6828 )
		return false;


	if ( op1 == 0x10 ) {

		if ( bits ( code, 16, 1 ) ) {

			if ( bits ( code, 0, 9 ) || bits ( code, 10, 6 ) || bits ( code, 17, 3 ) )
				return false;

			set_name ( d, "setend" );
			add_text ( d, bits ( code, 9, 1 ) ? "be" : "le" );

			return true;

		}

		if ( bits ( code, 9, 7 ) || bits ( code, 5, 1 ) )
			return false;

		return cps ( d, bits ( code, 18, 2 ), bits ( code, 17, 1 ) != 0, bits ( code, 6, 3 ), bits ( code, 0, 5 ) );

	}

	if ( ( op1 & 0xF7 ) == 0x45 ) {

		set_name ( d, "pli" );
		add_memory ( d, rn, up, bits ( code, 0, 12 ), addressing::OFFSET );

		return true;

	}

	if ( ( op1 & 0xF3 ) == 0x51 ) {

		bool read = bits ( code, 22, 1 ) != 0;

		set_name ( d, read ? "pld" : "pldw" );

		if ( rn == 15 && read )
			add_literal ( d, up, bits ( code, 0, 12 ) );
		else
			add_memory ( d, rn, up, bits ( code, 0, 12 ), addressing::OFFSET );

		return true;

	}

	if ( op1 == 0x57 ) {

		switch ( bits ( code, 4, 4 ) ) {

			case 1:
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

	}

	if ( ( op1 & 0xF7 ) == 0x65 && !bits ( code, 4, 1 ) ) {

		set_name ( d, "pli" );
		add_memory_index ( d, rn, bits ( code, 0, 4 ), up, bits ( code, 5, 2 ), bits ( code, 7, 5 ), addressing::OFFSET );

		return true;

	}

	if ( ( op1 & 0xF3 ) == 0x71 && !bits ( code, 4, 1 ) ) {

		set_name ( d, bits ( code, 22, 1 ) ? "pld" : "pldw" );
		add_memory_index ( d, rn, bits ( code, 0, 4 ), up, bits ( code, 5, 2 ), bits ( code, 7, 5 ), addressing::OFFSET );

		return true;

	}

	if ( ( op1 & 0xE5 ) == 0x84 || ( op1 & 0xE5 ) == 0x81 ) {

		static const char* const stores [ 4 ] = { "srsda", "srsia", "srsdb", "srsib" };
		static const char* const loads [ 4 ] = { "rfeda", "rfeia", "rfedb", "rfeib" };

		uint32_t form = bits ( code, 23, 2 );
		bool writeback = bits ( code, 21, 1 ) != 0;

		if ( op1 & 1 ) {

			set_name ( d, loads [ form ] );
			add_reg ( d, rn ).writeback = writeback;
			set_flow ( d, flow::RETURN );

			return true;

		}

		set_name ( d, stores [ form ] );
		add_reg ( d, 13 ).writeback = writeback;
		add_imm ( d, bits ( code, 0, 5 ) );

		return true;

	}

	if ( ( op1 >> 5 ) == 5 ) {

		int64_t offset = sign_extend ( bits ( code, 0, 24 ), 24 ) * 4 + bits ( code, 24, 1 ) * 2;

		set_name ( d, "blx" );
		branch_to ( d, d.pc + static_cast < uint64_t > ( offset ), true );

		return true;

	}

	if ( ( op1 >> 5 ) >= 6 ) {

		if ( ( bits ( code, 8, 4 ) & 14 ) == 10 )
			return vector_extra ( d, code );

		return coprocessor ( d, code, true );

	}

	return false;

}

bool arm32::arm_data ( draft& d, uint32_t code ) {

	bool immediate = bits ( code, 25, 1 ) != 0;
	uint32_t op1 = bits ( code, 20, 5 );
	uint32_t op2 = bits ( code, 4, 4 );
	uint32_t op = bits ( code, 21, 4 );
	bool s = bits ( code, 20, 1 ) != 0;
	uint32_t rn = bits ( code, 16, 4 );
	uint32_t rd = bits ( code, 12, 4 );

	if ( !immediate ) {

		if ( ( op1 & 0x19 ) == 0x10 ) {

			if ( !( op2 & 8 ) )
				return arm_misc ( d, code );

			if ( !( op2 & 1 ) )
				return arm_halfword_multiply ( d, code );

		}

		if ( op2 == 9 )
			return ( op1 & 0x10 ) ? arm_synchronization ( d, code ) : arm_multiply ( d, code );

		if ( ( op2 & 9 ) == 9 )
			return arm_extra_load_store ( d, code );

		uint32_t rm = bits ( code, 0, 4 );
		uint32_t type = bits ( code, 5, 2 );
		bool by_register = bits ( code, 4, 1 ) != 0;

		if ( op == 13 && rn )
			return false;

		if ( op == 13 ) {

			static const char* const names [ 4 ] = { "lsl", "lsr", "asr", "ror" };

			if ( by_register ) {

				set_name ( d, names [ type ] );
				d.ins.flags = s;
				add_reg ( d, rd );
				add_reg ( d, rm );
				add_reg ( d, bits ( code, 8, 4 ) );

			} else {

				uint32_t imm5 = bits ( code, 7, 5 );
				shift modifier = shift::NONE;
				uint32_t amount = 0;

				decode_shift ( type, imm5, modifier, amount );
				d.ins.flags = s;

				if ( modifier == shift::NONE ) {

					set_name ( d, "mov" );
					add_reg ( d, rd );
					add_reg ( d, rm );

				} else if ( modifier == shift::RRX ) {

					set_name ( d, "rrx" );
					add_reg ( d, rd );
					add_reg ( d, rm );

				} else {

					set_name ( d, names [ type ] );
					add_reg ( d, rd );
					add_reg ( d, rm );
					add_imm ( d, amount );

				}

				if ( rd == 15 )
					write_pc ( d, modifier == shift::NONE && rm == 14 );

			}

			return true;

		}

		data_operation ( d, op, s, rd, rn, false );

		if ( by_register )
			add_shifted_register ( d, rm, type, bits ( code, 8, 4 ) );
		else
			add_shifted ( d, rm, type, bits ( code, 7, 5 ) );

		if ( rd == 15 && ( op < 8 || op > 11 ) )
			write_pc ( d, rn == 14 && s );

		return true;

	}

	if ( op1 == 0x10 || op1 == 0x14 ) {

		set_name ( d, op1 == 0x10 ? "movw" : "movt" );
		add_reg ( d, rd );
		add_imm ( d, ( bits ( code, 16, 4 ) << 12 ) | bits ( code, 0, 12 ) );

		return true;

	}

	if ( ( op1 & 0x1B ) == 0x12 )
		return arm_status_hints ( d, code );

	uint32_t imm12 = bits ( code, 0, 12 );
	uint32_t value = expand_arm ( imm12 );

	if ( ( op == 13 || op == 15 ) && rn )
		return false;

	if ( ( op == 4 || op == 2 ) && rn == 15 && !s && canonical_arm ( imm12 ) ) {

		set_name ( d, "adr" );
		add_reg ( d, rd );
		add_label ( d, op == 4 ? d.pc + value : d.pc - value, true );

		if ( rd == 15 )
			write_pc ( d, false );

		return true;

	}

	data_operation ( d, op, s, rd, rn, true );

	if ( canonical_arm ( imm12 ) )
		add_imm ( d, value );
	else {

		add_imm ( d, imm12 & 0xFF );
		add_imm ( d, ( imm12 >> 8 ) * 2 );

	}

	if ( rd == 15 && ( op < 8 || op > 11 ) )
		write_pc ( d, rn == 14 && s );

	return true;

}

bool arm32::arm_status_hints ( draft& d, uint32_t code ) {

	uint32_t r = bits ( code, 22, 1 );
	uint32_t mask = bits ( code, 16, 4 );

	if ( bits ( code, 12, 4 ) != 15 )
		return false;

	if ( !r && !mask ) {

		if ( bits ( code, 8, 4 ) )
			return false;

		hint ( d, bits ( code, 0, 8 ) );

		return true;

	}

	uint32_t imm12 = bits ( code, 0, 12 );

	set_name ( d, "msr" );
	add_text ( d, status_name ( r, mask ) );

	if ( canonical_arm ( imm12 ) )
		add_imm ( d, expand_arm ( imm12 ) );
	else {

		add_imm ( d, imm12 & 0xFF );
		add_imm ( d, ( imm12 >> 8 ) * 2 );

	}

	return true;

}

bool arm32::arm_misc ( draft& d, uint32_t code ) {

	uint32_t op = bits ( code, 21, 2 );
	uint32_t op2 = bits ( code, 4, 3 );
	uint32_t rd = bits ( code, 12, 4 );
	uint32_t rm = bits ( code, 0, 4 );
	uint32_t rn = bits ( code, 16, 4 );

	switch ( op2 ) {

		case 0: {

			uint32_t r = bits ( code, 22, 1 );

			if ( bits ( code, 9, 1 ) ) {

				const char* name = banked_name ( r, ( bits ( code, 8, 1 ) << 4 ) | rn );

				if ( !name || bits ( code, 10, 2 ) || bits ( code, 0, 8 ) & ( op & 1 ? 0xF0 : 0xFF ) )
					return false;

				if ( op & 1 ? rd != 15 : rd == 15 )
					return false;

				set_name ( d, op & 1 ? "msr" : "mrs" );

				if ( op & 1 ) {

					add_text ( d, name );
					add_reg ( d, rm );

				} else {

					add_reg ( d, rd );
					add_text ( d, name );

				}

				return true;

			}

			if ( op & 1 ) {

				if ( rd != 15 || bits ( code, 4, 8 ) )
					return false;

				set_name ( d, "msr" );
				add_text ( d, status_name ( r, rn ) );
				add_reg ( d, rm );

				return true;

			}

			set_name ( d, "mrs" );
			add_reg ( d, rd );
			add_text ( d, r ? "spsr" : "apsr" );

			return true;

		}

		case 1:

			if ( op == 1 ) {

				if ( bits ( code, 8, 12 ) != 0xFFF )
					return false;

				set_name ( d, "bx" );
				add_reg ( d, rm );
				write_pc ( d, rm == 14 );

				return true;

			}

			if ( op == 3 ) {

				if ( rn != 15 || bits ( code, 8, 4 ) != 15 )
					return false;

				set_name ( d, "clz" );
				add_reg ( d, rd );
				add_reg ( d, rm );

				return true;

			}

			return false;

		case 2:

			if ( op != 1 || bits ( code, 8, 12 ) != 0xFFF )
				return false;

			set_name ( d, "bxj" );
			add_reg ( d, rm );
			write_pc ( d, false );

			return true;

		case 3:

			if ( op != 1 || bits ( code, 8, 12 ) != 0xFFF )
				return false;

			set_name ( d, "blx" );
			add_reg ( d, rm );
			set_flow ( d, flow::CALL );

			return true;

		case 5: {

			static const char* const names [ 4 ] = { "qadd", "qsub", "qdadd", "qdsub" };

			set_name ( d, names [ op ] );
			add_reg ( d, rd );
			add_reg ( d, rm );
			add_reg ( d, rn );

			return true;

		}

		case 6:

			if ( op != 3 || bits ( code, 8, 12 ) || rm != 14 )
				return false;

			set_name ( d, "eret" );
			set_flow ( d, flow::RETURN );

			return true;

		case 7:

			if ( op == 1 ) {

				if ( d.cond != 14 )
					return false;

				set_name ( d, "bkpt" );
				add_imm ( d, ( bits ( code, 8, 12 ) << 4 ) | rm );
				d.cond = 14;

				return true;

			}

			if ( op == 2 ) {

				set_name ( d, "hvc" );
				add_imm ( d, ( bits ( code, 8, 12 ) << 4 ) | rm );

				return true;

			}

			if ( op == 3 ) {

				if ( bits ( code, 8, 12 ) )
					return false;

				set_name ( d, "smc" );
				add_imm ( d, rm );

				return true;

			}

			return false;

		default:
			return false;

	}

}

bool arm32::arm_halfword_multiply ( draft& d, uint32_t code ) {

	uint32_t op = bits ( code, 21, 2 );
	char x = bits ( code, 5, 1 ) ? 't' : 'b';
	char y = bits ( code, 6, 1 ) ? 't' : 'b';
	uint32_t rd = bits ( code, 16, 4 );
	uint32_t ra = bits ( code, 12, 4 );
	uint32_t rm = bits ( code, 8, 4 );
	uint32_t rn = bits ( code, 0, 4 );
	char text [ 12 ] = { };

	auto named = [ & ] ( const char* base, char first, char second ) {

		int32_t i = 0;

		for ( ; *base; base++ )
			text [ i++ ] = *base;

		text [ i++ ] = first;

		if ( second )
			text [ i++ ] = second;

		text [ i ] = 0;
		set_name ( d, text );

	};

	switch ( op ) {

		case 0:
			named ( "smla", x, y );
			add_reg ( d, rd );
			add_reg ( d, rn );
			add_reg ( d, rm );
			add_reg ( d, ra );

			return true;

		case 1:
			named ( x == 't' ? "smulw" : "smlaw", y, 0 );
			add_reg ( d, rd );
			add_reg ( d, rn );
			add_reg ( d, rm );

			if ( x == 'b' )
				add_reg ( d, ra );

			return true;

		case 2:
			named ( "smlal", x, y );
			add_reg ( d, ra );
			add_reg ( d, rd );
			add_reg ( d, rn );
			add_reg ( d, rm );

			return true;

		default:
			named ( "smul", x, y );
			add_reg ( d, rd );
			add_reg ( d, rn );
			add_reg ( d, rm );

			return true;

	}

}

bool arm32::arm_multiply ( draft& d, uint32_t code ) {

	uint32_t op = bits ( code, 21, 3 );
	bool s = bits ( code, 20, 1 ) != 0;
	uint32_t high = bits ( code, 16, 4 );
	uint32_t low = bits ( code, 12, 4 );
	uint32_t rm = bits ( code, 8, 4 );
	uint32_t rn = bits ( code, 0, 4 );

	switch ( op ) {

		case 0:
			set_name ( d, "mul" );
			d.ins.flags = s;
			add_reg ( d, high );
			add_reg ( d, rn );
			add_reg ( d, rm );

			return true;

		case 1:
			set_name ( d, "mla" );
			d.ins.flags = s;
			add_reg ( d, high );
			add_reg ( d, rn );
			add_reg ( d, rm );
			add_reg ( d, low );

			return true;

		case 2:

			if ( s )
				return false;

			set_name ( d, "umaal" );

			break;

		case 3:

			if ( s )
				return false;

			set_name ( d, "mls" );
			add_reg ( d, high );
			add_reg ( d, rn );
			add_reg ( d, rm );
			add_reg ( d, low );

			return true;

		case 4:
			set_name ( d, "umull" );

			break;

		case 5:
			set_name ( d, "umlal" );

			break;

		case 6:
			set_name ( d, "smull" );

			break;

		default:
			set_name ( d, "smlal" );

			break;

	}

	d.ins.flags = s;
	add_reg ( d, low );
	add_reg ( d, high );
	add_reg ( d, rn );
	add_reg ( d, rm );

	return true;

}

bool arm32::arm_synchronization ( draft& d, uint32_t code ) {

	uint32_t rn = bits ( code, 16, 4 );
	uint32_t rt = bits ( code, 12, 4 );
	uint32_t rm = bits ( code, 0, 4 );

	if ( !bits ( code, 23, 1 ) ) {

		if ( bits ( code, 20, 2 ) )
			return false;

		set_name ( d, bits ( code, 22, 1 ) ? "swpb" : "swp" );
		add_reg ( d, rt );
		add_reg ( d, rm );
		add_memory ( d, rn, true, 0, addressing::OFFSET );

		return true;

	}

	static const char* const exclusive [ 8 ] = { "strex", "ldrex", "strexd", "ldrexd", "strexb", "ldrexb", "strexh", "ldrexh" };
	static const char* const acquire [ 8 ] = { "stlex", "ldaex", "stlexd", "ldaexd", "stlexb", "ldaexb", "stlexh", "ldaexh" };
	static const char* const ordered [ 8 ] = { "stl", "lda", nullptr, nullptr, "stlb", "ldab", "stlh", "ldah" };

	uint32_t op = bits ( code, 20, 3 );
	uint32_t type = bits ( code, 8, 2 );
	bool load = op & 1;

	if ( type == 1 || bits ( code, 10, 2 ) != 3 || ( load && rm != 15 ) )
		return false;

	if ( ( op == 2 || op == 3 ) && ( ( load ? rt : rm ) & 1 || ( load ? rt : rm ) == 14 ) )
		return false;

	if ( type == 0 ) {

		if ( !ordered [ op ] || ( !load && rt != 15 ) )
			return false;

		set_name ( d, ordered [ op ] );
		add_reg ( d, load ? rt : rm );
		add_memory ( d, rn, true, 0, addressing::OFFSET );

		return true;

	}

	set_name ( d, type == 3 ? exclusive [ op ] : acquire [ op ] );

	if ( !load )
		add_reg ( d, rt );

	uint32_t first = load ? rt : rm;

	add_reg ( d, first );

	if ( op == 2 || op == 3 )
		add_reg ( d, first + 1 );

	add_memory ( d, rn, true, 0, addressing::OFFSET );

	return true;

}

bool arm32::arm_extra_load_store ( draft& d, uint32_t code ) {

	uint32_t op2 = bits ( code, 5, 2 );
	bool load = bits ( code, 20, 1 ) != 0;
	bool immediate = bits ( code, 22, 1 ) != 0;
	bool p = bits ( code, 24, 1 ) != 0;
	bool up = bits ( code, 23, 1 ) != 0;
	bool w = bits ( code, 21, 1 ) != 0;
	uint32_t rn = bits ( code, 16, 4 );
	uint32_t rt = bits ( code, 12, 4 );
	uint32_t rm = bits ( code, 0, 4 );
	uint32_t imm8 = ( bits ( code, 8, 4 ) << 4 ) | rm;
	bool dual = !load && op2 != 1;
	const char* name = nullptr;

	if ( !p && w ) {

		if ( op2 == 1 )
			name = load ? "ldrht" : "strht";
		else if ( load )
			name = op2 == 2 ? "ldrsbt" : "ldrsht";
		else
			return false;

	} else if ( op2 == 1 )
		name = load ? "ldrh" : "strh";
	else if ( op2 == 2 )
		name = load ? "ldrsb" : "ldrd";
	else
		name = load ? "ldrsh" : "strd";

	if ( ( dual && rt == 15 ) || ( !p && w && !immediate && !load && bits ( code, 8, 4 ) ) )
		return false;

	set_name ( d, name );
	add_reg ( d, rt );

	if ( dual )
		add_reg ( d, rt + 1 );

	addressing mode = p ? ( w ? addressing::PRE : addressing::OFFSET ) : addressing::POST;

	if ( !p && w )
		mode = addressing::POST;

	if ( immediate ) {

		if ( rn == 15 && p && !w && ( load || op2 == 2 ) )
			add_literal ( d, up, imm8 );
		else
			add_memory ( d, rn, up, imm8, mode );

	} else
		add_memory_index ( d, rn, rm, up, 0, 0, mode );

	return true;

}

bool arm32::arm_load_store ( draft& d, uint32_t code ) {

	bool reg = bits ( code, 25, 1 ) != 0;
	bool p = bits ( code, 24, 1 ) != 0;
	bool up = bits ( code, 23, 1 ) != 0;
	bool byte = bits ( code, 22, 1 ) != 0;
	bool w = bits ( code, 21, 1 ) != 0;
	bool load = bits ( code, 20, 1 ) != 0;
	uint32_t rn = bits ( code, 16, 4 );
	uint32_t rt = bits ( code, 12, 4 );
	bool user = !p && w;
	char text [ 8 ];
	int32_t length = 0;

	auto put = [ & ] ( const char* part ) {

		while ( *part )
			text [ length++ ] = *part++;

	};

	put ( load ? "ldr" : "str" );

	if ( byte )
		put ( "b" );

	if ( user )
		put ( "t" );

	text [ length ] = 0;
	set_name ( d, text );
	add_reg ( d, rt );

	addressing mode = p ? ( w ? addressing::PRE : addressing::OFFSET ) : addressing::POST;

	if ( reg )
		add_memory_index ( d, rn, bits ( code, 0, 4 ), up, bits ( code, 5, 2 ), bits ( code, 7, 5 ), mode );
	else if ( rn == 15 && p && !w && load )
		add_literal ( d, up, bits ( code, 0, 12 ) );
	else
		add_memory ( d, rn, up, bits ( code, 0, 12 ), mode );

	if ( load && !byte && rt == 15 )
		load_pc ( d, rn );

	return true;

}

bool arm32::arm_media ( draft& d, uint32_t code ) {

	uint32_t op1 = bits ( code, 20, 5 );
	uint32_t op2 = bits ( code, 5, 3 );
	uint32_t rn = bits ( code, 16, 4 );
	uint32_t rd = bits ( code, 12, 4 );
	uint32_t rs = bits ( code, 8, 4 );
	uint32_t rm = bits ( code, 0, 4 );
	uint32_t rotate = bits ( code, 10, 2 );

	auto three = [ & ] ( const char* name, uint32_t a, uint32_t b, uint32_t c ) {

		set_name ( d, name );
		add_reg ( d, a );
		add_reg ( d, b );
		add_reg ( d, c );

		return true;

	};

	auto two = [ & ] ( const char* name ) {

		if ( rn != 15 || rs != 15 )
			return false;

		set_name ( d, name );
		add_reg ( d, rd );
		add_reg ( d, rm );

		return true;

	};

	switch ( op1 >> 3 ) {

		case 0: {

			static const uint32_t prefixes [ 8 ] = { 9, 0, 1, 2, 9, 3, 4, 5 };
			static const uint32_t ops [ 8 ] = { 0, 1, 2, 3, 4, 9, 9, 5 };

			if ( !parallel ( d, prefixes [ op1 & 7 ], ops [ op2 ] ) )
				return false;

			add_reg ( d, rd );
			add_reg ( d, rn );
			add_reg ( d, rm );

			return true;

		}

		case 1: {

			if ( op2 == 1 && rs != 15 )
				return false;

			if ( op1 == 8 ) {

				if ( !( op2 & 1 ) ) {

					bool tb = bits ( code, 6, 1 ) != 0;
					uint32_t imm5 = bits ( code, 7, 5 );

					set_name ( d, tb ? "pkhtb" : "pkhbt" );
					add_reg ( d, rd );
					add_reg ( d, rn );
					add_shifted ( d, rm, tb ? 2 : 0, imm5 );

					return true;

				}

				if ( op2 == 3 ) {

					extend ( d, 0, rd, rn, rm, rotate );

					return true;

				}

				if ( op2 == 5 )
					return three ( "sel", rd, rn, rm );

				return false;

			}

			if ( ( op1 & 0x1A ) == 0x0A && !( op2 & 1 ) ) {

				bool usat = ( op1 & 4 ) != 0;
				uint32_t saturate = bits ( code, 16, 5 );

				set_name ( d, usat ? "usat" : "ssat" );
				add_reg ( d, rd );
				add_imm ( d, usat ? saturate : saturate + 1 );
				add_shifted ( d, rm, bits ( code, 6, 1 ) ? 2 : 0, bits ( code, 7, 5 ) );

				return true;

			}

			switch ( op1 ) {

				case 0x0A:

					if ( op2 == 1 ) {

						set_name ( d, "ssat16" );
						add_reg ( d, rd );
						add_imm ( d, bits ( code, 16, 4 ) + 1 );
						add_reg ( d, rm );

						return true;

					}

					if ( op2 == 3 ) {

						extend ( d, 1, rd, rn, rm, rotate );

						return true;

					}

					return false;

				case 0x0B:

					if ( op2 == 1 )
						return two ( "rev" );

					if ( op2 == 3 ) {

						extend ( d, 2, rd, rn, rm, rotate );

						return true;

					}

					if ( op2 == 5 )
						return two ( "rev16" );

					return false;

				case 0x0C:

					if ( op2 == 3 ) {

						extend ( d, 3, rd, rn, rm, rotate );

						return true;

					}

					return false;

				case 0x0E:

					if ( op2 == 1 ) {

						set_name ( d, "usat16" );
						add_reg ( d, rd );
						add_imm ( d, bits ( code, 16, 4 ) );
						add_reg ( d, rm );

						return true;

					}

					if ( op2 == 3 ) {

						extend ( d, 4, rd, rn, rm, rotate );

						return true;

					}

					return false;

				case 0x0F:

					if ( op2 == 1 )
						return two ( "rbit" );

					if ( op2 == 3 ) {

						extend ( d, 5, rd, rn, rm, rotate );

						return true;

					}

					if ( op2 == 5 )
						return two ( "revsh" );

					return false;

				default:
					return false;

			}

		}

		case 2: {

			uint32_t high = rn;
			uint32_t ra = rd;
			char text [ 12 ];

			auto named = [ & ] ( const char* base, bool extra, char letter ) {

				int32_t i = 0;

				for ( ; *base; base++ )
					text [ i++ ] = *base;

				if ( extra )
					text [ i++ ] = letter;

				text [ i ] = 0;
				set_name ( d, text );

			};

			bool flag = bits ( code, 5, 1 ) != 0;

			switch ( op1 ) {

				case 0x10:

					if ( op2 >= 4 )
						return false;

					named ( op2 & 2 ? ( ra == 15 ? "smusd" : "smlsd" ) : ( ra == 15 ? "smuad" : "smlad" ), flag, 'x' );
					add_reg ( d, high );
					add_reg ( d, rm );
					add_reg ( d, rs );

					if ( ra != 15 )
						add_reg ( d, ra );

					return true;

				case 0x11:
				case 0x13:

					if ( op2 || ra != 15 )
						return false;

					return three ( op1 == 0x11 ? "sdiv" : "udiv", high, rm, rs );

				case 0x14:

					if ( op2 >= 4 )
						return false;

					named ( op2 & 2 ? "smlsld" : "smlald", flag, 'x' );
					add_reg ( d, ra );
					add_reg ( d, high );
					add_reg ( d, rm );
					add_reg ( d, rs );

					return true;

				case 0x15:

					if ( op2 < 2 ) {

						named ( ra == 15 ? "smmul" : "smmla", flag, 'r' );
						add_reg ( d, high );
						add_reg ( d, rm );
						add_reg ( d, rs );

						if ( ra != 15 )
							add_reg ( d, ra );

						return true;

					}

					if ( op2 >= 6 ) {

						named ( "smmls", flag, 'r' );
						add_reg ( d, high );
						add_reg ( d, rm );
						add_reg ( d, rs );
						add_reg ( d, ra );

						return true;

					}

					return false;

				default:
					return false;

			}

		}

		default: {

			if ( op1 == 0x18 && op2 == 0 ) {

				set_name ( d, rd == 15 ? "usad8" : "usada8" );
				add_reg ( d, rn );
				add_reg ( d, rm );
				add_reg ( d, rs );

				if ( rd != 15 )
					add_reg ( d, rd );

				return true;

			}

			uint32_t lsb = bits ( code, 7, 5 );
			uint32_t high = bits ( code, 16, 5 );

			if ( ( op1 & 0x1E ) == 0x1A && ( op2 & 3 ) == 2 ) {

				set_name ( d, "sbfx" );
				add_reg ( d, rd );
				add_reg ( d, rm );
				add_imm ( d, lsb );
				add_imm ( d, high + 1 );

				return true;

			}

			if ( ( op1 & 0x1E ) == 0x1C && ( op2 & 3 ) == 0 ) {

				if ( high < lsb )
					lsb = high;

				set_name ( d, rm == 15 ? "bfc" : "bfi" );
				add_reg ( d, rd );

				if ( rm != 15 )
					add_reg ( d, rm );

				add_imm ( d, lsb );
				add_imm ( d, high - lsb + 1 );

				return true;

			}

			if ( op1 == 0x1F && op2 == 7 ) {

				if ( d.cond != 14 )
					return false;

				set_name ( d, code == 0xE7FFDEFE ? "trap" : "udf" );

				if ( code != 0xE7FFDEFE )
					add_imm ( d, ( bits ( code, 8, 12 ) << 4 ) | rm );

				set_flow ( d, flow::STOP );

				return true;

			}

			if ( ( op1 & 0x1E ) == 0x1E && ( op2 & 3 ) == 2 ) {

				set_name ( d, "ubfx" );
				add_reg ( d, rd );
				add_reg ( d, rm );
				add_imm ( d, lsb );
				add_imm ( d, high + 1 );

				return true;

			}

			return false;

		}

	}

}

bool arm32::arm_block ( draft& d, uint32_t code ) {

	static const char* const loads [ 4 ] = { "ldmda", "ldm", "ldmdb", "ldmib" };
	static const char* const stores [ 4 ] = { "stmda", "stm", "stmdb", "stmib" };

	uint32_t form = bits ( code, 23, 2 );
	bool user = bits ( code, 22, 1 ) != 0;
	bool w = bits ( code, 21, 1 ) != 0;
	bool load = bits ( code, 20, 1 ) != 0;
	uint32_t rn = bits ( code, 16, 4 );
	uint32_t list = bits ( code, 0, 16 );

	if ( !list )
		return false;

	if ( rn == 13 && w && !user && bit_count ( list ) >= 2 && ( ( load && form == 1 ) || ( !load && form == 2 ) ) ) {

		set_name ( d, load ? "pop" : "push" );
		add_list ( d, list );

	} else {

		set_name ( d, load ? loads [ form ] : stores [ form ] );
		add_reg ( d, rn ).writeback = w;
		add_list ( d, list ).user = user;

	}

	if ( load && ( list & 0x8000 ) )
		load_pc ( d, rn );

	return true;

}
