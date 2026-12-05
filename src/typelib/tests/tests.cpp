#include "typelib/tests/tests.h"
#include "typelib/serialize/serialize.h"
#include "typelib/sdk/sdk.h"
#include "typelib/printer/printer.h"
#include "typelib/checks/checks.h"
#include "typelib/paths/paths.h"
#include "base/strings/strings.h"

void typelib::test_sink::add ( const char* text ) {

	for ( ; text && *text && used < room - 1; text++ )
		report [ used++ ] = static_cast < wchar_t > ( static_cast < uint8_t > ( *text ) );

	if ( report && room > 0 )
		report [ used < room ? used : room - 1 ] = 0;

}

void typelib::test_sink::add ( const wchar_t* text ) {

	for ( ; text && *text && used < room - 1; text++ )
		report [ used++ ] = *text;

	if ( report && room > 0 )
		report [ used < room ? used : room - 1 ] = 0;

}

void typelib::test_sink::number ( int64_t value ) {

	base::list < char > text;

	append_number ( text, value );
	text.push ( 0 );
	add ( text.data ( ) );

}

void typelib::test_sink::fixed ( double value ) {

	int64_t whole = static_cast < int64_t > ( value );
	int64_t tenth = static_cast < int64_t > ( ( value - static_cast < double > ( whole ) ) * 10.0 );

	number ( whole );
	add ( "." );
	number ( tenth < 0 ? 0 : tenth );

}

int32_t typelib::find_subject ( const store& db, const char* subject ) {

	const char* prefixes [ ] = { "struct ", "union ", "enum " };

	for ( const char* prefix : prefixes ) {

		int32_t k = 0;

		while ( prefix [ k ] && prefix [ k ] == subject [ k ] )
			k++;

		if ( !prefix [ k ] )
			return db.find_tag ( subject + k );

	}

	int32_t found = db.find_typedef ( subject );

	if ( found >= 0 )
		return found;

	int32_t function = db.find_function ( subject );

	if ( function >= 0 )
		return db.functions [ static_cast < size_t > ( function ) ].type;

	return db.find_tag ( subject );

}

bool typelib::run_case ( const layout_case& item, int64_t& got, report& problems ) {

	store db;
	build_options options;
	build_result result;
	base::list < char > text;

	options.target = item.target;
	append_text ( text, item.prelude );
	text.push ( '\n' );
	append_text ( text, item.source );

	if ( !item.prelude [ 0 ] ) {

		text.clear ( );
		append_text ( text, item.source );

	}

	build_text ( text.data ( ), text.count ( ), options, db, problems, result );

	got = -999999;

	if ( item.check == check_kind::ERRORS ) {

		got = problems.total;

		return item.expected < 0 ? got >= 1 : got == item.expected;

	}

	if ( item.check == check_kind::CONSTANT ) {

		int32_t constant = db.find_constant ( item.subject );

		if ( constant < 0 )
			return false;

		got = db.constants [ static_cast < size_t > ( constant ) ].value;

		return got == item.expected;

	}

	int32_t type = find_subject ( db, item.subject );

	if ( type < 0 )
		return false;

	if ( item.check == check_kind::PARAMS || item.check == check_kind::VARIADIC || item.check == check_kind::CONVENTION ) {

		int32_t shape = db.strip ( type );

		if ( shape >= 0 && db.types [ static_cast < size_t > ( shape ) ].kind == type_kind::POINTER )
			shape = db.strip ( db.types [ static_cast < size_t > ( shape ) ].target );

		if ( shape < 0 || db.types [ static_cast < size_t > ( shape ) ].kind != type_kind::FUNCTION )
			return false;

		const type_entry& entry = db.types [ static_cast < size_t > ( shape ) ];

		if ( item.check == check_kind::PARAMS )
			got = entry.count;
		else if ( item.check == check_kind::VARIADIC )
			got = ( entry.flags & TYPE_VARIADIC ) ? 1 : 0;
		else
			got = static_cast < int64_t > ( entry.call );

		return got == item.expected;

	}

	if ( item.check == check_kind::SIZE )
		got = db.size_of ( type );
	else if ( item.check == check_kind::ALIGN )
		got = db.align_of ( type );
	else {

		int64_t offset = 0;
		int32_t field = -1;

		if ( !item.member || !db.member_path ( type, item.member, offset, field ) )
			return false;

		got = item.check == check_kind::BIT ? db.fields [ static_cast < size_t > ( field ) ].bit : offset;

	}

	return got == item.expected;

}

int32_t typelib::survive_prefixes ( const char* source, target_kind target, int32_t step ) {

	int32_t length = 0;
	int32_t runs = 0;

	while ( source [ length ] )
		length++;

	for ( int32_t cut = 0; cut <= length; cut += step ) {

		store db;
		report problems;
		build_options options;
		build_result result;

		options.target = target;
		build_text ( source, cut, options, db, problems, result );
		runs++;

	}

	return runs;

}

