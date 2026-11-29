#include "arm64/printer/printer.h"
#include "arm64/decoder/decoder.h"

const arm64::system_name arm64::system_names [ ] = {
	{ 0x8012, "mdscr_el1" },
	{ 0xC000, "midr_el1" },
	{ 0xC005, "mpidr_el1" },
	{ 0xC006, "revidr_el1" },
	{ 0xC020, "id_aa64pfr0_el1" },
	{ 0xC021, "id_aa64pfr1_el1" },
	{ 0xC028, "id_aa64dfr0_el1" },
	{ 0xC030, "id_aa64isar0_el1" },
	{ 0xC031, "id_aa64isar1_el1" },
	{ 0xC032, "id_aa64isar2_el1" },
	{ 0xC038, "id_aa64mmfr0_el1" },
	{ 0xC039, "id_aa64mmfr1_el1" },
	{ 0xC03A, "id_aa64mmfr2_el1" },
	{ 0xC080, "sctlr_el1" },
	{ 0xC081, "actlr_el1" },
	{ 0xC082, "cpacr_el1" },
	{ 0xC100, "ttbr0_el1" },
	{ 0xC101, "ttbr1_el1" },
	{ 0xC102, "tcr_el1" },
	{ 0xC200, "spsr_el1" },
	{ 0xC201, "elr_el1" },
	{ 0xC208, "sp_el0" },
	{ 0xC210, "spsel" },
	{ 0xC212, "currentel" },
	{ 0xC213, "pan" },
	{ 0xC214, "uao" },
	{ 0xC290, "esr_el1" },
	{ 0xC300, "far_el1" },
	{ 0xC3A0, "par_el1" },
	{ 0xC510, "mair_el1" },
	{ 0xC600, "vbar_el1" },
	{ 0xC681, "contextidr_el1" },
	{ 0xC684, "tpidr_el1" },
	{ 0xC708, "cntkctl_el1" },
	{ 0xD801, "ctr_el0" },
	{ 0xD807, "dczid_el0" },
	{ 0xD920, "rndr" },
	{ 0xD921, "rndrrs" },
	{ 0xDA10, "nzcv" },
	{ 0xDA11, "daif" },
	{ 0xDA15, "dit" },
	{ 0xDA16, "ssbs" },
	{ 0xDA17, "tco" },
	{ 0xDA20, "fpcr" },
	{ 0xDA21, "fpsr" },
	{ 0xDCE8, "pmccntr_el0" },
	{ 0xDE82, "tpidr_el0" },
	{ 0xDE83, "tpidrro_el0" },
	{ 0xDF00, "cntfrq_el0" },
	{ 0xDF01, "cntpct_el0" },
	{ 0xDF02, "cntvct_el0" },
	{ 0xDF10, "cntp_tval_el0" },
	{ 0xDF11, "cntp_ctl_el0" },
	{ 0xDF12, "cntp_cval_el0" },
	{ 0xDF18, "cntv_tval_el0" },
	{ 0xDF19, "cntv_ctl_el0" },
	{ 0xDF1A, "cntv_cval_el0" },
	{ 0xE080, "sctlr_el2" },
	{ 0xE088, "hcr_el2" },
	{ 0xE200, "spsr_el2" },
	{ 0xE201, "elr_el2" },
	{ 0xE290, "esr_el2" },
	{ 0xE300, "far_el2" },
	{ 0xE600, "vbar_el2" },
	{ 0xE682, "tpidr_el2" },
	{ 0xF080, "sctlr_el3" },
	{ 0xF088, "scr_el3" },
};

const int32_t arm64::system_name_count = sizeof ( system_names ) / sizeof ( system_names [ 0 ] );

const char* arm64::layout_name ( layout form ) {

	static const char* const names [ 12 ] = { "", "8b", "16b", "4h", "8h", "2s", "4s", "1d", "2d", "1q", "4b", "2h" };

	return names [ static_cast < int32_t > ( form ) ];

}

const char* arm64::shift_name ( shift modifier ) {

	static const char* const names [ 14 ] = { "", "lsl", "lsr", "asr", "ror", "msl", "uxtb", "uxth", "uxtw", "uxtx", "sxtb", "sxth", "sxtw", "sxtx" };

	return names [ static_cast < int32_t > ( modifier ) ];

}

