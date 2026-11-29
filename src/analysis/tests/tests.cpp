#include "analysis/tests/tests.h"

void analysis::blob_put ( base::list < uint8_t >& image, uint64_t at, uint64_t value, int32_t size ) {

	for ( int32_t i = 0; i < size; i++ )
		image [ static_cast < size_t > ( at ) + static_cast < size_t > ( i ) ] = static_cast < uint8_t > ( value >> ( i * 8 ) );

}

void analysis::blob_bytes ( base::list < uint8_t >& image, uint64_t at, const uint8_t* bytes, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ )
		image [ static_cast < size_t > ( at ) + static_cast < size_t > ( i ) ] = bytes [ i ];

}

void analysis::build_blob ( base::list < uint8_t >& image ) {

	image.resize ( 0xC00 );

	for ( size_t i = 0; i < image.size ( ); i++ )
		image [ i ] = 0;

	for ( size_t i = 0x400; i < 0x600; i++ )
		image [ i ] = 0xCC;

	blob_put ( image, 0x00, 0x5A4D, 2 );
	blob_put ( image, 0x3C, 0x40, 4 );
	blob_put ( image, 0x40, 0x00004550, 4 );
	blob_put ( image, 0x44, 0x8664, 2 );
	blob_put ( image, 0x46, 3, 2 );
	blob_put ( image, 0x54, 0xF0, 2 );
	blob_put ( image, 0x56, 0x22, 2 );
	blob_put ( image, 0x58, 0x20B, 2 );
	blob_put ( image, 0x58 + 16, 0x1010, 4 );
	blob_put ( image, 0x58 + 24, 0x140000000ull, 8 );
	blob_put ( image, 0x58 + 32, 0x1000, 4 );
	blob_put ( image, 0x58 + 36, 0x200, 4 );
	blob_put ( image, 0x58 + 56, 0x4000, 4 );
	blob_put ( image, 0x58 + 60, 0x400, 4 );
	blob_put ( image, 0x58 + 68, 3, 2 );
	blob_put ( image, 0x58 + 108, 16, 4 );
	blob_put ( image, 0xC8 + 3 * 8, 0x3000, 4 );
	blob_put ( image, 0xC8 + 3 * 8 + 4, 48, 4 );
	blob_put ( image, 0xC8 + 10 * 8, 0x2100, 4 );
	blob_put ( image, 0xC8 + 10 * 8 + 4, 0x140, 4 );

	static const uint8_t text_name [ 8 ] = { '.', 't', 'e', 'x', 't', 0, 0, 0 };
	static const uint8_t rdata_name [ 8 ] = { '.', 'r', 'd', 'a', 't', 'a', 0, 0 };
	static const uint8_t pdata_name [ 8 ] = { '.', 'p', 'd', 'a', 't', 'a', 0, 0 };
	const uint8_t* names [ 3 ] = { text_name, rdata_name, pdata_name };
	const uint32_t layout [ 3 ] [ 5 ] = { { 0x200, 0x1000, 0x200, 0x400, 0x60000020 }, { 0x400, 0x2000, 0x400, 0x600, 0x40000040 }, { 0x200, 0x3000, 0x200, 0xA00, 0x40000040 } };

	for ( int32_t s = 0; s < 3; s++ ) {

		uint64_t at = 0x148 + static_cast < uint64_t > ( s ) * 40;

		blob_bytes ( image, at, names [ s ], 8 );
		blob_put ( image, at + 8, layout [ s ] [ 0 ], 4 );
		blob_put ( image, at + 12, layout [ s ] [ 1 ], 4 );
		blob_put ( image, at + 16, layout [ s ] [ 2 ], 4 );
		blob_put ( image, at + 20, layout [ s ] [ 3 ], 4 );
		blob_put ( image, at + 36, layout [ s ] [ 4 ], 4 );

	}

	static const uint8_t first [ ] = { 0x48, 0x83, 0xEC, 0x28, 0xFF, 0x15, 0xF6, 0x0F, 0x00, 0x00, 0xCC, 0x48, 0x83, 0xC4, 0x28, 0xC3 };
	static const uint8_t second [ ] = { 0x48, 0x83, 0xEC, 0x28, 0xE8, 0xE7, 0xFF, 0xFF, 0xFF, 0x48, 0x83, 0xC4, 0x28, 0xC3 };
	static const uint8_t thunk [ ] = { 0xFF, 0x25, 0xD2, 0x0F, 0x00, 0x00 };
	static const uint8_t guarded [ ] = { 0x48, 0x83, 0xEC, 0x28, 0x90, 0x33, 0xC0, 0x48, 0x83, 0xC4, 0x28, 0xC3, 0xB8, 0x01, 0x00, 0x00, 0x00, 0x48, 0x83, 0xC4, 0x28, 0xC3 };
	static const uint8_t filter [ ] = { 0xB8, 0x01, 0x00, 0x00, 0x00, 0xC3 };

	blob_bytes ( image, 0x1000 - 0xC00, first, sizeof ( first ) );
	blob_bytes ( image, 0x1010 - 0xC00, second, sizeof ( second ) );
	blob_bytes ( image, 0x1030 - 0xC00, thunk, sizeof ( thunk ) );
	blob_bytes ( image, 0x1040 - 0xC00, guarded, sizeof ( guarded ) );
	blob_bytes ( image, 0x1060 - 0xC00, filter, sizeof ( filter ) );

	static const uint8_t plain_unwind [ 8 ] = { 0x01, 0x04, 0x01, 0x00, 0x04, 0x42, 0x00, 0x00 };
	static const uint8_t handled_unwind [ 8 ] = { 0x09, 0x04, 0x01, 0x00, 0x04, 0x42, 0x00, 0x00 };

	blob_bytes ( image, 0x2010 - 0x1A00, plain_unwind, 8 );
	blob_bytes ( image, 0x2020 - 0x1A00, handled_unwind, 8 );
	blob_put ( image, 0x2028 - 0x1A00, 0x1030, 4 );
	blob_put ( image, 0x202C - 0x1A00, 1, 4 );
	blob_put ( image, 0x2030 - 0x1A00, 0x1044, 4 );
	blob_put ( image, 0x2034 - 0x1A00, 0x1047, 4 );
	blob_put ( image, 0x2038 - 0x1A00, 0x1060, 4 );
	blob_put ( image, 0x203C - 0x1A00, 0x104C, 4 );
	blob_put ( image, 0x2100 - 0x1A00, 0x140, 4 );
	blob_put ( image, 0x2180 - 0x1A00, 0x140002200ull, 8 );
	blob_put ( image, 0x2188 - 0x1A00, 2, 8 );
	blob_put ( image, 0x2200 - 0x1A00, 0x1010, 4 );
	blob_put ( image, 0x2204 - 0x1A00, 0x1060, 4 );

	const uint32_t pdata [ 4 ] [ 3 ] = { { 0x1000, 0x1010, 0x2010 }, { 0x1010, 0x101E, 0x2010 }, { 0x1040, 0x1056, 0x2020 }, { 0x1060, 0x1066, 0x2010 } };

	for ( int32_t i = 0; i < 4; i++ ) {

		for ( int32_t k = 0; k < 3; k++ )
			blob_put ( image, 0x3000 - 0x2600 + static_cast < uint64_t > ( i ) * 12 + static_cast < uint64_t > ( k ) * 4, pdata [ i ] [ k ], 4 );

	}

}

