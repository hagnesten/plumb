#include "typelib/build/build.h"
#include "typelib/preprocess/preprocess.h"
#include "typelib/parser/parser.h"
#include "typelib/paths/paths.h"
#include "base/clock/clock.h"

bool typelib::build_file ( const wchar_t* path, const build_options& options, store& db, report& problems, build_result& result ) {

	result = build_result ( );
	db.set_target ( options.target );
	problems.clear ( );

	base::list < token > tokens;
	double started = base::seconds ( );
	bool read = false;

	{

		preprocessor front ( db.names, problems );

		front.set_target ( options.target );

		for ( const base::text& folder : options.includes )
			front.add_include ( folder.get ( ) );

		for ( const base::text& define : options.defines ) {

			base::list < char > text;

			narrow ( define.get ( ), text );
			front.define ( text.data ( ) );

		}

		read = front.run_file ( path, tokens );
		result.files = front.files_read;
		result.lines = front.lines_read;
		result.expansions = front.expansions_done;

	}

	double middle = base::seconds ( );

	result.tokens = tokens.count ( );
	result.preprocess_ms = ( middle - started ) * 1000.0;

	parser back ( db, problems, tokens );

	back.run ( );
	result.parse_ms = ( base::seconds ( ) - middle ) * 1000.0;
	result.declarations = back.stats.declarations;
	result.skipped = back.stats.skipped;
	result.ok = read;

	return read;

}

bool typelib::build_text ( const char* text, int32_t length, const build_options& options, store& db, report& problems, build_result& result ) {

	result = build_result ( );
	db.set_target ( options.target );
	problems.clear ( );

	base::list < token > tokens;
	double started = base::seconds ( );

	{

		preprocessor front ( db.names, problems );

		front.set_target ( options.target );

		for ( const base::text& folder : options.includes )
			front.add_include ( folder.get ( ) );

		for ( const base::text& define : options.defines ) {

			base::list < char > narrow_text;

			narrow ( define.get ( ), narrow_text );
			front.define ( narrow_text.data ( ) );

		}

		front.run_text ( text, length, L"<snippet>", tokens );
		result.files = front.files_read + 1;
		result.lines = front.lines_read;
		result.expansions = front.expansions_done;

	}

	double middle = base::seconds ( );

	result.tokens = tokens.count ( );
	result.preprocess_ms = ( middle - started ) * 1000.0;

	parser back ( db, problems, tokens );

	back.run ( );
	result.parse_ms = ( base::seconds ( ) - middle ) * 1000.0;
	result.declarations = back.stats.declarations;
	result.skipped = back.stats.skipped;
	result.ok = true;

	return true;

}
