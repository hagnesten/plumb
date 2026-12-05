#include "ui/listing/machine/machine.h"
#include "ui/listing/arm64/arm64.h"
#include "ui/listing/bytecode/bytecode.h"
#include "arm32/printer/printer.h"
#include "riscv/printer/printer.h"
#include "mips/printer/printer.h"
#include "ppc/printer/printer.h"
#include "isa/printer/printer.h"
#include "base/strings/strings.h"

bool ui::machine_punctuation ( wchar_t value ) {

	return value == L'[' || value == L']' || value == L'!' || value == L',' || value == L'{' || value == L'}' || value == L' ' || value == L'(' || value == L')' || value == L'^' || value == L':';

}

bool ui::machine_modifier ( const wchar_t* text, int32_t length ) {

	static const wchar_t* const names [ ] = { L"lsl", L"lsr", L"asr", L"ror", L"rrx" };

	if ( length != 3 )
		return false;

	for ( const wchar_t* name : names ) {

		if ( text [ 0 ] == name [ 0 ] && text [ 1 ] == name [ 1 ] && text [ 2 ] == name [ 2 ] )
			return true;

	}

	return false;

}

void ui::machine_tokens ( const wchar_t* text, int32_t length, bool word, token_line& line ) {

	int32_t at = 0;

	while ( at < length ) {

		int32_t end = at + 1;
		x86::token type = x86::token::REGISTER;
		wchar_t first = text [ at ];
		bool number = first == L'#' || ( first >= L'0' && first <= L'9' ) || ( first == L'-' && at + 1 < length && text [ at + 1 ] >= L'0' && text [ at + 1 ] <= L'9' );

		if ( machine_punctuation ( first ) ) {

			type = x86::token::PUNCT;

			while ( end < length && machine_punctuation ( text [ end ] ) )
				end++;

		} else if ( number ) {

			type = x86::token::NUMBER;

			while ( end < length && !machine_punctuation ( text [ end ] ) )
				end++;

		} else {

			while ( end < length && !machine_punctuation ( text [ end ] ) && text [ end ] != L'#' )
				end++;

			if ( machine_modifier ( text + at, end - at ) )
				type = x86::token::SIZE;
			else if ( word )
				type = x86::token::PREFIX;

		}

		line.put ( text + at, end - at, type, 0 );
		at = end;

	}

}

int32_t ui::machine_count ( const analysis::machine_ins& ins ) {

	switch ( ins.cpu ) {

		case analysis::isa::ARM32:
			return ins.body.as_arm.count;

		case analysis::isa::RISCV:
			return ins.body.as_risc.count;

		case analysis::isa::MIPS:
			return ins.body.as_mips.count;

		case analysis::isa::PPC:
			return ins.body.as_ppc.count;

		case analysis::isa::DESCRIBED:
			return ::isa::operand_count ( ins.body.as_table );

		case analysis::isa::DALVIK:
		case analysis::isa::WASM:
			return bytecode_count ( ins );

		default:
			return 0;

	}

}

