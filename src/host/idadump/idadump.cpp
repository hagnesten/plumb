#ifdef PLUMB_HARNESS

#include "host/idadump/idadump.h"
#include "host/headless/capture.h"
#include "ui/core/app/app.h"
#include "loader/idb/database/database.h"
#include "loader/idb/dump/dump.h"
#include "loader/idb/locate/locate.h"
#include "ui/tools/analysis/idadb/idadb.h"
#include "ui/listing/rows/rows.h"
#include "decompiler/prototypes/prototypes.h"
#include "decompiler/decompile/decompile.h"
#include "ui/core/session/session.h"
#include "x86/decoder/decoder.h"
#include "base/clock/clock.h"
#include "base/utf8/utf8.h"
#include "base/writer/writer.h"

void host::idb_apply ( const wchar_t* source, const loader::idb::database* data, base::list < wchar_t >& text ) {

	ui::app* app = new ui::app ( );

	app->persist = false;
	app->settings_frozen = true;
	app->analysis_sync = true;
	app->ida_all_comments = argument ( L"--all-comments" ) != nullptr;
	x86::prepare ( );

	bool opened = app->open_file ( source );
	base::writer line;

	line.add ( L"apply opened " ).number ( opened ? 1 : 0 ).add ( L" file " ).add ( app->file.loaded ( ) ? app->file.path.get ( ) : L"-" );
	loader::idb::dump_put ( text, line.text ( ) );
	text.push ( L'\n' );
	line.clear ( );
	line.add ( L"apply renamed " ).number ( app->renamed.count ( ) ).add ( L" comments " ).number ( app->comments.count ( ) ).add ( L" notes " ).number ( app->notes.count ( ) ).add ( L" prototypes " ).number ( app->prototypes.count ( ) ).add ( L" structs " ).number ( app->structs.count ( ) ).add ( L" seeds " ).number ( app->file.functions.count ( ) ).add ( L" analyzed " ).number ( app->db ? app->db->functions.count ( ) : 0 );
	loader::idb::dump_put ( text, line.text ( ) );
	text.push ( L'\n' );

	line.clear ( );
	line.add ( L"apply enums " ).number ( app->enums.count ( ) ).add ( L" local types " ).number ( app->local_types.count ( ) ).add ( L" above " ).number ( app->above.count ( ) ).add ( L" below " ).number ( app->below.count ( ) ).add ( L" chunk hints " ).number ( app->file.chunk_hints.count ( ) ).add ( L" sections " ).number ( app->file.sections.count ( ) ).add ( L" chunks " ).number ( app->db ? app->db->chunks.count ( ) : 0 );
	loader::idb::dump_put ( text, line.text ( ) );
	text.push ( L'\n' );

	for ( const ui::log_line& item : app->output ) {

		loader::idb::dump_put ( text, L"log " );
		loader::idb::dump_escaped ( text, item.text.get ( ) );
		text.push ( L'\n' );

	}

	if ( !data || !app->db )
		return;

	uint64_t delta = ui::ida_delta ( app->file, *data );
	int32_t matched = 0;

	for ( const loader::idb::tail_entry& item : data->tails ) {

		int32_t found = app->db->chunk_at ( item.start + delta );
		bool same = found >= 0 && app->db->chunks [ static_cast < size_t > ( found ) ].start == item.start + delta && app->db->chunks [ static_cast < size_t > ( found ) ].end == item.end + delta && app->db->chunks [ static_cast < size_t > ( found ) ].owner == item.owner + delta;

		matched += same ? 1 : 0;
		line.clear ( );
		line.add ( L"tail 0x" ).hex ( item.start + delta ).add ( L"-0x" ).hex ( item.end + delta ).add ( L" owner 0x" ).hex ( item.owner + delta ).add ( same ? L" matches a Plumb chunk" : L" NOT a Plumb chunk" );

		if ( found >= 0 && !same )
			line.add ( L" (Plumb 0x" ).hex ( app->db->chunks [ static_cast < size_t > ( found ) ].start ).add ( L"-0x" ).hex ( app->db->chunks [ static_cast < size_t > ( found ) ].end ).add ( L" owner 0x" ).hex ( app->db->chunks [ static_cast < size_t > ( found ) ].owner ).add ( L")" );

		loader::idb::dump_put ( text, line.text ( ) );
		text.push ( L'\n' );

	}

	line.clear ( );
	line.add ( L"apply tails matched " ).number ( matched ).add ( L" of " ).number ( data->tails.count ( ) );
	loader::idb::dump_put ( text, line.text ( ) );
	text.push ( L'\n' );

	for ( const ui::user_name& item : app->prototypes ) {

		if ( !decompiler::has_locations ( item.text.get ( ) ) )
			continue;

		decompiler::c_prototype shape;
		base::writer problem;
		bool parsed = decompiler::parse_prototype ( item.text.get ( ), app->file.wide ( ), shape, problem );

		line.clear ( );
		line.add ( L"usercall 0x" ).hex ( item.address ).add ( parsed ? L" parsed " : L" refused " ).add ( item.text.get ( ) );
		loader::idb::dump_put ( text, line.text ( ) );
		text.push ( L'\n' );

		ui::code_names names;
		decompiler::result* code = new decompiler::result ( );

		names.owner = app;

		if ( !decompiler::decompile ( *app->db, item.address, names, *code ) )
			loader::idb::dump_put ( text, L"  decompile failed\n" );

		for ( const decompiler::line& row : code->lines ) {

			loader::idb::dump_put ( text, L"  | " );

			for ( int32_t k = 0; k < row.indent * 4; k++ )
				text.push ( L' ' );

			for ( int32_t k = 0; k < row.length; k++ )
				text.push ( code->text [ static_cast < size_t > ( row.text + k ) ] );

			text.push ( L'\n' );

		}

		delete code;

	}

	for ( int32_t f = 0; argument ( L"--enums" ) && f < app->db->functions.count ( ); f++ ) {

		ui::code_names names;
		decompiler::result* code = new decompiler::result ( );

		names.owner = app;

		if ( decompiler::decompile ( *app->db, app->db->functions [ static_cast < size_t > ( f ) ].start, names, *code ) ) {

			for ( const decompiler::line& row : code->lines ) {

				base::writer shown;

				for ( int32_t k = 0; k < row.length; k++ )
					shown.add ( code->text [ static_cast < size_t > ( row.text + k ) ] );

				bool named = false;

				for ( const ui::user_enum& item : app->enums ) {

					for ( const ui::user_constant& member : item.members )
						named = named || base::contains_folded ( shown.text ( ), member.name.get ( ) );

				}

				if ( !named )
					continue;

				line.clear ( );
				line.add ( L"enum use 0x" ).hex ( app->db->functions [ static_cast < size_t > ( f ) ].start ).add ( L" " ).add ( shown.text ( ) );
				loader::idb::dump_put ( text, line.text ( ) );
				text.push ( L'\n' );

			}

		}

		delete code;

	}

	for ( const ui::user_name& item : app->above ) {

		line.clear ( );
		line.add ( L"above 0x" ).hex ( item.address ).add ( L" " );
		loader::idb::dump_put ( text, line.text ( ) );
		loader::idb::dump_escaped ( text, item.text.get ( ) );
		text.push ( L'\n' );

	}

	for ( const ui::user_name& item : app->below ) {

		line.clear ( );
		line.add ( L"below 0x" ).hex ( item.address ).add ( L" " );
		loader::idb::dump_put ( text, line.text ( ) );
		loader::idb::dump_escaped ( text, item.text.get ( ) );
		text.push ( L'\n' );

	}

	for ( const ui::user_struct& item : app->structs ) {

		line.clear ( );
		line.add ( L"struct " ).add ( item.name.get ( ) );
		loader::idb::dump_put ( text, line.text ( ) );
		text.push ( L'\n' );

		for ( const ui::user_field& field : item.fields ) {

			line.clear ( );
			line.add ( L"  +0x" ).hex ( static_cast < uint64_t > ( field.offset ) ).add ( L" " ).add ( field.type.get ( ) ).add ( L" " ).add ( field.name.get ( ) );
			loader::idb::dump_put ( text, line.text ( ) );
			text.push ( L'\n' );

		}

	}

	for ( const ui::user_enum& item : app->enums ) {

		line.clear ( );
		line.add ( L"enum " ).add ( item.name.get ( ) ).add ( L" " ).number ( item.members.count ( ) );
		loader::idb::dump_put ( text, line.text ( ) );
		text.push ( L'\n' );

	}

	for ( int32_t i = 0; i < app->file.sections.count ( ); i++ ) {

		const loader::section& item = app->file.sections [ static_cast < size_t > ( i ) ];

		line.clear ( );
		line.add ( L"section " ).add ( item.name ).add ( L" 0x" ).hex ( item.address ).add ( L" size 0x" ).hex ( item.size ).add ( L" raw 0x" ).hex ( item.raw );
		loader::idb::dump_put ( text, line.text ( ) );
		text.push ( L'\n' );

	}

	for ( const ui::user_name& item : app->renamed ) {

		if ( !ui::ida_slot_default ( app->file, item.address, item.text.get ( ) ) ) {

			bool slot = false;

			for ( const loader::import& entry : app->file.imports )
				slot = slot || entry.slot == item.address;

			if ( !slot )
				continue;

			line.clear ( );
			line.add ( L"slot rename 0x" ).hex ( item.address ).add ( L" " ).add ( item.text.get ( ) );
			loader::idb::dump_put ( text, line.text ( ) );
			text.push ( L'\n' );

		}

	}

	int32_t multi = 0;

	for ( const ui::user_name& item : app->comments )
		multi += ui::line_count ( item.text.get ( ) ) > 1 ? 1 : 0;

	uint64_t remark_rows = 0;

	for ( const ui::line_item& item : app->items ) {

		if ( item.kind == ui::line_kind::REMARK )
			remark_rows += item.rows;

	}

	line.clear ( );
	line.add ( L"apply multi-line comments " ).number ( multi ).add ( L" remark rows " ).number ( static_cast < int64_t > ( remark_rows ) ).add ( L" listing rows " ).number ( static_cast < int64_t > ( app->total_rows ) );
	loader::idb::dump_put ( text, line.text ( ) );
	text.push ( L'\n' );

}

