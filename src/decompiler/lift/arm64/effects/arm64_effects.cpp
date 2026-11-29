#include "decompiler/lift/arm64/effects/arm64_effects.h"
#include "decompiler/builder/builder.h"

const decompiler::a64_name decompiler::a64_names [ ] = {
	{ "nop", decompiler::a64::NOP }, { "yield", decompiler::a64::NOP }, { "wfe", decompiler::a64::NOP }, { "wfi", decompiler::a64::NOP },
	{ "sev", decompiler::a64::NOP }, { "sevl", decompiler::a64::NOP }, { "dgh", decompiler::a64::NOP }, { "xpaclri", decompiler::a64::NOP },
	{ "pacia1716", decompiler::a64::NOP }, { "pacib1716", decompiler::a64::NOP }, { "autia1716", decompiler::a64::NOP }, { "autib1716", decompiler::a64::NOP },
	{ "esb", decompiler::a64::NOP }, { "psb", decompiler::a64::NOP }, { "tsb", decompiler::a64::NOP }, { "csdb", decompiler::a64::NOP },
	{ "clrbhb", decompiler::a64::NOP }, { "paciaz", decompiler::a64::NOP }, { "paciasp", decompiler::a64::NOP }, { "pacibz", decompiler::a64::NOP },
	{ "pacibsp", decompiler::a64::NOP }, { "autiaz", decompiler::a64::NOP }, { "autiasp", decompiler::a64::NOP }, { "autibz", decompiler::a64::NOP },
	{ "autibsp", decompiler::a64::NOP }, { "bti", decompiler::a64::NOP }, { "hint", decompiler::a64::NOP }, { "clrex", decompiler::a64::NOP },
	{ "ssbb", decompiler::a64::NOP }, { "pssbb", decompiler::a64::NOP }, { "dsb", decompiler::a64::NOP }, { "dmb", decompiler::a64::NOP },
	{ "isb", decompiler::a64::NOP }, { "sb", decompiler::a64::NOP }, { "prfm", decompiler::a64::NOP }, { "prfum", decompiler::a64::NOP },
	{ "mov", decompiler::a64::MOV }, { "mvn", decompiler::a64::MVN }, { "movz", decompiler::a64::MOVZ }, { "movn", decompiler::a64::MOVN },
	{ "movk", decompiler::a64::MOVK }, { "adr", decompiler::a64::ADR }, { "adrp", decompiler::a64::ADRP }, { "add", decompiler::a64::ADD },
	{ "adds", decompiler::a64::ADDS }, { "sub", decompiler::a64::SUB }, { "subs", decompiler::a64::SUBS }, { "cmp", decompiler::a64::CMP },
	{ "cmn", decompiler::a64::CMN }, { "neg", decompiler::a64::NEG }, { "negs", decompiler::a64::NEGS }, { "adc", decompiler::a64::ADC },
	{ "adcs", decompiler::a64::ADCS }, { "sbc", decompiler::a64::SBC }, { "sbcs", decompiler::a64::SBCS }, { "ngc", decompiler::a64::NGC },
	{ "and", decompiler::a64::AND }, { "ands", decompiler::a64::ANDS }, { "orr", decompiler::a64::ORR }, { "eor", decompiler::a64::EOR },
	{ "bic", decompiler::a64::BIC }, { "bics", decompiler::a64::BICS }, { "orn", decompiler::a64::ORN }, { "eon", decompiler::a64::EON },
	{ "tst", decompiler::a64::TST }, { "lsl", decompiler::a64::LSL }, { "lsr", decompiler::a64::LSR }, { "asr", decompiler::a64::ASR },
	{ "ror", decompiler::a64::ROR }, { "extr", decompiler::a64::EXTR }, { "sxtb", decompiler::a64::SXTB }, { "sxth", decompiler::a64::SXTH },
	{ "sxtw", decompiler::a64::SXTW }, { "uxtb", decompiler::a64::UXTB }, { "uxth", decompiler::a64::UXTH }, { "ubfx", decompiler::a64::UBFX },
	{ "sbfx", decompiler::a64::SBFX }, { "ubfiz", decompiler::a64::UBFIZ }, { "sbfiz", decompiler::a64::SBFIZ }, { "bfi", decompiler::a64::BFI },
	{ "bfxil", decompiler::a64::BFXIL }, { "bfc", decompiler::a64::BFC }, { "mul", decompiler::a64::MUL }, { "mneg", decompiler::a64::MNEG },
	{ "madd", decompiler::a64::MADD }, { "msub", decompiler::a64::MSUB }, { "smull", decompiler::a64::SMULL }, { "umull", decompiler::a64::UMULL },
	{ "smaddl", decompiler::a64::SMADDL }, { "umaddl", decompiler::a64::UMADDL }, { "smsubl", decompiler::a64::SMSUBL }, { "umsubl", decompiler::a64::UMSUBL },
	{ "smnegl", decompiler::a64::SMNEGL }, { "umnegl", decompiler::a64::UMNEGL }, { "smulh", decompiler::a64::SMULH }, { "umulh", decompiler::a64::UMULH },
	{ "udiv", decompiler::a64::UDIV }, { "sdiv", decompiler::a64::SDIV }, { "csel", decompiler::a64::CSEL }, { "csinc", decompiler::a64::CSINC },
	{ "csinv", decompiler::a64::CSINV }, { "csneg", decompiler::a64::CSNEG }, { "cset", decompiler::a64::CSET }, { "csetm", decompiler::a64::CSETM },
	{ "cinc", decompiler::a64::CINC }, { "cinv", decompiler::a64::CINV }, { "cneg", decompiler::a64::CNEG }, { "ccmp", decompiler::a64::CCMP },
	{ "ccmn", decompiler::a64::CCMN }, { "clz", decompiler::a64::CLZ }, { "cls", decompiler::a64::CLS }, { "rbit", decompiler::a64::RBIT },
	{ "rev", decompiler::a64::REV }, { "rev16", decompiler::a64::REV16 }, { "rev32", decompiler::a64::REV32 }, { "ctz", decompiler::a64::CTZ },
	{ "cnt", decompiler::a64::CNT }, { "abs", decompiler::a64::ABS }, { "b", decompiler::a64::B }, { "bl", decompiler::a64::BL },
	{ "br", decompiler::a64::BR }, { "blr", decompiler::a64::BLR }, { "braaz", decompiler::a64::BR }, { "brabz", decompiler::a64::BR },
	{ "blraaz", decompiler::a64::BLR }, { "blrabz", decompiler::a64::BLR }, { "braa", decompiler::a64::BR }, { "brab", decompiler::a64::BR },
	{ "blraa", decompiler::a64::BLR }, { "blrab", decompiler::a64::BLR }, { "ret", decompiler::a64::RET }, { "retaa", decompiler::a64::RET },
	{ "retab", decompiler::a64::RET }, { "cbz", decompiler::a64::CBZ }, { "cbnz", decompiler::a64::CBNZ }, { "tbz", decompiler::a64::TBZ },
	{ "tbnz", decompiler::a64::TBNZ }, { "fmov", decompiler::a64::FMOV }, { "fadd", decompiler::a64::FADD }, { "fsub", decompiler::a64::FSUB },
	{ "fmul", decompiler::a64::FMUL }, { "fdiv", decompiler::a64::FDIV }, { "fnmul", decompiler::a64::FNMUL }, { "fneg", decompiler::a64::FNEG },
	{ "fabs", decompiler::a64::FABS }, { "fsqrt", decompiler::a64::FSQRT }, { "fmadd", decompiler::a64::FMADD }, { "fmsub", decompiler::a64::FMSUB },
	{ "fnmadd", decompiler::a64::FNMADD }, { "fnmsub", decompiler::a64::FNMSUB }, { "fmax", decompiler::a64::FMAX }, { "fmin", decompiler::a64::FMIN },
	{ "fmaxnm", decompiler::a64::FMAXNM }, { "fminnm", decompiler::a64::FMINNM }, { "fcvt", decompiler::a64::FCVT }, { "scvtf", decompiler::a64::SCVTF },
	{ "ucvtf", decompiler::a64::UCVTF }, { "fcvtzs", decompiler::a64::FCVTZS }, { "fcvtzu", decompiler::a64::FCVTZU }, { "fcvtas", decompiler::a64::FCVTAS },
	{ "fcvtau", decompiler::a64::FCVTAU }, { "fcvtms", decompiler::a64::FCVTMS }, { "fcvtmu", decompiler::a64::FCVTMU }, { "fcvtps", decompiler::a64::FCVTPS },
	{ "fcvtpu", decompiler::a64::FCVTPU }, { "fcvtns", decompiler::a64::FCVTNS }, { "fcvtnu", decompiler::a64::FCVTNU }, { "frintm", decompiler::a64::FRINTM },
	{ "frintp", decompiler::a64::FRINTP }, { "frintz", decompiler::a64::FRINTZ }, { "frinta", decompiler::a64::FRINTA }, { "frintn", decompiler::a64::FRINTN },
	{ "frintx", decompiler::a64::FRINTX }, { "frinti", decompiler::a64::FRINTI }, { "fcmp", decompiler::a64::FCMP }, { "fcmpe", decompiler::a64::FCMPE },
	{ "fccmp", decompiler::a64::FCCMP }, { "fccmpe", decompiler::a64::FCCMPE }, { "fcsel", decompiler::a64::FCSEL }, { "movi", decompiler::a64::MOVI },
	{ "svc", decompiler::a64::SVC }, { "brk", decompiler::a64::BRK }, { "udf", decompiler::a64::UDF }, { "hlt", decompiler::a64::HLT },
	{ "mrs", decompiler::a64::MRS }, { "msr", decompiler::a64::MSR },
};