bool analysis::has_ref ( const database& db, uint64_t target, uint64_t source, ref type ) {

	int32_t first = 0;
	int32_t count = 0;

	db.refs_to ( target, first, count );

	for ( int32_t k = 0; k < count; k++ ) {

		const xref& item = db.refs [ static_cast < size_t > ( first + k ) ];

		if ( item.type == type && db.ref_source ( item ) == source )
			return true;

	}

	return false;

}

void analysis::blob_check ( bool ok, const wchar_t* what, int32_t& failures, int32_t& passed, base::writer& line ) {

	if ( ok ) {

		passed++;

		return;

	}

	failures++;
	line.add ( L"FAIL analysis " ).add ( what ).add ( L"\n" );

}

int32_t analysis::analysis_self_test ( wchar_t* report, int32_t room ) {

	int32_t failures = 0;
	int32_t passed = 0;
	int32_t used = 0;
	base::writer line;
	base::writer problem;
	base::list < uint8_t > image;
	loader::binary file;
	database db;

	blob_check ( is_noreturn_name ( L"?terminate@@YAXXZ" ), L"mangled terminate is noreturn", failures, passed, line );
	blob_check ( !is_noreturn_name ( L"?terminate@std@@YAXXZ" ) && !is_noreturn_name ( L"?printf@@YAXXZ" ) && !is_noreturn_name ( L"??2@YAPEAX_K@Z" ), L"other mangled names return", failures, passed, line );

	build_blob ( image );

	bool opened = file.open_memory ( image.data ( ), image.size ( ), L"blob", problem ) && file.type == loader::format::PE64;

	blob_check ( opened, L"synthetic image opens", failures, passed, line );

	if ( opened ) {

		loader::import& stop = file.imports.emplace ( );

		stop.name.set ( L"?terminate@@YAXXZ" );
		stop.slot = 0x140002000ull;

		loader::import& handler = file.imports.emplace ( );

		handler.name.set ( L"__C_specific_handler" );
		handler.slot = 0x140002008ull;

		db.thread_limit = 1;

		bool built = db.build ( file, nullptr );
		int32_t first = db.function_starting ( 0x140001000ull );
		int32_t second = db.function_starting ( 0x140001010ull );
		int32_t thunk = db.function_starting ( 0x140001030ull );

		blob_check ( built && db.functions.count ( ) == 5, L"five functions", failures, passed, line );
		blob_check ( db.is_start ( 0x140001004ull ) && !db.is_start ( 0x14000100Aull ) && !db.is_start ( 0x14000100Bull ), L"no code after a noreturn import call", failures, passed, line );
		blob_check ( !db.call_returns ( 0x140001004ull ) && !db.call_returns ( 0x140001014ull ) && db.call_returns ( 0x140001010ull ), L"calls to noreturn targets do not return", failures, passed, line );
		blob_check ( first >= 0 && ( db.functions [ static_cast < size_t > ( first ) ].flags & NORETURN ) && second >= 0 && !( db.functions [ static_cast < size_t > ( second ) ].flags & NORETURN ), L"noreturn flag", failures, passed, line );
		blob_check ( db.is_start ( 0x140001019ull ), L"code after a local noreturn call stays code", failures, passed, line );
		blob_check ( thunk >= 0 && ( db.functions [ static_cast < size_t > ( thunk ) ].flags & THUNK ), L"exception handler thunk is a function", failures, passed, line );
		blob_check ( db.function_starting ( 0x14000104Cull ) < 0 && db.function_starting ( 0x140001060ull ) >= 0, L"scope targets make no new functions", failures, passed, line );
		blob_check ( has_ref ( db, 0x140001000ull, 0x140003000ull, ref::DIRECTORY ) && has_ref ( db, 0x140001010ull, 0x140003000ull, ref::DIRECTORY ) && has_ref ( db, 0x140002010ull, 0x140003000ull, ref::DIRECTORY ), L"pdata entry refs", failures, passed, line );
		blob_check ( has_ref ( db, 0x140001056ull, 0x140003018ull, ref::DIRECTORY ) && has_ref ( db, 0x140002020ull, 0x140003018ull, ref::DIRECTORY ), L"pdata end and unwind refs", failures, passed, line );
		blob_check ( has_ref ( db, 0x140001030ull, 0x140002028ull, ref::DIRECTORY ), L"unwind handler ref", failures, passed, line );
		blob_check ( has_ref ( db, 0x140001044ull, 0x140002030ull, ref::DIRECTORY ) && has_ref ( db, 0x140001060ull, 0x140002030ull, ref::DIRECTORY ) && has_ref ( db, 0x14000104Cull, 0x140002030ull, ref::DIRECTORY ), L"scope table refs", failures, passed, line );
		blob_check ( has_ref ( db, 0x140001010ull, 0x140002200ull, ref::DIRECTORY ) && has_ref ( db, 0x140001060ull, 0x140002204ull, ref::DIRECTORY ), L"guard table refs", failures, passed, line );
		blob_check ( has_ref ( db, 0x140001000ull, 0x140001014ull, ref::CALL ) && has_ref ( db, 0x140002000ull, 0x140001004ull, ref::CALL ), L"call refs kept", failures, passed, line );

	}

	line.add ( L"analysis: " ).number ( passed ).add ( L" passed, " ).number ( failures ).add ( L" failed" );

	for ( const wchar_t* at = line.text ( ); *at && used < room - 1; at++ )
		report [ used++ ] = *at;

	if ( room > 0 )
		report [ used ] = 0;

	return failures;

}