int32_t typelib::survive_soup ( int32_t rounds ) {

	const char* words [ ] = {
		"struct", "union", "enum", "typedef", "int", "char", "*", "(", ")", "[", "]", "{", "}", ";", ",", "x", "y", "T", "=", "1",
		"+", "\n#define", "\n#if", "\n#endif", "\n#else", "\n", "__attribute__", "((", "))", "...", ":", "sizeof", "long", "unsigned", "const",
		"\n#include", "<", ">", "##", "#", "__declspec", "__stdcall", "_In_", "extern", "\"C\"", "\n#pragma pack(", "push", "pop", "0x7fffffff",
		"-", "?", "'a'", "__VA_ARGS__", "defined", "_Pragma", "\"pack(1)\"", "static", "inline", "class", "template", "&", "~", "::"
	};
	int32_t word_count = static_cast < int32_t > ( sizeof ( words ) / sizeof ( words [ 0 ] ) );
	uint64_t seed = 0x9E3779B97F4A7C15ull;
	int32_t runs = 0;

	for ( int32_t round = 0; round < rounds; round++ ) {

		base::list < char > text;
		int32_t count = 20 + round % 180;

		for ( int32_t i = 0; i < count; i++ ) {

			seed = seed * 6364136223846793005ull + 1442695040888963407ull;
			append_text ( text, words [ ( seed >> 33 ) % static_cast < uint64_t > ( word_count ) ] );
			text.push ( ' ' );

		}

		store db;
		report problems;
		build_options options;
		build_result result;

		options.target = static_cast < target_kind > ( round % static_cast < int32_t > ( target_kind::COUNT ) );
		build_text ( text.data ( ), text.count ( ), options, db, problems, result );
		runs++;

	}

	return runs;

}

int32_t typelib::round_trip ( test_sink& sink ) {

	store db;
	report problems;
	build_options options;
	build_result result;
	base::list < char > text;
	int32_t failures = 0;

	options.target = target_kind::WINDOWS_X64;
	append_text ( text, windows_types_source );
	append_text ( text, context_source );
	append_text ( text, "enum colors { RED = 3, GREEN = 9 };\nstruct bits { unsigned a : 3; unsigned b : 7; };\n" );
	build_text ( text.data ( ), text.count ( ), options, db, problems, result );

	base::list < uint8_t > bytes;

	save_library ( db, bytes );

	store loaded;
	base::writer problem;

	if ( !load_library ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), loaded, problem ) ) {

		sink.add ( "FAIL type library did not load back: " );
		sink.add ( problem.text ( ) );
		sink.add ( "\n" );

		return 1;

	}

	int64_t offset = 0;
	int32_t field = -1;
	int32_t context = loaded.find_typedef ( "CONTEXT" );
	int32_t process = loaded.find_function ( "CreateProcessW" );
	int32_t constant = loaded.find_constant ( "GREEN" );
	int32_t bits = loaded.find_tag ( "bits" );

	if ( context < 0 || loaded.size_of ( context ) != 1232 || !loaded.member_path ( context, "Xmm15", offset, field ) || offset != 656 )
		failures++;

	if ( process < 0 || loaded.types [ static_cast < size_t > ( loaded.strip ( loaded.functions [ static_cast < size_t > ( process ) ].type ) ) ].count != 10 )
		failures++;

	if ( constant < 0 || loaded.constants [ static_cast < size_t > ( constant ) ].value != 9 )
		failures++;

	if ( bits < 0 || !loaded.member_path ( bits, "b", offset, field ) || loaded.fields [ static_cast < size_t > ( field ) ].bit != 3 )
		failures++;

	if ( loaded.types.count ( ) != db.types.count ( ) || loaded.fields.count ( ) != db.fields.count ( ) || loaded.functions.count ( ) != db.functions.count ( ) )
		failures++;

	if ( loaded.pointer_to ( loaded.builtin ( basic::PLAIN_CHAR ) ) != db.pointer_to ( db.builtin ( basic::PLAIN_CHAR ) ) )
		failures++;

	int32_t accepted = 0;

	for ( int32_t cut = 0; cut < bytes.count ( ); cut += 7 ) {

		store broken;
		base::writer ignored;

		if ( load_library ( bytes.data ( ), static_cast < uint64_t > ( cut ), broken, ignored ) )
			accepted++;

	}

	if ( accepted )
		failures++;

	uint64_t seed = 12345;

	for ( int32_t round = 0; round < 400; round++ ) {

		base::list < uint8_t > damaged = bytes;

		for ( int32_t k = 0; k < 3; k++ ) {

			seed = seed * 6364136223846793005ull + 1442695040888963407ull;
			damaged [ static_cast < size_t > ( ( seed >> 33 ) % static_cast < uint64_t > ( damaged.count ( ) ) ) ] ^= static_cast < uint8_t > ( 1 + ( ( seed >> 20 ) & 0xFE ) );

		}

		store broken;
		base::writer ignored;

		if ( load_library ( damaged.data ( ), static_cast < uint64_t > ( damaged.count ( ) ), broken, ignored ) ) {

			for ( int32_t i = 0; i < broken.types.count ( ); i++ ) {

				broken.size_of ( i );
				broken.align_of ( i );

			}

		}

	}

	sink.add ( "typelib: library round trip " );
	sink.number ( bytes.count ( ) );
	sink.add ( " bytes, " );
	sink.add ( failures ? "FAIL" : "ok" );
	sink.add ( "\n" );

	return failures;

}