const int32_t decompiler::a64_name_count = static_cast < int32_t > ( sizeof ( a64_names ) / sizeof ( a64_names [ 0 ] ) );

const char* const decompiler::a64_load_bases [ ] = { "ldr", "ldur", "ldar", "ldapr", "ldapur", "ldtr", "ldxr", "ldaxr", "ldlar" };

const int32_t decompiler::a64_load_base_count = static_cast < int32_t > ( sizeof ( a64_load_bases ) / sizeof ( a64_load_bases [ 0 ] ) );

const char* const decompiler::a64_store_bases [ ] = { "str", "stur", "stlr", "stlur", "sttr", "stllr" };

const int32_t decompiler::a64_store_base_count = static_cast < int32_t > ( sizeof ( a64_store_bases ) / sizeof ( a64_store_bases [ 0 ] ) );

const char* const decompiler::a64_suffixes [ 6 ] = { "", "b", "h", "sb", "sh", "sw" };

const char* const decompiler::a64_merging_names [ ] = {
	"mla", "mls", "bsl", "bit", "bif", "usra", "ssra", "ursra", "srsra", "umlal", "smlal", "umlal2", "smlal2", "umlsl", "smlsl",
	"umlsl2", "smlsl2", "uadalp", "sadalp", "fmla", "fmls", "sli", "sri", "tbx", "xtn2", "shrn2", "rshrn2", "sqxtn2", "uqxtn2",
	"sqxtun2", "sqshrn2", "uqshrn2", "sqrshrn2", "uqrshrn2", "sqshrun2", "sqrshrun2", "fcvtn2", "fcvtxn2", "sqdmlal", "sqdmlal2",
	"sqdmlsl", "sqdmlsl2", "sqrdmlah", "sqrdmlsh", "sdot", "udot", "usdot", "sudot", "fmlal", "fmlsl", "fmlal2", "fmlsl2", "fcmla",
	"bfmlalb", "bfmlalt", "bfdot", "smmla", "ummla", "usmmla", "bfmmla", "addhn2", "subhn2", "raddhn2", "rsubhn2", "saba", "uaba",
	"sabal", "uabal", "sabal2", "uabal2", "aese", "aesd", "sha1c", "sha1p", "sha1m", "sha1su0", "sha1su1", "sha256h", "sha256h2",
	"sha256su0", "sha256su1", "sha512h", "sha512h2", "sha512su0", "sha512su1", "sm3partw1", "sm3partw2", "sm4e", "eor3", "bcax",
	"movk", "ins"
};

