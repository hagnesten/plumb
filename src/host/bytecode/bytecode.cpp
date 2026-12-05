#ifdef PLUMB_HARNESS

#include "host/bytecode/bytecode.h"
#include "host/dalvik/dalvik.h"
#include "analysis/bytecode/bytecode.h"
#include "analysis/wasm/wasm.h"
#include "loader/wasm/wasm.h"
#include "loader/wasm_text/wasm_text.h"
#include "loader/dex/dex.h"
#include "wasm/printer/printer.h"
#include "dalvik/printer/printer.h"
#include "base/utf8/utf8.h"

void host::bytecode_emit ( base::list < char >& out, const base::writer& line ) {

	char utf8 [ 8200 ];
	int32_t length = base::utf8_from_wide ( line.text ( ), line.size ( ), utf8, 8199 );

	for ( int32_t i = 0; i < length; i++ )
		out.push ( utf8 [ i ] );

	out.push ( '\n' );

}

bool host::bytecode_listing ( const loader::binary& file, base::list < char >& out, uint64_t& decoded, uint64_t& bad, uint64_t& bytes ) {

	if ( file.arch != loader::machine::DALVIK && file.arch != loader::machine::WASM )
		return false;

	analysis::database* db = new analysis::database ( );

	db->build ( file, nullptr );

	for ( const analysis::code_map& map : db->maps )
		bytes += map.decodable;

	if ( file.wasm ) {

		base::list < base::text > module;

		loader::wasm_module_text ( file, module );

		for ( const base::text& text : module ) {

			base::writer line;

			line.add ( text.get ( ) );
			bytecode_emit ( out, line );

		}

	}

	for ( const analysis::function_info& item : db->functions ) {

		base::writer line;

		line.add ( L"" );
		bytecode_emit ( out, line );
		line.hex ( item.start ).add ( L" <" );

		if ( item.name >= 0 )
			line.add ( db->names [ static_cast < size_t > ( item.name ) ].get ( ) );
		else
			line.add ( L"sub_" ).hex ( item.start );

		line.add ( L">:" );
		bytecode_emit ( out, line );
		dalvik_head_text ( *db, item.start, out );

		for ( uint64_t at = item.start; at < item.end; ) {

			line.clear ( );

			if ( !db->is_start ( at ) ) {

				uint64_t stop = at + 1;

				while ( stop < item.end && !db->is_start ( stop ) )
					stop++;

				line.hex ( at ).add ( L"|(data " ).number ( static_cast < int64_t > ( stop - at ) ).add ( L" bytes)" );
				bytecode_emit ( out, line );
				bad++;
				at = stop;

				continue;

			}

			analysis::machine_ins ins;

			if ( !analysis::machine_decode ( *db, at, ins ) || !ins.length ) {

				line.hex ( at ).add ( L"|(bad)" );
				bytecode_emit ( out, line );
				bad++;
				at++;

				continue;

			}

			if ( db->is_label ( at ) ) {

				line.add ( L"loc_" ).hex ( at, 8 ).add ( L":" );
				bytecode_emit ( out, line );
				line.clear ( );

			}

			dalvik_event_text ( *db, at, out );

			wchar_t text [ 600 ];

			if ( ins.cpu == analysis::isa::WASM ) {

				wasm::format_text ( ins.body.as_wasm, text, 600, loader::wasm_name, ins.body.as_wasm.names );
				line.hex ( at ).add ( L"|" ).add ( text );

				if ( ins.direct && ins.target && ins.control != x86::flow::CALL && ins.body.as_wasm.kind != wasm::role::TAIL )
					line.add ( L" ;; loc_" ).hex ( ins.target, 8 );
				else if ( ins.control == x86::flow::RETURN && ins.body.as_wasm.kind != wasm::role::RETURN )
					line.add ( L" ;; return" );

				base::writer remark;

				if ( analysis::wasm_remark ( *db, at, ins, remark ) )
					line.add ( L" ;; " ).add ( remark.text ( ) );

			} else {

				dalvik::format_text ( ins.body.as_dalvik, text, 600, loader::dex_resolve, ins.body.as_dalvik.names );
				line.hex ( at ).add ( L"|" ).add ( text );

			}

			bytecode_emit ( out, line );
			decoded++;
			at += ins.length;

		}

	}

	dalvik_class_text ( *db, out );
	delete db;

	return true;

}

#endif
