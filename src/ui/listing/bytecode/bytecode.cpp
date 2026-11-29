#include "ui/listing/bytecode/bytecode.h"
#include "ui/listing/arm64/arm64.h"
#include "analysis/bytecode/bytecode.h"
#include "analysis/wasm/wasm.h"
#include "loader/wasm/wasm.h"
#include "loader/dex/dex.h"
#include "wasm/printer/printer.h"
#include "dalvik/printer/printer.h"

bool ui::wasm_extra ( const wasm::instruction& w ) {

	return w.resolved && ( w.kind == wasm::role::BREAK || w.kind == wasm::role::BREAK_IF || w.kind == wasm::role::IF || w.kind == wasm::role::ELSE || w.kind == wasm::role::CATCH );

}

void ui::bytecode_label ( const app& owner, uint64_t address, base::writer& out ) {

	wchar_t name [ 200 ];

	if ( owner.symbol_name ( address, true, name, 200 ) )
		out.add ( name );
	else
		out.add ( L"loc_" ).hex ( address );

}

int32_t ui::bytecode_count ( const analysis::machine_ins& ins ) {

	if ( ins.cpu == analysis::isa::WASM ) {

		int32_t shown [ 3 ];

		return wasm::visible_operands ( ins.body.as_wasm, shown ) + ( wasm_extra ( ins.body.as_wasm ) ? 1 : 0 );

	}

	if ( ins.cpu == analysis::isa::DALVIK )
		return ins.body.as_dalvik.count;

	return 0;

}

int32_t ui::bytecode_operand ( const analysis::machine_ins& ins, int32_t index, wchar_t* out, int32_t room, bool& label, bool& word, uint64_t& target ) {

	label = false;
	word = false;
	target = 0;
	out [ 0 ] = 0;

	if ( ins.cpu == analysis::isa::WASM ) {

		const wasm::instruction& w = ins.body.as_wasm;
		const loader::wasm_image* image = static_cast < const loader::wasm_image* > ( w.names );
		int32_t shown [ 3 ];
		int32_t count = wasm::visible_operands ( w, shown );
		wasm::text_line piece = { out, room, 0 };

		if ( index >= count ) {

			label = true;
			target = w.target;
			piece.put ( "loc_" );
			wasm::put_hex ( piece, w.target, 8 );

			return piece.length;

		}

		const wasm::operand& item = w.operands [ shown [ index ] ];

		wasm::put_operand ( piece, w, item, loader::wasm_name, image );

		if ( item.type == wasm::kind::FUNCTION && w.resolved && ( w.kind == wasm::role::CALL || w.kind == wasm::role::TAIL ) ) {

			label = true;
			word = true;
			target = w.target;

		} else if ( item.type == wasm::kind::GLOBAL && image && item.index < image->global_addresses.size ( ) )
			target = image->global_addresses [ item.index ];
		else if ( item.type == wasm::kind::FUNCTION && image )
			target = loader::wasm_function_address ( *image, item.index );

		return piece.length;

	}

	if ( ins.cpu == analysis::isa::DALVIK ) {

		const dalvik::instruction& d = ins.body.as_dalvik;
		const loader::dex_part* part = static_cast < const loader::dex_part* > ( d.names );
		const dalvik::operand& item = d.operands [ index ];
		dalvik::text_line piece = { out, room, 0 };

		dalvik::put_operand ( piece, d, item, loader::dex_resolve, part );

		if ( item.type == dalvik::kind::BRANCH ) {

			label = true;
			target = static_cast < uint64_t > ( item.value );

		} else if ( item.type >= dalvik::kind::STRING && item.type <= dalvik::kind::METHOD_HANDLE && part && part->owner ) {

			target = loader::dex_reference_address ( *part->owner, part->index, item.type, item.index );
			label = item.type == dalvik::kind::METHOD && target;

		}

		return piece.length;

	}

	return 0;

}