const int32_t decompiler::a64_merging_count = static_cast < int32_t > ( sizeof ( a64_merging_names ) / sizeof ( a64_merging_names [ 0 ] ) );

bool decompiler::a64_merging ( const char* name ) {

	for ( int32_t i = 0; i < a64_merging_count; i++ ) {

		if ( a64_same_name ( a64_merging_names [ i ], name ) )
			return true;

	}

	return false;

}

bool decompiler::a64_same_name ( const char* a, const char* b ) {

	while ( *a && *a == *b ) {

		a++;
		b++;

	}

	return *a == *b;

}

bool decompiler::a64_joined_name ( const char* text, const char* head, const char* tail ) {

	while ( *head && *head == *text ) {

		head++;
		text++;

	}

	return !*head && a64_same_name ( text, tail );

}

void decompiler::a64_operand_regs ( const arm64::operand& item, uint64_t& mask ) {

	if ( item.type == arm64::kind::REG || item.type == arm64::kind::VECTOR || item.type == arm64::kind::ELEMENT ) {

		mask |= a64_bit ( a64_slot ( item ) );

		return;

	}

	if ( item.type == arm64::kind::LIST ) {

		for ( int32_t k = 0; k < item.count; k++ )
			mask |= 1ull << ( 32 + ( ( item.reg + k ) & 31 ) );

		return;

	}

	if ( item.type == arm64::kind::MEM ) {

		if ( item.reg != 31 )
			mask |= 1ull << item.reg;

		if ( ( item.mode == arm64::addressing::REGISTER || item.mode == arm64::addressing::POST_REGISTER ) && item.index != 31 )
			mask |= 1ull << item.index;

	}

}