int32_t typelib::check_headers ( const store& db, const header_check* checks, int32_t count, test_sink& sink ) {

	int32_t failures = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		const header_check& item = checks [ i ];
		int32_t type = find_subject ( db, item.type );
		int64_t got = -1;

		if ( type >= 0 ) {

			if ( item.member ) {

				int64_t offset = 0;
				int32_t field = -1;

				if ( db.member_path ( type, item.member, offset, field ) )
					got = offset;

			} else
				got = db.size_of ( type );

		}

		bool ok = got == item.expected;

		if ( !ok )
			failures++;

		sink.add ( ok ? "    ok   " : "    FAIL " );
		sink.add ( item.member ? "offsetof(" : "sizeof(" );
		sink.add ( item.type );

		if ( item.member ) {

			sink.add ( ", " );
			sink.add ( item.member );

		}

		sink.add ( ") = " );
		sink.number ( got );

		if ( !ok ) {

			sink.add ( ", want " );
			sink.number ( item.expected );

		}

		sink.add ( "\n" );

	}

	return failures;

}

void typelib::describe_build ( const char* label, const store& db, const report& problems, const build_result& result, test_sink& sink ) {

	store_counts counts = db.counts ( );

	sink.add ( "  " );
	sink.add ( label );
	sink.add ( ": " );
	sink.number ( result.files );
	sink.add ( " files, " );
	sink.number ( result.lines );
	sink.add ( " lines, " );
	sink.number ( result.tokens );
	sink.add ( " tokens; " );
	sink.number ( counts.structs );
	sink.add ( " structs, " );
	sink.number ( counts.unions );
	sink.add ( " unions, " );
	sink.number ( counts.enums );
	sink.add ( " enums, " );
	sink.number ( counts.typedefs );
	sink.add ( " typedefs, " );
	sink.number ( counts.functions );
	sink.add ( " functions, " );
	sink.number ( counts.constants );
	sink.add ( " constants; preprocess " );
	sink.fixed ( result.preprocess_ms );
	sink.add ( " ms, parse " );
	sink.fixed ( result.parse_ms );
	sink.add ( " ms; " );
	sink.number ( problems.total );
	sink.add ( " problems\n" );

	for ( int32_t i = 0; i < problems.problems.count ( ) && i < 12; i++ ) {

		base::writer line;

		problems.format ( i, line );
		sink.add ( "    " );
		sink.add ( line.text ( ) );
		sink.add ( "\n" );

	}

}

void typelib::emit_checks ( const store& db, const char* prologue, const wchar_t* folder, const char* name, test_sink& sink ) {

	if ( !folder || !folder [ 0 ] )
		return;

	base::list < wchar_t > wide;
	base::list < wchar_t > path;

	widen ( name, static_cast < int32_t > ( base::text_length ( name ) ), wide );
	join_wide ( folder, wide.data ( ), path );
	sink.add ( write_check_program ( db, prologue, path.data ( ) ) ? "    wrote compiler check " : "    couldn't write compiler check " );
	sink.add ( path.data ( ) );
	sink.add ( "\n" );

}

int32_t typelib::windows_stress ( test_sink& sink, const wchar_t* emit_folder ) {

	build_options options;

	if ( !windows_sdk_includes ( options.includes ) ) {

		sink.add ( "typelib: no Windows SDK found, windows.h stress skipped\n" );

		return 0;

	}

	sink.add ( "typelib: windows.h from" );

	for ( const base::text& folder : options.includes ) {

		sink.add ( " " );
		sink.add ( folder.get ( ) );

	}

	sink.add ( "\n" );

	int32_t failures = 0;
	const char source [ ] = "#include <windows.h>\n";
	target_kind targets [ 2 ] = { target_kind::WINDOWS_X64, target_kind::WINDOWS_X86 };

	for ( target_kind target : targets ) {

		store db;
		report problems;
		build_result result;

		options.target = target;
		build_text ( source, static_cast < int32_t > ( sizeof ( source ) - 1 ), options, db, problems, result );
		describe_build ( target_names [ static_cast < int32_t > ( target ) ], db, problems, result, sink );

		if ( target == target_kind::WINDOWS_X64 )
			failures += check_headers ( db, windows_header_checks, windows_header_check_count, sink );
		else
			failures += check_headers ( db, windows_x86_header_checks, windows_x86_header_check_count, sink );

		emit_checks ( db, source, emit_folder, target == target_kind::WINDOWS_X64 ? "windows-x64.c" : "windows-x86.c", sink );

		base::list < uint8_t > bytes;

		save_library ( db, bytes );
		sink.add ( "    library " );
		sink.number ( bytes.count ( ) );
		sink.add ( " bytes\n" );

	}

	return failures;

}