bool host::idb_mode ( ) {

	const wchar_t* source = argument ( L"--idb" );
	const wchar_t* target = argument ( L"--out" );

	if ( !source || !target )
		return false;

	loader::idb::database data;
	base::writer problem;
	base::list < wchar_t > text;
	double started = base::seconds ( );

	if ( loader::idb::read_database ( source, data, problem ) ) {

		double spent = base::seconds ( ) - started;
		base::writer found;
		base::writer report;

		loader::idb::dump_database ( data, source, text );
		loader::idb::find_input ( data, source, found, report );

		if ( argument ( L"--keys" ) )
			loader::idb::dump_keys ( data, text );

		base::writer line;

		line.add ( L"read in " ).fixed ( spent * 1000.0, 1 ).add ( L" ms" );
		loader::idb::dump_put ( text, line.text ( ) );
		text.push ( L'\n' );
		loader::idb::dump_put ( text, L"locate " );
		loader::idb::dump_put ( text, report.text ( ) );
		text.push ( L'\n' );

	} else {

		loader::idb::dump_put ( text, L"error " );
		loader::idb::dump_put ( text, problem.text ( ) );
		text.push ( L'\n' );

	}

	if ( argument ( L"--apply" ) )
		idb_apply ( source, data.index.records.empty ( ) ? nullptr : &data, text );

	base::list < char > out;
	int32_t length = base::utf8_from_wide ( text.data ( ), text.count ( ), nullptr, 0 );

	if ( length > 0 ) {

		out.resize ( static_cast < size_t > ( length ) );
		base::utf8_from_wide ( text.data ( ), text.count ( ), out.data ( ), length );

	}

	write_text ( target, out );

	return true;

}

#endif