uint64_t decompiler::a64_bit ( int32_t slot ) {

	return slot >= 0 && slot < 64 && slot != 31 ? 1ull << slot : 0;

}

decompiler::a64 decompiler::a64_kind ( const arm64::instruction& ins ) {

	if ( ins.name [ 0 ] == 'b' && ( ins.name [ 1 ] == '.' || ( ins.name [ 1 ] == 'c' && ins.name [ 2 ] == '.' ) ) )
		return a64::BCOND;

	for ( int32_t i = 0; i < a64_name_count; i++ ) {

		const a64_name& item = a64_names [ i ];

		if ( item.text [ 0 ] == ins.name [ 0 ] && a64_same_name ( item.text, ins.name ) )
			return item.kind;

	}

	a64_access access;

	if ( a64_memory ( ins, access ) )
		return access.load ? a64::LOAD : a64::STORE;

	return a64::OTHER;

}

uint8_t decompiler::a64_width ( arm64::bank size ) {

	switch ( size ) {

		case arm64::bank::X:
		case arm64::bank::D:
			return 8;

		case arm64::bank::W:
		case arm64::bank::S:
			return 4;

		case arm64::bank::H:
			return 2;

		case arm64::bank::B:
			return 1;

		case arm64::bank::Q:
		case arm64::bank::V:
			return 16;

		default:
			return 8;

	}

}

bool decompiler::a64_zero ( const arm64::operand& item ) {

	return item.type == arm64::kind::REG && item.reg == 31 && !item.stack && ( item.size == arm64::bank::X || item.size == arm64::bank::W );

}

bool decompiler::a64_stack ( const arm64::operand& item ) {

	return item.type == arm64::kind::REG && item.reg == 31 && item.stack && ( item.size == arm64::bank::X || item.size == arm64::bank::W );

}