wchar_t arm64::bank_letter ( bank size ) {

	static const wchar_t letters [ 9 ] = { L'?', L'x', L'w', L'b', L'h', L's', L'd', L'q', L'v' };

	return letters [ static_cast < int32_t > ( size ) ];

}

const char* arm64::system_register_name ( uint32_t code ) {

	for ( int32_t i = 0; i < system_name_count; i++ ) {

		if ( system_names [ i ].code == code )
			return system_names [ i ].text;

	}

	return nullptr;

}

void arm64::put_decimal ( text_line& out, uint64_t value ) {

	wchar_t reverse [ 24 ];
	int32_t count = 0;

	do {

		reverse [ count++ ] = static_cast < wchar_t > ( L'0' + value % 10 );
		value /= 10;

	} while ( value );

	while ( count )
		out.put ( reverse [ --count ] );

}

void arm64::put_hex ( text_line& out, uint64_t value, bool prefix_small ) {

	static const wchar_t digits [ ] = L"0123456789abcdef";
	wchar_t reverse [ 20 ];
	int32_t count = 0;

	if ( value < 10 && !prefix_small ) {

		out.put ( static_cast < wchar_t > ( L'0' + value ) );

		return;

	}

	do {

		reverse [ count++ ] = digits [ value & 15 ];
		value >>= 4;

	} while ( value );

	out.put ( L"0x" );

	while ( count )
		out.put ( reverse [ --count ] );

}

void arm64::put_immediate ( text_line& out, int64_t value, bool plain ) {

	out.put ( L'#' );

	if ( !plain && value < 0 ) {

		out.put ( L'-' );
		put_hex ( out, 0 - static_cast < uint64_t > ( value ), false );

		return;

	}

	put_hex ( out, static_cast < uint64_t > ( value ), false );

}

void arm64::put_float ( text_line& out, int64_t imm8 ) {

	out.put ( L'#' );

	if ( imm8 < 0 ) {

		out.put ( L"0.0" );

		return;

	}

	uint32_t bits = static_cast < uint32_t > ( imm8 ) & 0xFF;
	uint32_t numerator = 16 + ( bits & 15 );
	int32_t exponent = ( bits & 0x40 ) ? static_cast < int32_t > ( ( bits >> 4 ) & 3 ) - 3 : static_cast < int32_t > ( ( bits >> 4 ) & 3 ) + 1;
	int32_t places = 4 - exponent;
	uint32_t mask = ( 1u << places ) - 1;
	uint32_t rest = numerator & mask;

	if ( bits & 0x80 )
		out.put ( L'-' );

	put_decimal ( out, numerator >> places );
	out.put ( L'.' );

	if ( !rest ) {

		out.put ( L'0' );

		return;

	}

	while ( rest ) {

		rest *= 10;
		out.put ( static_cast < wchar_t > ( L'0' + ( rest >> places ) ) );
		rest &= mask;

	}

}

void arm64::put_register ( text_line& out, bank size, uint32_t number, bool stack ) {

	if ( number == 31 && size == bank::X ) {

		out.put ( stack ? L"sp" : L"xzr" );

		return;

	}

	if ( number == 31 && size == bank::W ) {

		out.put ( stack ? L"wsp" : L"wzr" );

		return;

	}

	out.put ( bank_letter ( size ) );
	put_decimal ( out, number );

}

void arm64::put_vector ( text_line& out, uint32_t number, layout form ) {

	out.put ( L'v' );
	put_decimal ( out, number & 31 );
	out.put ( L'.' );
	out.put ( layout_name ( form ) );

}

void arm64::put_list ( text_line& out, const operand& item ) {

	out.put ( L'{' );

	for ( int32_t i = 0; i < item.count; i++ ) {

		if ( i )
			out.put ( L", " );

		if ( item.indexed ) {

			out.put ( L'v' );
			put_decimal ( out, ( item.reg + i ) & 31 );
			out.put ( L'.' );
			out.put ( bank_letter ( item.size ) );

		} else
			put_vector ( out, item.reg + i, item.form );

	}

	out.put ( L'}' );

	if ( item.indexed ) {

		out.put ( L'[' );
		put_decimal ( out, item.lane );
		out.put ( L']' );

	}

}

