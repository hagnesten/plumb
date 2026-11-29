#include "ui/listing/arm64/arm64.h"
#include "analysis/arm64/arm64.h"
#include "arm64/printer/printer.h"
#include "base/strings/strings.h"

bool ui::arm_punctuation ( wchar_t value ) {

	return value == L'[' || value == L']' || value == L'!' || value == L',' || value == L'{' || value == L'}' || value == L' ';

}

void ui::format_arm ( const arm64::instruction& ins, token_line& line, const app* owner ) {

	wchar_t text [ 200 ];
	int32_t length = 0;

	while ( ins.name [ length ] && length < 15 ) {

		text [ length ] = static_cast < wchar_t > ( ins.name [ length ] );
		length++;

	}

	text [ length ] = 0;
	line.put ( text, length, x86::token::MNEMONIC, 0 );

	if ( ins.count )
		line.put ( L" ", 1, x86::token::TEXT, 0 );

	for ( int32_t i = 0; i < ins.count; i++ ) {

		const arm64::operand& item = ins.operands [ i ];

		if ( i )
			line.put ( L", ", 2, x86::token::PUNCT, 0 );

		if ( item.type == arm64::kind::LABEL ) {

			uint64_t target = static_cast < uint64_t > ( item.value );
			bool page = ( ins.code & 0x9F000000u ) == 0x90000000u;

			if ( !page && owner && owner->symbol_name ( target, ins.control != arm64::flow::NONE, text, 200 ) ) {

				line.put ( text, base::text_length ( text ), x86::token::SYMBOL, target );

				continue;

			}

			arm64::text_line hex = { text, 200, 0 };

			text [ 0 ] = 0;
			arm64::put_hex ( hex, target, true );
			line.put ( text, hex.length, x86::token::ADDRESS, target );

			continue;

		}

		arm64::text_line piece = { text, 200, 0 };
		bool word_kind = item.type == arm64::kind::COND || item.type == arm64::kind::SYSREG || item.type == arm64::kind::NAME || item.type == arm64::kind::CONTROL;

		text [ 0 ] = 0;
		arm64::put_operand ( piece, ins, item, nullptr, nullptr );

		int32_t at = 0;

		while ( at < piece.length ) {

			int32_t end = at + 1;
			x86::token type = x86::token::REGISTER;

			if ( arm_punctuation ( text [ at ] ) ) {

				type = x86::token::PUNCT;

				while ( end < piece.length && arm_punctuation ( text [ end ] ) )
					end++;

			} else if ( text [ at ] == L'#' ) {

				type = x86::token::NUMBER;

				while ( end < piece.length && !arm_punctuation ( text [ end ] ) )
					end++;

			} else {

				while ( end < piece.length && !arm_punctuation ( text [ end ] ) && text [ end ] != L'#' )
					end++;

				wchar_t word [ 16 ] = { };

				for ( int32_t k = 0; k < end - at && k < 15; k++ )
					word [ k ] = text [ at + k ];

				bool modifier = false;

				for ( int32_t s = 1; s < 14 && !modifier; s++ ) {

					const char* name = arm64::shift_name ( static_cast < arm64::shift > ( s ) );
					int32_t k = 0;

					while ( name [ k ] && word [ k ] == static_cast < wchar_t > ( name [ k ] ) )
						k++;

					modifier = !name [ k ] && !word [ k ];

				}

				if ( modifier )
					type = x86::token::SIZE;
				else if ( word_kind )
					type = x86::token::PREFIX;

			}

			line.put ( text + at, end - at, type, 0 );
			at = end;

		}

	}

}

ui::tone ui::arm_tone ( const arm64::instruction& ins ) {

	switch ( ins.control ) {

		case arm64::flow::CALL:
			return tone::FUNCTION;

		case arm64::flow::JUMP:
		case arm64::flow::BRANCH:
		case arm64::flow::RETURN:
			return tone::CONTROL;

		case arm64::flow::STOP:
			return tone::DANGER;

		default:
			break;

	}

	if ( base::same_text ( ins.name, "nop" ) || base::same_text ( ins.name, "hint" ) || base::same_text ( ins.name, "bti" ) )
		return tone::INK_FAINT;

	return tone::MNEMONIC;

}

x86::flow ui::arm_flow ( arm64::flow value ) {

	switch ( value ) {

		case arm64::flow::JUMP:
			return x86::flow::JUMP;

		case arm64::flow::BRANCH:
			return x86::flow::BRANCH;

		case arm64::flow::CALL:
			return x86::flow::CALL;

		case arm64::flow::RETURN:
			return x86::flow::RETURN;

		case arm64::flow::STOP:
			return x86::flow::STOP;

		default:
			return x86::flow::NONE;

	}

}

void ui::arm_string ( const app& owner, int32_t index, base::writer& out ) {

	const loader::found_string& found = owner.file.strings [ static_cast < size_t > ( index ) ];

	out.add ( found.wide ? L"L\"" : L"\"" );

	for ( uint32_t i = 0; i < found.length && i < 80; i++ ) {

		wchar_t ch = static_cast < wchar_t > ( owner.file.byte ( found.offset + static_cast < uint64_t > ( i ) * ( found.wide ? 2 : 1 ) ) );

		out.add ( ch == L'\t' || ch == L'\n' || ch == L'\r' ? L' ' : ch );

	}

	out.add ( found.length > 80 ? L"...\"" : L"\"" );

}

bool ui::arm_note ( const app& owner, uint64_t address, const arm64::instruction& ins, base::writer& out, tone& color, uint64_t& target ) {

	const analysis::database* db = owner.db;
	wchar_t name [ 200 ];
	uint64_t value = 0;
	analysis::ref type = analysis::ref::READ;

	if ( !db )
		return false;

	if ( analysis::arm_target ( *db, address, value, type ) ) {

		int32_t text_index = owner.string_at ( value );

		if ( text_index >= 0 ) {

			arm_string ( owner, text_index, out );
			color = tone::STRING;
			target = value;

			return true;

		}

		bool shown = false;

		for ( int32_t i = 0; i < ins.count; i++ )
			shown = shown || ins.operands [ i ].type == arm64::kind::LABEL;

		if ( !shown && owner.symbol_name ( value, false, name, 200 ) ) {

			out.add ( L"; " ).add ( name );
			color = tone::GLOBAL;

			if ( db->function_starting ( value ) >= 0 )
				color = tone::FUNCTION;

			for ( const loader::import& item : owner.file.imports ) {

				if ( item.slot == value )
					color = tone::IMPORT;

			}

			target = value;

			return true;

		}

	}

	if ( ( ins.control == arm64::flow::CALL || ins.control == arm64::flow::JUMP ) && !ins.direct ( ) ) {

		uint64_t slot = 0;

		if ( analysis::arm_branch_slot ( *db, address, slot ) && owner.symbol_name ( slot, false, name, 200 ) ) {

			out.add ( L"; \x2192 " ).add ( name );
			color = tone::IMPORT;
			target = slot;

			return true;

		}

		int32_t table = db->table_for_jump ( address );

		if ( ins.control == arm64::flow::JUMP && table >= 0 ) {

			out.add ( L"; switch, " ).number ( db->tables [ static_cast < size_t > ( table ) ].count ).add ( L" cases" );
			color = tone::COMMENT;

			return true;

		}

	}

	return false;

}