int32_t ui::machine_operand ( const analysis::machine_ins& ins, int32_t index, wchar_t* out, int32_t room, bool& label, bool& word, uint64_t& target ) {

	label = false;
	word = false;
	target = 0;
	out [ 0 ] = 0;

	switch ( ins.cpu ) {

		case analysis::isa::ARM32: {

			const arm32::operand& item = ins.body.as_arm.operands [ index ];
			arm32::text_line piece = { out, room, 0 };

			label = item.type == arm32::kind::LABEL;
			target = static_cast < uint64_t > ( item.value ) & 0xFFFFFFFFull;
			word = item.type == arm32::kind::COND || item.type == arm32::kind::NAME || item.type == arm32::kind::CONTROL || item.type == arm32::kind::COPROC || item.type == arm32::kind::OPTION;
			arm32::put_operand ( piece, ins.body.as_arm, item, nullptr, nullptr );

			return piece.length;

		}

		case analysis::isa::RISCV: {

			const riscv::operand& item = ins.body.as_risc.operands [ index ];
			riscv::text_line piece = { out, room, 0 };

			label = item.type == riscv::kind::LABEL;
			target = static_cast < uint64_t > ( item.value );
			word = item.type == riscv::kind::CSR || item.type == riscv::kind::FENCE || item.type == riscv::kind::ROUND || item.type == riscv::kind::VTYPE || item.type == riscv::kind::NAME;
			riscv::put_operand ( piece, ins.body.as_risc, item, nullptr, nullptr );

			return piece.length;

		}

		case analysis::isa::MIPS: {

			const mips::operand& item = ins.body.as_mips.operands [ index ];
			mips::text_line piece = { out, room, 0 };

			label = item.type == mips::kind::LABEL;
			target = static_cast < uint64_t > ( item.value );
			word = item.type == mips::kind::NAME;
			mips::put_operand ( piece, ins.body.as_mips, item, nullptr, nullptr );

			return piece.length;

		}

		case analysis::isa::PPC: {

			const ppc::operand& item = ins.body.as_ppc.operands [ index ];
			ppc::text_line piece = { out, room, 0 };

			label = item.type == ppc::kind::LABEL;
			target = static_cast < uint64_t > ( item.value );
			word = item.type == ppc::kind::NAME;
			ppc::put_operand ( piece, ins.body.as_ppc, item, nullptr, nullptr );

			return piece.length;

		}

		case analysis::isa::DESCRIBED:
			return ::isa::operand_text ( ins.body.as_table, index, out, room, label, target );

		case analysis::isa::DALVIK:
		case analysis::isa::WASM:
			return bytecode_operand ( ins, index, out, room, label, word, target );

		default:
			return 0;

	}

}

bool ui::put_inline_target ( const analysis::machine_ins& ins, wchar_t* text, int32_t size, bool word, token_line& line, const app* owner ) {

	wchar_t address [ 24 ];
	base::writer hex;

	hex.add ( L"0x" ).hex ( ins.target, 1 );

	int32_t length = base::min ( hex.size ( ), 23 );

	for ( int32_t i = 0; i < length; i++ )
		address [ i ] = hex.text ( ) [ i ];

	address [ length ] = 0;
	text [ size ] = 0;

	int32_t found = base::find_folded ( text, address );

	if ( found < 0 )
		return false;

	wchar_t next = base::fold_case ( text [ found + length ] );

	if ( ( next >= L'0' && next <= L'9' ) || ( next >= L'a' && next <= L'f' ) )
		return false;

	wchar_t symbol [ 200 ];

	machine_tokens ( text, found, word, line );

	if ( owner && owner->symbol_name ( ins.target, ins.control != x86::flow::NONE, symbol, 200 ) )
		line.put ( symbol, base::text_length ( symbol ), x86::token::SYMBOL, ins.target );
	else
		line.put ( text + found, length, x86::token::ADDRESS, ins.target );

	machine_tokens ( text + found + length, size - found - length, word, line );

	return true;

}

void ui::format_machine ( const analysis::machine_ins& ins, token_line& line, const app* owner ) {

	wchar_t text [ 200 ];
	const char* name = ins.name ( );
	int32_t length = 0;
	int32_t count = machine_count ( ins );

	while ( name [ length ] && length < 47 ) {

		text [ length ] = static_cast < wchar_t > ( name [ length ] );
		length++;

	}

	text [ length ] = 0;
	line.put ( text, length, x86::token::MNEMONIC, 0 );

	bool algebraic = ins.cpu == analysis::isa::DESCRIBED && ins.body.as_table.cpu && ins.body.as_table.cpu->algebraic;

	if ( count && !algebraic )
		line.put ( L" ", 1, x86::token::TEXT, 0 );

	for ( int32_t i = 0; i < count; i++ ) {

		bool label = false;
		bool word = false;
		uint64_t target = 0;

		if ( i )
			line.put ( L", ", 2, x86::token::PUNCT, 0 );

		int32_t size = machine_operand ( ins, i, text, 200, label, word, target );
		bool bytecode = ins.cpu == analysis::isa::DALVIK || ins.cpu == analysis::isa::WASM;

		if ( label && ins.cpu == analysis::isa::PPC && ins.control == x86::flow::CALL && ins.direct && ins.target && ins.target != target )
			target = ins.target;

		if ( label ) {

			wchar_t symbol [ 200 ];

			if ( bytecode && word ) {

				symbol [ 0 ] = L'$';

				if ( owner && owner->symbol_name ( target, true, symbol + 1, 199 ) )
					line.put ( symbol, base::text_length ( symbol ), x86::token::SYMBOL, target );
				else
					line.put ( text, size, x86::token::SYMBOL, target );

				continue;

			}

			if ( owner && owner->symbol_name ( target, ins.control != x86::flow::NONE, symbol, 200 ) )
				line.put ( symbol, base::text_length ( symbol ), x86::token::SYMBOL, target );
			else
				line.put ( text, size, x86::token::ADDRESS, target );

			continue;

		}

		if ( bytecode && target ) {

			line.put ( text, size, x86::token::SYMBOL, target );

			continue;

		}

		if ( ( algebraic || ( ins.cpu == analysis::isa::DESCRIBED && ins.control != x86::flow::NONE ) ) && ins.direct && ins.target && put_inline_target ( ins, text, size, word, line, owner ) )
			continue;

		machine_tokens ( text, size, word, line );

	}

}