void arm64::put_modifier ( text_line& out, const operand& item ) {

	if ( item.modifier == shift::NONE )
		return;

	if ( item.type == kind::IMM && !item.explicit_amount )
		return;

	out.put ( L',' );
	out.put ( shift_name ( item.modifier ) );

	if ( item.explicit_amount ) {

		out.put ( L'#' );
		put_decimal ( out, item.amount );

	}

}

void arm64::put_memory ( text_line& out, const operand& item ) {

	out.put ( L'[' );
	put_register ( out, bank::X, item.reg, true );

	switch ( item.mode ) {

		case addressing::OFFSET:

			if ( item.value ) {

				out.put ( L',' );
				put_immediate ( out, item.value, false );

			}

			out.put ( L']' );

			break;

		case addressing::PRE:
			out.put ( L',' );
			put_immediate ( out, item.value, false );
			out.put ( L"]!" );

			break;

		case addressing::POST:
			out.put ( L"]," );
			put_immediate ( out, item.value, false );

			break;

		case addressing::REGISTER:
			out.put ( L',' );
			put_register ( out, item.index_size, item.index, false );
			put_modifier ( out, item );
			out.put ( L']' );

			break;

		case addressing::POST_REGISTER:
			out.put ( L"]," );
			put_register ( out, bank::X, item.index, false );

			break;

	}

}

void arm64::put_operand ( text_line& out, const instruction& ins, const operand& item, namer name, void* context ) {

	switch ( item.type ) {

		case kind::REG:
			put_register ( out, item.size, item.reg, item.stack );
			put_modifier ( out, item );

			break;

		case kind::VECTOR:
			put_vector ( out, item.reg, item.form );

			break;

		case kind::ELEMENT:
			out.put ( L'v' );
			put_decimal ( out, item.reg );
			out.put ( L'.' );

			if ( item.form != layout::NONE )
				out.put ( layout_name ( item.form ) );
			else
				out.put ( bank_letter ( item.size ) );

			out.put ( L'[' );
			put_decimal ( out, item.lane );
			out.put ( L']' );

			break;

		case kind::LIST:
			put_list ( out, item );

			break;

		case kind::IMM:
			put_immediate ( out, item.value, item.plain );
			put_modifier ( out, item );

			break;

		case kind::FLOAT:
			put_float ( out, item.value );

			break;

		case kind::MEM:
			put_memory ( out, item );

			break;

		case kind::LABEL: {

			wchar_t text [ 160 ];
			uint64_t address = static_cast < uint64_t > ( item.value );

			if ( name && name ( context, address, text, 160 ) )
				out.put ( text );
			else
				put_hex ( out, address, true );

			break;

		}

		case kind::COND:
			out.put ( conditions [ item.value & 15 ] );

			break;

		case kind::SYSREG: {

			uint32_t code = static_cast < uint32_t > ( item.value );
			const char* text = system_register_name ( code );

			if ( text ) {

				out.put ( text );

				break;

			}

			out.put ( L's' );
			put_decimal ( out, ( code >> 14 ) & 3 );
			out.put ( L'_' );
			put_decimal ( out, ( code >> 11 ) & 7 );
			out.put ( L"_c" );
			put_decimal ( out, ( code >> 7 ) & 15 );
			out.put ( L"_c" );
			put_decimal ( out, ( code >> 3 ) & 15 );
			out.put ( L'_' );
			put_decimal ( out, code & 7 );

			break;

		}

		case kind::CONTROL:
			out.put ( L'c' );
			put_decimal ( out, static_cast < uint64_t > ( item.value ) );

			break;

		case kind::NAME:
			out.put ( item.text );

			break;

		default:
			break;

	}

}

void arm64::format_text ( const instruction& ins, wchar_t* out, int32_t room, namer name, void* context ) {

	if ( !out || room <= 0 )
		return;

	text_line line = { out, room, 0 };

	out [ 0 ] = 0;

	if ( !ins.valid ( ) ) {

		line.put ( L"(bad)" );

		return;

	}

	line.put ( ins.name );

	for ( int32_t i = 0; i < ins.count; i++ ) {

		line.put ( i ? L", " : L" " );
		put_operand ( line, ins, ins.operands [ i ], name, context );

	}

}