int32_t decompiler::a64_slot ( const arm64::operand& item ) {

	if ( item.type == arm64::kind::VECTOR || item.type == arm64::kind::ELEMENT )
		return 32 + ( item.reg & 31 );

	if ( item.type != arm64::kind::REG )
		return -1;

	if ( item.size == arm64::bank::X || item.size == arm64::bank::W )
		return item.reg == 31 ? -1 : item.reg;

	return 32 + ( item.reg & 31 );

}

bool decompiler::a64_memory ( const arm64::instruction& ins, a64_access& out ) {

	out = a64_access ( );

	if ( ins.count < 2 || ( ins.operands [ ins.count - 1 ].type != arm64::kind::MEM && ins.operands [ ins.count - 1 ].type != arm64::kind::LABEL ) )
		return false;

	const char* text = ins.name;

	if ( ins.operands [ ins.count - 1 ].type == arm64::kind::LABEL && !a64_same_name ( text, "ldr" ) && !a64_same_name ( text, "ldrsw" ) )
		return false;
	bool load = text [ 0 ] == 'l' && text [ 1 ] == 'd';
	bool store = text [ 0 ] == 's' && text [ 1 ] == 't';

	if ( !load && !store )
		return false;

	int32_t matched = -1;

	if ( a64_same_name ( text, "ldp" ) || a64_same_name ( text, "ldnp" ) || a64_same_name ( text, "stp" ) || a64_same_name ( text, "stnp" ) )
		out.pair = true;
	else if ( a64_same_name ( text, "ldpsw" ) ) {

		out.pair = true;
		out.size = 4;
		out.bits = SIGNED;

	} else {

		const char* const* bases = load ? a64_load_bases : a64_store_bases;
		int32_t count = load ? a64_load_base_count : a64_store_base_count;

		for ( int32_t i = 0; i < count && matched < 0; i++ ) {

			for ( int32_t s = 0; s < 6 && matched < 0; s++ ) {

				if ( ( !load && s >= 3 ) || !a64_joined_name ( text, bases [ i ], a64_suffixes [ s ] ) )
					continue;

				matched = s;

			}

		}

		if ( matched < 0 )
			return false;

		static const uint8_t sizes [ 6 ] = { 0, 1, 2, 1, 2, 4 };

		out.size = sizes [ matched ];

		if ( matched >= 3 )
			out.bits = SIGNED;

	}

	const arm64::operand& first = ins.operands [ 0 ];

	if ( first.type != arm64::kind::REG )
		return false;

	if ( !out.size )
		out.size = a64_width ( first.size );

	if ( first.size != arm64::bank::X && first.size != arm64::bank::W )
		out.bits |= FLOATING;

	out.load = load;

	return true;

}

int32_t decompiler::a64_memory_index ( const arm64::instruction& ins ) {

	for ( int32_t i = 0; i < ins.count; i++ ) {

		if ( ins.operands [ i ].type == arm64::kind::MEM )
			return i;

	}

	return -1;

}

