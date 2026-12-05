#include "decompiler/lift/arm32/effects/arm32_effects.h"
#include "arm32/decoder/decoder.h"

bool decompiler::arm32_base_is ( const arm32::instruction& ins, const char* base ) {

	const char* name = ins.name;
	int32_t at = 0;

	for ( ; base [ at ]; at++ ) {

		if ( name [ at ] != base [ at ] )
			return false;

	}

	if ( ins.flags && name [ at ] == 's' )
		at++;

	if ( ins.condition < 14 ) {

		const char* cond = arm32::conditions [ ins.condition ];

		if ( name [ at ] != cond [ 0 ] || name [ at + 1 ] != cond [ 1 ] )
			return false;

		at += 2;

	}

	return !name [ at ] || name [ at ] == '.';

}

decompiler::a32 decompiler::arm32_kind ( const arm32::instruction& ins ) {

	struct named_kind {

		const char* text;
		a32 kind;

	};

	static const named_kind table [ ] = {
		{ "mov", a32::MOV }, { "mvn", a32::MVN }, { "add", a32::ADD }, { "adc", a32::ADC }, { "sub", a32::SUB }, { "sbc", a32::SBC },
		{ "rsb", a32::RSB }, { "rsc", a32::RSC }, { "and", a32::AND }, { "orr", a32::ORR }, { "eor", a32::EOR }, { "bic", a32::BIC },
		{ "orn", a32::ORN }, { "cmp", a32::CMP }, { "cmn", a32::CMN }, { "tst", a32::TST }, { "teq", a32::TEQ }, { "lsl", a32::LSL },
		{ "lsr", a32::LSR }, { "asr", a32::ASR }, { "ror", a32::ROR }, { "rrx", a32::RRX }, { "mul", a32::MUL }, { "mla", a32::MLA },
		{ "mls", a32::MLS }, { "umull", a32::UMULL }, { "smull", a32::SMULL }, { "umlal", a32::UMLAL }, { "smlal", a32::SMLAL },
		{ "sdiv", a32::SDIV }, { "udiv", a32::UDIV }, { "clz", a32::CLZ }, { "rev", a32::REV }, { "rev16", a32::REV16 }, { "rbit", a32::RBIT },
		{ "uxtb", a32::UXTB }, { "uxth", a32::UXTH }, { "sxtb", a32::SXTB }, { "sxth", a32::SXTH }, { "uxtab", a32::UXTAB },
		{ "uxtah", a32::UXTAH }, { "sxtab", a32::SXTAB }, { "sxtah", a32::SXTAH }, { "ubfx", a32::UBFX }, { "sbfx", a32::SBFX },
		{ "bfi", a32::BFI }, { "bfc", a32::BFC }, { "movw", a32::MOVW }, { "movt", a32::MOVT }, { "adr", a32::ADR }, { "push", a32::PUSH },
		{ "pop", a32::POP }, { "b", a32::B }, { "bl", a32::BL }, { "bx", a32::BX }, { "blx", a32::BLX }, { "cbz", a32::CBZ },
		{ "cbnz", a32::CBNZ }, { "tbb", a32::TBB }, { "tbh", a32::TBH }, { "nop", a32::NOP }, { "vldr", a32::VLDR }, { "vstr", a32::VSTR },
		{ "vmov", a32::VMOV }, { "vadd", a32::VADD }, { "vsub", a32::VSUB }, { "vmul", a32::VMUL }, { "vdiv", a32::VDIV },
		{ "vneg", a32::VNEG }, { "vabs", a32::VABS }, { "vsqrt", a32::VSQRT }, { "vcvt", a32::VCVT }, { "vcmp", a32::VCMP },
		{ "vcmpe", a32::VCMP }, { "vmrs", a32::VMRS }, { "vpush", a32::VPUSH }, { "vpop", a32::VPOP }, { "vmla", a32::VMLA },
		{ "vmls", a32::VMLS }, { "vldmia", a32::VLDM }, { "vldmdb", a32::VLDM }, { "vldm", a32::VLDM }, { "vstmia", a32::VSTM },
		{ "vstmdb", a32::VSTM }, { "vstm", a32::VSTM }, { "svc", a32::SVC }, { "dmb", a32::BARRIER }, { "dsb", a32::BARRIER }, { "isb", a32::BARRIER },
		{ "ldm", a32::LDM }, { "ldmia", a32::LDM }, { "ldmfd", a32::LDM }, { "stm", a32::STM }, { "stmia", a32::STM }, { "stmea", a32::STM },
		{ "stmdb", a32::STM }, { "stmfd", a32::STM }
	};

	for ( const named_kind& item : table ) {

		if ( arm32_base_is ( ins, item.text ) )
			return item.kind;

	}

	const char* name = ins.name;

	if ( name [ 0 ] == 'i' && name [ 1 ] == 't' ) {

		bool pattern = true;

		for ( int32_t i = 2; name [ i ] && name [ i ] != ' '; i++ )
			pattern = pattern && ( name [ i ] == 't' || name [ i ] == 'e' );

		if ( pattern )
			return a32::IT;

	}

	if ( name [ 0 ] == 'l' && name [ 1 ] == 'd' && name [ 2 ] == 'r' )
		return a32::LOAD;

	if ( name [ 0 ] == 's' && name [ 1 ] == 't' && name [ 2 ] == 'r' && !( name [ 3 ] == 'e' && name [ 4 ] == 'x' ) && name [ 3 ] != 't' )
		return a32::STORE;

	return a32::OTHER;

}

