#ifdef PLUMB_HARNESS

#include "analysis/diff/tests/tests.h"
#include "analysis/diff/match/match.h"
#include "base/strings/strings.h"

void analysis::diff_verify ( gauge::test_tally& tally, bool ok, const wchar_t* what ) {

	if ( ok ) {

		tally.passed++;

		return;

	}

	tally.failed++;
	tally.notes.add ( L"diff fail " ).add ( what ).add ( L"\n" );

}

void analysis::make_shape ( function_shape& out, uint64_t exact, uint32_t instructions, uint32_t blocks, uint32_t calls, uint32_t seed ) {

	out = function_shape ( );
	out.exact = exact;
	out.instructions = instructions;
	out.blocks = blocks;
	out.calls = calls;
	out.returns = 1;

	for ( uint32_t i = 0; i < instructions; i++ )
		out.mix [ ( i * 7 + seed ) % mix_buckets ]++;

}

void analysis::link_call ( program_shape& program, int32_t caller, int32_t callee ) {

	program.callees [ static_cast < size_t > ( caller ) ].push ( callee );
	program.callers [ static_cast < size_t > ( callee ) ].push ( caller );

}

int32_t analysis::diff_self_test ( wchar_t* report, int32_t room ) {

	gauge::test_tally tally;
	program_shape here;
	program_shape there;

	here.shapes.resize ( 5 );
	here.callees.resize ( 5 );
	here.callers.resize ( 5 );
	there.shapes.resize ( 5 );
	there.callees.resize ( 5 );
	there.callers.resize ( 5 );

	make_shape ( here.shapes [ 0 ], 0x1111, 40, 6, 2, 1 );
	make_shape ( there.shapes [ 0 ], 0x1111, 40, 6, 2, 1 );
	make_shape ( here.shapes [ 1 ], 0x2222, 30, 5, 0, 3 );
	make_shape ( there.shapes [ 2 ], 0x9999, 31, 5, 0, 3 );
	make_shape ( here.shapes [ 2 ], 0x3333, 12, 2, 0, 5 );
	make_shape ( there.shapes [ 1 ], 0x3333, 12, 2, 0, 5 );
	make_shape ( here.shapes [ 3 ], 0x4444, 200, 30, 4, 9 );
	make_shape ( there.shapes [ 4 ], 0x5555, 190, 29, 4, 9 );
	make_shape ( here.shapes [ 4 ], 0x6666, 50, 9, 1, 11 );
	make_shape ( there.shapes [ 3 ], 0x7777, 9, 1, 0, 2 );

	link_call ( here, 0, 1 );
	link_call ( here, 0, 2 );
	link_call ( there, 0, 2 );
	link_call ( there, 0, 1 );

	program_match result;

	result.here_match.fill ( 5, -1 );
	result.there_match.fill ( 5, -1 );
	result.score.fill ( 5, 0.0f );
	result.how.fill ( 5, match_how::NONE );

	base::list < keyed_slot > left;
	base::list < keyed_slot > right;

	for ( int32_t i = 0; i < 5; i++ ) {

		left.push ( keyed_slot { here.shapes [ static_cast < size_t > ( i ) ].exact, i } );
		right.push ( keyed_slot { there.shapes [ static_cast < size_t > ( i ) ].exact, i } );

	}

	int32_t exact = pair_unique_keys ( left, right, here, there, result, match_how::EXACT );

	diff_verify ( tally, exact == 2 && result.here_match [ 0 ] == 0 && result.here_match [ 2 ] == 1 && result.score [ 0 ] == 1.0f, L"identical functions pair by bytes, even when moved" );

	int32_t through = pair_through_calls ( here, there, result );

	diff_verify ( tally, through == 1 && result.here_match [ 1 ] == 2 && result.how [ 1 ] == match_how::CALLS && result.score [ 1 ] > 0.9f, L"a changed callee pairs through its caller" );

	int32_t similar = pair_similar ( here, there, result );

	diff_verify ( tally, similar == 1 && result.here_match [ 3 ] == 4 && result.how [ 3 ] == match_how::SIMILAR, L"a large changed function pairs by shape" );
	diff_verify ( tally, result.here_match [ 4 ] < 0 && result.there_match [ 3 ] < 0, L"unlike functions stay unpaired" );

	count_states ( here, there, result );

	diff_verify ( tally, result.same == 2 && result.changed == 2 && result.only_here == 1 && result.only_there == 1, L"state counts" );

	function_shape a;
	function_shape b;

	make_shape ( a, 1, 100, 10, 3, 4 );
	make_shape ( b, 2, 100, 10, 3, 4 );

	diff_verify ( tally, shape_similarity ( a, b ) > 0.999 && structure_key ( a ) == structure_key ( b ), L"same shape scores 1" );

	make_shape ( b, 2, 20, 3, 0, 17 );

	diff_verify ( tally, shape_similarity ( a, b ) < 0.6, L"different shapes score low" );
	diff_verify ( tally, base::same_text ( match_how_word ( match_how::CALLS ), L"call graph" ), L"match reasons are named" );

	base::writer line;

	line.add ( tally.notes.text ( ) ).add ( L"diff: " ).number ( tally.passed ).add ( L" passed, " ).number ( tally.failed ).add ( L" failed" );
	base::copy_text ( line.text ( ), report, room );

	return tally.failed;

}

#endif