void decompiler::a64_effects ( const arm64::instruction& ins, a64 kind, uint64_t& use, uint64_t& def ) {

	use = 0;
	def = 0;

	switch ( kind ) {

		case a64::NOP:
		case a64::BRK:
		case a64::UDF:
		case a64::HLT:
		case a64::B:
		case a64::BCOND:
			return;

		case a64::SVC:
			use = 0x1FFull;
			def = 1ull;
			return;

		case a64::RET:
		case a64::BL:
			return;

		case a64::BR:
		case a64::BLR:
		case a64::CBZ:
		case a64::CBNZ:
		case a64::TBZ:
		case a64::TBNZ:
		case a64::CMP:
		case a64::CMN:
		case a64::TST:
		case a64::CCMP:
		case a64::CCMN:
		case a64::FCMP:
		case a64::FCMPE:
		case a64::FCCMP:
		case a64::FCCMPE:
		case a64::MSR:

			for ( int32_t i = 0; i < ins.count; i++ )
				a64_operand_regs ( ins.operands [ i ], use );

			return;

		case a64::STORE: {

			a64_access access;

			a64_memory ( ins, access );

			for ( int32_t i = 0; i < ins.count; i++ )
				a64_operand_regs ( ins.operands [ i ], use );

			int32_t at = a64_memory_index ( ins );

			if ( at >= 0 && ( ins.operands [ at ].mode == arm64::addressing::PRE || ins.operands [ at ].mode == arm64::addressing::POST || ins.operands [ at ].mode == arm64::addressing::POST_REGISTER ) && ins.operands [ at ].reg != 31 )
				def |= 1ull << ins.operands [ at ].reg;

			return;

		}

		case a64::LOAD: {

			a64_access access;

			a64_memory ( ins, access );

			int32_t at = a64_memory_index ( ins );

			if ( at >= 0 )
				a64_operand_regs ( ins.operands [ at ], use );

			def |= a64_bit ( a64_slot ( ins.operands [ 0 ] ) );

			if ( access.pair && ins.count >= 3 )
				def |= a64_bit ( a64_slot ( ins.operands [ 1 ] ) );

			if ( at >= 0 && ( ins.operands [ at ].mode == arm64::addressing::PRE || ins.operands [ at ].mode == arm64::addressing::POST || ins.operands [ at ].mode == arm64::addressing::POST_REGISTER ) && ins.operands [ at ].reg != 31 )
				def |= 1ull << ins.operands [ at ].reg;

			return;

		}

		default:
			break;

	}

	if ( !ins.count )
		return;

	const char* text = ins.name;

	if ( kind == a64::OTHER && ins.count == 2 && ins.operands [ 0 ].type == arm64::kind::LIST && ins.operands [ 1 ].type == arm64::kind::MEM && ( text [ 0 ] == 'l' || text [ 0 ] == 's' ) ) {

		const arm64::operand& m = ins.operands [ 1 ];
		uint64_t listed = 0;

		a64_operand_regs ( m, use );
		a64_operand_regs ( ins.operands [ 0 ], listed );

		if ( text [ 0 ] == 'l' ) {

			def |= listed;

			if ( ins.operands [ 0 ].indexed )
				use |= listed;

		} else
			use |= listed;

		if ( ( m.mode == arm64::addressing::PRE || m.mode == arm64::addressing::POST || m.mode == arm64::addressing::POST_REGISTER ) && m.reg != 31 )
			def |= 1ull << m.reg;

		return;

	}

	bool swaps = ( text [ 0 ] == 'l' && text [ 1 ] == 'd' && ( text [ 2 ] == 'a' || text [ 2 ] == 'c' || text [ 2 ] == 'e' || text [ 2 ] == 's' || text [ 2 ] == 'u' ) && ins.count == 3 ) || ( text [ 0 ] == 's' && text [ 1 ] == 'w' && text [ 2 ] == 'p' );

	if ( kind == a64::OTHER && swaps && ins.operands [ 2 ].type == arm64::kind::MEM ) {

		a64_operand_regs ( ins.operands [ 0 ], use );
		a64_operand_regs ( ins.operands [ 2 ], use );
		a64_operand_regs ( ins.operands [ 1 ], def );

		return;

	}

	for ( int32_t i = 1; i < ins.count; i++ )
		a64_operand_regs ( ins.operands [ i ], use );

	const arm64::operand& target = ins.operands [ 0 ];
	uint64_t written = 0;

	a64_operand_regs ( target, written );

	bool merges = kind == a64::MOVK || kind == a64::BFI || kind == a64::BFXIL || kind == a64::BFC || target.type == arm64::kind::ELEMENT || kind == a64::OTHER;

	if ( kind == a64::OTHER && target.type == arm64::kind::REG && ( target.size == arm64::bank::X || target.size == arm64::bank::W ) )
		merges = text [ 0 ] == 'c' && text [ 1 ] == 'a' && text [ 2 ] == 's';
	else if ( kind == a64::OTHER && ( target.type == arm64::kind::VECTOR || target.type == arm64::kind::REG ) )
		merges = a64_merging ( text );

	if ( merges )
		use |= written;

	def |= written;

	if ( kind == a64::OTHER && target.type == arm64::kind::LIST )
		use |= written;

}