decompiler::a32_access decompiler::arm32_access ( const arm32::instruction& ins ) {

	a32_access out;
	const char* name = ins.name;
	int32_t at = 3;

	if ( name [ at ] == 'e' && name [ at + 1 ] == 'x' ) {

		out.exclusive = true;
		at += 2;

	}

	if ( name [ at ] == 's' && ( name [ at + 1 ] == 'b' || name [ at + 1 ] == 'h' ) ) {

		out.sign = true;
		at++;

	}

	if ( name [ at ] == 'b' && !( ins.condition < 14 && arm32::conditions [ ins.condition ] [ 0 ] == 'b' && !name [ at + 2 ] ) )
		out.size = 1;
	else if ( name [ at ] == 'h' && !( ins.condition < 14 && arm32::conditions [ ins.condition ] [ 0 ] == 'h' && ( !name [ at + 2 ] || name [ at + 2 ] == '.' ) ) )
		out.size = 2;
	else if ( name [ at ] == 'd' ) {

		out.size = 4;
		out.pair = true;

	}

	return out;

}

uint64_t decompiler::arm32_fp_bits ( arm32::bank size, uint32_t number ) {

	if ( size == arm32::bank::S )
		return number < 32 ? 1ull << ( 32 + number ) : 0;

	if ( size == arm32::bank::D )
		return number < 16 ? 3ull << ( 32 + number * 2 ) : 0;

	if ( size == arm32::bank::Q )
		return number < 8 ? 15ull << ( 32 + number * 4 ) : 0;

	return 0;

}

uint64_t decompiler::arm32_reg_bit ( const arm32::operand& item ) {

	switch ( item.type ) {

		case arm32::kind::REG:
			return item.reg < 16 ? 1ull << item.reg : 0;

		case arm32::kind::FP:
			return arm32_fp_bits ( item.size, item.reg );

		default:
			return 0;

	}

}

bool decompiler::arm32_writes_flags ( const arm32::instruction& ins, a32 kind ) {

	return ins.flags || kind == a32::CMP || kind == a32::CMN || kind == a32::TST || kind == a32::TEQ || kind == a32::VMRS;

}

bool decompiler::arm32_is_return ( const arm32::instruction& ins, a32 kind ) {

	if ( kind == a32::BX )
		return ins.count && ins.operands [ 0 ].type == arm32::kind::REG && ins.operands [ 0 ].reg == 14;

	if ( kind == a32::POP || kind == a32::LDM ) {

		for ( int32_t i = 0; i < ins.count; i++ ) {

			if ( ins.operands [ i ].type == arm32::kind::LIST && ( ins.operands [ i ].mask & 0x8000 ) )
				return true;

		}

	}

	if ( kind == a32::MOV && ins.count >= 2 && ins.operands [ 0 ].type == arm32::kind::REG && ins.operands [ 0 ].reg == 15 && ins.operands [ 1 ].type == arm32::kind::REG && ins.operands [ 1 ].reg == 14 )
		return true;

	if ( kind == a32::LOAD && ins.count >= 2 && ins.operands [ 0 ].type == arm32::kind::REG && ins.operands [ 0 ].reg == 15 && ins.operands [ 1 ].type == arm32::kind::MEM && ins.operands [ 1 ].reg == 13 )
		return true;

	return false;

}

bool decompiler::arm32_is_call ( a32 kind ) {

	return kind == a32::BL || kind == a32::BLX;

}