int32_t typelib::linux_stress ( const wchar_t* root, test_sink& sink, const wchar_t* emit_folder ) {

	build_options options;

	options.target = target_kind::LINUX_X64;
	linux_includes ( root, options.includes, target_triplet ( target_kind::LINUX_X64 ) );

	if ( options.includes.empty ( ) ) {

		sink.add ( "typelib: no Linux headers under " );
		sink.add ( root );
		sink.add ( "\n" );

		return 1;

	}

	sink.add ( "typelib: Linux headers from" );

	for ( const base::text& folder : options.includes ) {

		sink.add ( " " );
		sink.add ( folder.get ( ) );

	}

	sink.add ( "\n" );

	base::list < char > combined;

	for ( int32_t i = 0; i < linux_stress_header_count; i++ ) {

		base::list < char > text;

		append_text ( text, "#include <" );
		append_text ( text, linux_stress_headers [ i ] );
		append_text ( text, ">\n" );

		for ( char c : text )
			combined.push ( c );

		store db;
		report problems;
		build_result result;

		build_text ( text.data ( ), text.count ( ), options, db, problems, result );
		describe_build ( linux_stress_headers [ i ], db, problems, result, sink );

	}

	store db;
	report problems;
	build_result result;

	build_text ( combined.data ( ), combined.count ( ), options, db, problems, result );
	describe_build ( "all eight", db, problems, result, sink );
	combined.push ( 0 );

	int32_t failures = check_headers ( db, linux_header_checks, linux_header_check_count, sink );

	emit_checks ( db, combined.data ( ), emit_folder, "linux-x64.c", sink );

	return failures;

}

int32_t typelib::self_test ( wchar_t* report_text, int32_t room, const wchar_t* linux_root, const wchar_t* emit_folder ) {

	test_sink sink;
	int32_t failures = 0;

	sink.report = report_text;
	sink.room = room;

	if ( report_text && room > 0 )
		report_text [ 0 ] = 0;

	for ( int32_t i = 0; i < layout_case_count; i++ ) {

		const layout_case& item = layout_cases [ i ];
		report problems;
		int64_t got = 0;

		if ( run_case ( item, got, problems ) )
			continue;

		failures++;
		sink.add ( "FAIL typelib " );
		sink.add ( item.label );
		sink.add ( " (" );
		sink.add ( target_names [ static_cast < int32_t > ( item.target ) ] );
		sink.add ( "): got " );
		sink.number ( got );
		sink.add ( ", want " );
		sink.number ( item.expected );
		sink.add ( "\n" );

		for ( int32_t k = 0; k < problems.problems.count ( ) && k < 4; k++ ) {

			base::writer line;

			problems.format ( k, line );
			sink.add ( "    " );
			sink.add ( line.text ( ) );
			sink.add ( "\n" );

		}

	}

	sink.add ( "typelib: " );
	sink.number ( layout_case_count - failures );
	sink.add ( "/" );
	sink.number ( layout_case_count );
	sink.add ( " layout cases\n" );

	base::list < char > prelude;

	append_text ( prelude, windows_types_source );
	append_text ( prelude, context_source );
	prelude.push ( 0 );

	int32_t runs = survive_prefixes ( prelude.data ( ), target_kind::WINDOWS_X64, 11 );

	runs += survive_prefixes ( linux_types_source, target_kind::LINUX_X64, 5 );

	for ( int32_t i = 0; i < layout_case_count; i += 9 )
		runs += survive_prefixes ( layout_cases [ i ].source, layout_cases [ i ].target, 3 );

	runs += survive_soup ( 600 );
	sink.add ( "typelib: survived " );
	sink.number ( runs );
	sink.add ( " truncated and random inputs\n" );

	failures += round_trip ( sink );

	if ( emit_folder && emit_folder [ 0 ] ) {

		sink.add ( "typelib: wrote " );
		sink.number ( emit_case_programs ( emit_folder ) );
		sink.add ( " case programs for compiler checks\n" );

	}

	failures += windows_stress ( sink, emit_folder );

	if ( linux_root && linux_root [ 0 ] )
		failures += linux_stress ( linux_root, sink, emit_folder );

	return failures;

}