#include "ui/tools/search/compare/compare.h"
#include "ui/core/app/app.h"
#include "base/sort/sort.h"
#include "base/clock/clock.h"
#include "base/strings/strings.h"
#include "analysis/signatures/signatures.h"
#include "loader/symbols/symbols.h"

void ui::app::other_name ( int32_t index, wchar_t* out, int32_t room ) const {

	const analysis::function_info& info = other_db->functions [ static_cast < size_t > ( index ) ];
	base::writer text;

	if ( info.name >= 0 )
		text.add ( other_db->names [ static_cast < size_t > ( info.name ) ].get ( ) );
	else
		text.add ( L"fn_" ).hex ( info.start );

	int32_t n = base::min ( text.size ( ), room - 1 );

	for ( int32_t i = 0; i < n; i++ )
		out [ i ] = text.text ( ) [ i ];

	out [ n ] = 0;

}

void ui::app::close_compare ( ) {

	if ( other_db ) {

		delete other_db;
		other_db = nullptr;

	}

	if ( other_file ) {

		other_file->close ( );
		delete other_file;
		other_file = nullptr;

	}

	diff_rows.clear ( );
	diff_lines.clear ( );
	diff_pick = -1;
	diff_built = -1;

	for ( int32_t& count : diff_counts )
		count = 0;

	refresh_filter ( panel::COMPARE );

}

bool ui::app::compare_with ( const wchar_t* path ) {

	if ( !db || !analysis_applied || db->functions.empty ( ) ) {

		log ( log_kind::WARN, L"Wait for the analysis to finish before comparing." );

		return false;

	}

	double started = base::seconds ( );
	base::writer problem;
	base::writer symbols;

	close_compare ( );
	other_file = new loader::binary ( );

	if ( !other_file->open ( path, problem ) ) {

		log ( log_kind::FAIL, base::writer ( ).add ( L"Couldn't open " ).add ( path ).add ( L" to compare. " ).add ( problem.text ( ) ).text ( ) );
		close_compare ( );

		return false;

	}

	loader::load_symbols ( *other_file, symbols );
	other_db = new analysis::database ( );

	if ( !other_db->build ( *other_file, nullptr ) || other_db->functions.empty ( ) ) {

		log ( log_kind::FAIL, L"The other file has no x86 code to compare." );
		close_compare ( );

		return false;

	}

	analysis::program_shape here_shape;
	analysis::program_shape there_shape;
	analysis::program_match matched;

	analysis::describe_program ( *db, here_shape );
	analysis::describe_program ( *other_db, there_shape );
	analysis::match_programs ( *db, here_shape, *other_db, there_shape, matched );

	int32_t here_count = db->functions.count ( );
	int32_t there_count = other_db->functions.count ( );

	diff_rows.clear ( );

	for ( int32_t& count : diff_counts )
		count = 0;

	for ( int32_t i = 0; i < here_count; i++ ) {

		int32_t j = matched.here_match [ static_cast < size_t > ( i ) ];

		if ( j < 0 )
			continue;

		const analysis::function_shape& left = here_shape.shapes [ static_cast < size_t > ( i ) ];
		const analysis::function_shape& right = there_shape.shapes [ static_cast < size_t > ( j ) ];
		diff_row& row = diff_rows.emplace ( );

		row.here = i;
		row.there = j;
		row.state = left.exact && left.exact == right.exact ? 0 : 1;
		row.how = static_cast < uint8_t > ( matched.how [ static_cast < size_t > ( i ) ] );
		row.score = row.state ? matched.score [ static_cast < size_t > ( i ) ] : 1.0f;
		diff_counts [ row.state ]++;

	}

	for ( int32_t i = 0; i < here_count; i++ ) {

		if ( matched.here_match [ static_cast < size_t > ( i ) ] >= 0 )
			continue;

		diff_row& row = diff_rows.emplace ( );

		row.here = i;
		row.state = 2;
		diff_counts [ 2 ]++;

	}

	for ( int32_t j = 0; j < there_count; j++ ) {

		if ( matched.there_match [ static_cast < size_t > ( j ) ] >= 0 )
			continue;

		diff_row& row = diff_rows.emplace ( );

		row.there = j;
		row.state = 3;
		diff_counts [ 3 ]++;

	}

	base::sort ( diff_rows.data ( ), diff_rows.count ( ), [ ] ( const diff_row& a, const diff_row& b ) {

		int32_t left = a.state == 0 ? 4 : a.state;
		int32_t right = b.state == 0 ? 4 : b.state;

		if ( left != right )
			return left < right;

		if ( a.state == 1 && a.score != b.score )
			return a.score < b.score;

		return a.state == 3 ? a.there < b.there : a.here < b.here;

	} );

	browsing = panel::COMPARE;
	browser_open = true;
	browser_scroll [ static_cast < int32_t > ( panel::COMPARE ) ] = scroller ( );
	refresh_filter ( panel::COMPARE );
	log ( log_kind::GOOD, base::writer ( ).add ( L"Compared with " ).add ( other_file->name.get ( ) ).add ( L": " ).grouped ( static_cast < uint64_t > ( diff_counts [ 0 ] ) ).add ( L" same, " ).grouped ( static_cast < uint64_t > ( diff_counts [ 1 ] ) ).add ( L" changed, " ).grouped ( static_cast < uint64_t > ( diff_counts [ 2 ] ) ).add ( L" only here, " ).grouped ( static_cast < uint64_t > ( diff_counts [ 3 ] ) ).add ( L" only there, in " ).fixed ( ( base::seconds ( ) - started ) * 1000.0, 0 ).add ( L" ms." ).text ( ) );

	return true;

}