void decompiler::arm32_effects ( const arm32::instruction& ins, a32 kind, uint64_t& use, uint64_t& def ) {

	use = 0;
	def = 0;

	auto memory_uses = [ & ] ( const arm32::operand& item ) {

		if ( item.reg < 15 )
			use |= 1ull << item.reg;

		if ( item.has_index )
			use |= 1ull << item.index;

		if ( item.writeback || item.mode != arm32::addressing::OFFSET )
			def |= item.reg < 15 ? 1ull << item.reg : 0;

	};

	auto vlist_bits = [ & ] ( const arm32::operand& item ) {

		uint64_t bits = 0;

		for ( uint32_t k = 0; k < item.count; k++ )
			bits |= arm32_fp_bits ( item.size, item.reg + k * item.stride );

		return bits;

	};

	int32_t first_use = 1;
	int32_t defined = 1;

	switch ( kind ) {

		case a32::CMP:
		case a32::CMN:
		case a32::TST:
		case a32::TEQ:
		case a32::VCMP:
		case a32::B:
		case a32::BX:
		case a32::CBZ:
		case a32::CBNZ:
		case a32::TBB:
		case a32::TBH:
		case a32::BLX:
		case a32::STORE:
		case a32::VSTR:
		case a32::STM:
		case a32::LDM:
		case a32::PUSH:
		case a32::POP:
		case a32::VPUSH:
		case a32::VPOP:
		case a32::VLDM:
		case a32::VSTM:
			first_use = 0;
			defined = 0;
			break;

		case a32::UMULL:
		case a32::SMULL:
		case a32::UMLAL:
		case a32::SMLAL:
			first_use = 2;
			defined = 2;
			break;

		case a32::LOAD:
			defined = arm32_access ( ins ).pair ? 2 : 1;
			first_use = defined;
			break;

		case a32::BL:
		case a32::IT:
		case a32::NOP:
		case a32::BARRIER:
		case a32::VMRS:
			return;

		case a32::SVC:
			use = 0xFF;
			def = 1;
			return;

		default:
			break;

	}

	if ( kind == a32::VMOV && ins.count == 4 ) {

		defined = 2;
		first_use = 2;

	}

	for ( int32_t i = 0; i < ins.count; i++ ) {

		const arm32::operand& item = ins.operands [ i ];

		if ( item.type == arm32::kind::MEM ) {

			memory_uses ( item );

			continue;

		}

		if ( item.type == arm32::kind::LIST ) {

			uint64_t mask = item.mask & 0x7FFF;

			if ( kind == a32::LDM || kind == a32::POP )
				def |= mask;
			else
				use |= mask;

			continue;

		}

		if ( item.type == arm32::kind::VLIST ) {

			if ( kind == a32::VPOP || kind == a32::VLDM )
				def |= vlist_bits ( item );
			else
				use |= vlist_bits ( item );

			continue;

		}

		if ( item.type == arm32::kind::REG && item.shift_register )
			use |= 1ull << item.shift_reg;

		uint64_t bit = arm32_reg_bit ( item );

		if ( !bit )
			continue;

		if ( i < defined && i >= 0 ) {

			def |= bit;

			if ( i >= first_use || kind == a32::MOVT || kind == a32::BFI || kind == a32::UMLAL || kind == a32::SMLAL || kind == a32::VMLA || kind == a32::VMLS )
				use |= bit;

		} else
			use |= bit;

	}

	bool accumulating = kind == a32::ADD || kind == a32::ADC || kind == a32::SUB || kind == a32::SBC || kind == a32::RSB || kind == a32::AND || kind == a32::ORR || kind == a32::EOR || kind == a32::BIC || kind == a32::ORN || kind == a32::LSL || kind == a32::LSR || kind == a32::ASR || kind == a32::ROR || kind == a32::MUL;

	if ( accumulating && ins.count == 2 )
		use |= arm32_reg_bit ( ins.operands [ 0 ] );

	if ( ( kind == a32::LDM || kind == a32::STM || kind == a32::VLDM || kind == a32::VSTM ) && ins.count && ins.operands [ 0 ].type == arm32::kind::REG ) {

		use |= 1ull << ins.operands [ 0 ].reg;

		if ( ins.operands [ 0 ].writeback )
			def |= 1ull << ins.operands [ 0 ].reg;

	}

	if ( kind == a32::PUSH || kind == a32::POP || kind == a32::VPUSH || kind == a32::VPOP ) {

		use |= 1ull << 13;
		def |= 1ull << 13;

	}

	if ( ins.condition < 14 && ins.control == arm32::flow::NONE )
		use |= def;

	use &= ~( 1ull << 15 );
	def &= ~( 1ull << 15 );

}