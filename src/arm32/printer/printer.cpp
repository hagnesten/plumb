#include "arm32/printer/printer.h"
#include "arm32/decoder/decoder.h"

const char* arm32::shift_name ( shift modifier ) {

	static const char* const names [ 6 ] = { "", "lsl", "lsr", "asr", "ror", "rrx" };

	return names [ static_cast < int32_t > ( modifier ) ];

}

const char* arm32::register_name ( uint32_t number ) {

	static const char* const names [ 16 ] = { "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r10", "r11", "r12", "sp", "lr", "pc" };

	return names [ number & 15 ];

}

wchar_t arm32::bank_letter ( bank size ) {

	static const wchar_t letters [ 5 ] = { L'?', L'r', L's', L'd', L'q' };

	return letters [ static_cast < int32_t > ( size ) ];

}

void arm32::put_decimal ( text_line& out, uint64_t value ) {

	wchar_t reverse [ 24 ];
	int32_t count = 0;

	do {

		reverse [ count++ ] = static_cast < wchar_t > ( L'0' + value % 10 );
		value /= 10;

	} while ( value );

	while ( count )
		out.put ( reverse [ --count ] );

}

void arm32::put_hex ( text_line& out, uint64_t value, bool prefix_small ) {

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

void arm32::put_immediate ( text_line& out, int64_t value, bool plain ) {

	out.put ( L'#' );

	if ( !plain && value < 0 ) {

		out.put ( L'-' );
		put_hex ( out, 0 - static_cast < uint64_t > ( value ), false );

		return;

	}

	put_hex ( out, static_cast < uint64_t > ( value ), false );

}

void arm32::put_float ( text_line& out, int64_t imm8 ) {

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

void arm32::put_register ( text_line& out, bank size, uint32_t number ) {

	if ( size == bank::R ) {

		out.put ( register_name ( number ) );

		return;

	}

	out.put ( bank_letter ( size ) );
	put_decimal ( out, number );

}

void arm32::put_modifier ( text_line& out, const operand& item ) {

	if ( item.modifier == shift::NONE )
		return;

	out.put ( L',' );
	out.put ( shift_name ( item.modifier ) );

	if ( item.modifier == shift::RRX )
		return;

	if ( item.shift_register ) {

		out.put ( L' ' );
		out.put ( register_name ( item.shift_reg ) );

		return;

	}

	out.put ( L'#' );
	put_decimal ( out, item.amount );

}

void arm32::put_list ( text_line& out, const operand& item ) {

	bool first = true;

	out.put ( L'{' );

	for ( uint32_t i = 0; i < 16; i++ ) {

		if ( !( item.mask & ( 1u << i ) ) )
			continue;

		if ( !first )
			out.put ( L", " );

		out.put ( register_name ( i ) );
		first = false;

	}

	out.put ( L'}' );

	if ( item.user )
		out.put ( L'^' );

}

void arm32::put_vector_list ( text_line& out, const operand& item ) {

	out.put ( L'{' );

	for ( int32_t i = 0; i < item.count; i++ ) {

		if ( i )
			out.put ( L", " );

		put_register ( out, item.size, item.reg + i * item.stride );

		if ( item.all_lanes )
			out.put ( L"[]" );
		else if ( item.has_lane ) {

			out.put ( L'[' );
			put_decimal ( out, item.lane );
			out.put ( L']' );

		}

	}

	out.put ( L'}' );

}

void arm32::put_memory ( text_line& out, const operand& item ) {

	out.put ( L'[' );
	out.put ( register_name ( item.reg ) );

	if ( item.align ) {

		out.put ( L':' );
		put_decimal ( out, item.align );

	}

	auto offset = [ & ] ( ) {

		out.put ( L',' );

		if ( item.has_index ) {

			if ( item.subtract )
				out.put ( L'-' );

			out.put ( register_name ( item.index ) );
			put_modifier ( out, item );

			return;

		}

		if ( item.negative_zero ) {

			out.put ( L"#-0" );

			return;

		}

		put_immediate ( out, item.value, false );

	};

	switch ( item.mode ) {

		case addressing::OFFSET:

			if ( item.has_index || item.value || item.negative_zero )
				offset ( );

			out.put ( L']' );

			if ( item.writeback )
				out.put ( L'!' );

			break;

		case addressing::PRE:
			offset ( );
			out.put ( L"]!" );

			break;

		case addressing::POST:
			out.put ( L']' );
			offset ( );

			break;

	}

}

void arm32::put_operand ( text_line& out, const instruction& ins, const operand& item, namer name, void* context ) {

	switch ( item.type ) {

		case kind::REG:
			put_register ( out, bank::R, item.reg );

			if ( item.writeback )
				out.put ( L'!' );

			put_modifier ( out, item );

			break;

		case kind::FP:
			put_register ( out, item.size, item.reg );

			break;

		case kind::SCALAR:
			put_register ( out, item.size, item.reg );
			out.put ( L'[' );
			put_decimal ( out, item.lane );
			out.put ( L']' );

			break;

		case kind::LIST:
			put_list ( out, item );

			break;

		case kind::VLIST:
			put_vector_list ( out, item );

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
			uint64_t address = static_cast < uint64_t > ( item.value ) & 0xFFFFFFFFull;

			if ( name && name ( context, address, text, 160 ) )
				out.put ( text );
			else
				put_hex ( out, address, true );

			break;

		}

		case kind::COND:
			out.put ( conditions [ item.value & 15 ] );

			break;

		case kind::NAME:
			out.put ( item.text );

			break;

		case kind::COPROC:
			out.put ( L'p' );
			put_decimal ( out, static_cast < uint64_t > ( item.value ) );

			break;

		case kind::CONTROL:
			out.put ( L'c' );
			put_decimal ( out, static_cast < uint64_t > ( item.value ) );

			break;

		case kind::OPTION:
			out.put ( L'{' );
			put_decimal ( out, static_cast < uint64_t > ( item.value ) );
			out.put ( L'}' );

			break;

		default:
			break;

	}

}

void arm32::format_text ( const instruction& ins, wchar_t* out, int32_t room, namer name, void* context ) {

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