bool ui::bytecode_note ( const app& owner, uint64_t address, const analysis::machine_ins& ins, base::writer& out, tone& color, uint64_t& target ) {

	const analysis::database* db = owner.db;

	if ( !db )
		return false;

	color = tone::COMMENT;

	if ( ins.cpu == analysis::isa::WASM ) {

		const wasm::instruction& w = ins.body.as_wasm;
		const loader::wasm_image* image = static_cast < const loader::wasm_image* > ( w.names );

		if ( !image )
			return false;

		if ( w.kind == wasm::role::LOCALS ) {

			int32_t index = loader::wasm_function_at ( *image, address );

			if ( index < 0 )
				return false;

			out.add ( L"; " );
			loader::wasm_signature ( *image, image->functions [ static_cast < size_t > ( index ) ].type, out );

			return true;

		}

		if ( ( w.kind == wasm::role::CALL || w.kind == wasm::role::TAIL ) && w.count ) {

			uint32_t type = w.operands [ 0 ].type == wasm::kind::FUNCTION ? loader::wasm_function_type ( *image, w.operands [ 0 ].index ) : w.operands [ 0 ].index;

			if ( w.operands [ 0 ].type != wasm::kind::FUNCTION && w.operands [ 0 ].type != wasm::kind::TYPE )
				return false;

			out.add ( L"; " );
			loader::wasm_signature ( *image, type, out );

			return true;

		}

		if ( w.kind == wasm::role::BREAK_TABLE ) {

			out.add ( L"; " ).number ( w.operands [ 0 ].count + 1 ).add ( L" targets" );

			return true;

		}

		if ( w.opcode == 0x41 ) {

			uint64_t found = 0;
			int32_t text = -1;

			if ( analysis::wasm_string ( *db, static_cast < uint64_t > ( w.operands [ 0 ].value ), found ) )
				text = owner.string_at ( found );

			if ( text < 0 )
				return false;

			arm_string ( owner, text, out );
			color = tone::STRING;
			target = found;

			return true;

		}

		return false;

	}

	if ( ins.cpu != analysis::isa::DALVIK )
		return false;

	const dalvik::instruction& d = ins.body.as_dalvik;
	const analysis::bytecode_try* scope = analysis::bytecode_try_at ( *db, address );

	if ( scope && db->code_state ) {

		out.add ( L"; try to " );
		bytecode_label ( owner, scope->end, out );

		for ( uint32_t k = 0; k < scope->count && k < 3; k++ ) {

			const analysis::bytecode_catch& item = db->code_state->catches [ scope->first + k ];
			const loader::dex_part* part = static_cast < const loader::dex_part* > ( d.names );

			out.add ( k ? L", " : L": " );

			if ( item.type == 0xFFFFFFFFu )
				out.add ( L"catch-all " );
			else if ( part ) {

				out.add ( L"catch " );
				loader::dex_type ( *part, item.type, out );
				out.add ( L" " );

			}

			bytecode_label ( owner, item.handler, out );

		}

		if ( scope->count > 3 )
			out.add ( L", \x2026" );

		return true;

	}

	if ( d.opcode == 0x2B || d.opcode == 0x2C ) {

		base::list < uint64_t > cases;

		if ( analysis::bytecode_targets ( *db, address, cases ) ) {

			out.add ( L"; switch, " ).number ( cases.count ( ) ).add ( cases.count ( ) == 1 ? L" case" : L" cases" );

			return true;

		}

		return false;

	}

	if ( d.opcode == 0x26 && db->file ) {

		const analysis::bytecode_payload* payload = analysis::bytecode_payload_at ( *db, d.payload ( ) );

		if ( payload ) {

			const uint8_t* bytes = db->file->data + payload->address;
			uint32_t width = static_cast < uint32_t > ( bytes [ 2 ] | ( bytes [ 3 ] << 8 ) );
			uint32_t count = static_cast < uint32_t > ( bytes [ 4 ] ) | ( static_cast < uint32_t > ( bytes [ 5 ] ) << 8 ) | ( static_cast < uint32_t > ( bytes [ 6 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ 7 ] ) << 24 );

			out.add ( L"; " ).number ( count ).add ( count == 1 ? L" element of " : L" elements of " ).number ( width ).add ( width == 1 ? L" byte" : L" bytes" );

			return true;

		}

		return false;

	}

	const analysis::bytecode_method* shape = analysis::bytecode_method_at ( *db, address );

	if ( shape ) {

		out.add ( L"; ins " ).number ( shape->ins ).add ( L", outs " ).number ( shape->outs );

		if ( shape->tries )
			out.add ( L", " ).number ( shape->tries ).add ( shape->tries == 1 ? L" try" : L" tries" );

		color = tone::INK_FAINT;

		return true;

	}

	return false;

}
