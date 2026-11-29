#include "host/idadump/idadump.h"
#include "host/headless/capture.h"
#include "ui/core/app/app.h"
#include "loader/idb/database/database.h"
#include "loader/idb/dump/dump.h"
#include "loader/idb/locate/locate.h"
#include "x86/decoder/decoder.h"
#include "base/clock/clock.h"
#include "base/utf8/utf8.h"
#include "base/writer/writer.h"

void host::idb_apply ( const wchar_t* source, base::list < wchar_t >& text ) {

	ui::app* app = new ui::app ( );

	app->persist = false;
	app->settings_frozen = true;
	app->analysis_sync = true;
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

	for ( const ui::log_line& item : app->output ) {

		loader::idb::dump_put ( text, L"log " );
		loader::idb::dump_escaped ( text, item.text.get ( ) );
		text.push ( L'\n' );

	}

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
		idb_apply ( source, text );

	base::list < char > out;
	int32_t length = base::utf8_from_wide ( text.data ( ), text.count ( ), nullptr, 0 );

	if ( length > 0 ) {

		out.resize ( static_cast < size_t > ( length ) );
		base::utf8_from_wide ( text.data ( ), text.count ( ), out.data ( ), length );

	}

	write_text ( target, out );

	return true;

}