ui::tone ui::machine_tone ( const analysis::machine_ins& ins ) {

	switch ( ins.control ) {

		case x86::flow::CALL:
			return tone::FUNCTION;

		case x86::flow::JUMP:
		case x86::flow::BRANCH:
		case x86::flow::RETURN:
			return tone::CONTROL;

		case x86::flow::STOP:
			return tone::DANGER;

		default:
			break;

	}

	if ( analysis::machine_nop ( ins ) )
		return tone::INK_FAINT;

	return tone::MNEMONIC;

}

bool ui::machine_note ( const app& owner, uint64_t address, const analysis::machine_ins& ins, base::writer& out, tone& color, uint64_t& target ) {

	const analysis::database* db = owner.db;
	analysis::machine_ins replayed;
	analysis::machine_effect fx;
	wchar_t name [ 200 ];

	if ( db && db->bytecode ( ) )
		return bytecode_note ( owner, address, ins, out, color, target );

	if ( !db || !analysis::machine_effect_at ( *db, address, replayed, fx ) )
		return false;

	uint64_t candidates [ 2 ];
	int32_t count = 0;

	if ( fx.valued )
		candidates [ count++ ] = fx.value;

	if ( fx.referenced && ( !fx.valued || fx.target != fx.value ) && ins.control == x86::flow::NONE )
		candidates [ count++ ] = fx.target;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t text_index = owner.string_at ( candidates [ i ] );

		if ( text_index >= 0 ) {

			arm_string ( owner, text_index, out );
			color = tone::STRING;
			target = candidates [ i ];

			return true;

		}

	}

	for ( int32_t i = 0; i < count; i++ ) {

		uint64_t value = candidates [ i ];
		bool shown = false;

		for ( int32_t k = 0; k < machine_count ( ins ) && !shown; k++ ) {

			wchar_t piece [ 200 ];
			bool label = false;
			bool word = false;
			uint64_t operand = 0;

			machine_operand ( ins, k, piece, 200, label, word, operand );
			shown = label && operand == value;

		}

		bool import = false;

		for ( const loader::import& item : owner.file.imports )
			import = import || item.slot == value;

		if ( !import && db->got_high && value >= db->got_low && value < db->got_high )
			continue;

		if ( shown || !owner.symbol_name ( value, false, name, 200 ) )
			continue;

		out.add ( L"; " ).add ( name );
		color = import ? tone::IMPORT : ( db->function_starting ( value ) >= 0 ? tone::FUNCTION : tone::GLOBAL );

		target = value;

		return true;

	}

	if ( ins.control == x86::flow::NONE || ins.direct )
		return false;

	if ( fx.slotted ) {

		for ( const loader::import& item : owner.file.imports ) {

			if ( item.slot == fx.slot && owner.symbol_name ( fx.slot, false, name, 200 ) ) {

				out.add ( L"; \x2192 " ).add ( name );
				color = tone::IMPORT;
				target = fx.slot;

				return true;

			}

		}

	}

	int32_t table = db->table_for_jump ( address );

	if ( table >= 0 ) {

		out.add ( L"; switch, " ).number ( db->tables [ static_cast < size_t > ( table ) ].count ).add ( L" cases" );
		color = tone::COMMENT;

		return true;

	}

	if ( fx.landed && owner.symbol_name ( fx.landing, true, name, 200 ) ) {

		out.add ( L"; \x2192 " ).add ( name );
		color = tone::FUNCTION;
		target = fx.landing;

		return true;

	}

	return false;

}