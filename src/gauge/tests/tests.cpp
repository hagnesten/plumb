#ifdef PLUMB_HARNESS

#include "gauge/tests/tests.h"
#include "gauge/value/value.h"
#include "gauge/scan/scan.h"
#include "gauge/pointers/pointers.h"
#include "gauge/watch/watch.h"
#include "gauge/objects/objects.h"
#include "gauge/anchors/anchors.h"
#include "base/strings/strings.h"

gauge::fake_area& gauge::fake_add ( fake_memory& memory, uint64_t base, uint64_t size, bool writable, bool image ) {

	fake_area& area = memory.areas.emplace ( );

	area.base = base;
	area.bytes.resize ( static_cast < size_t > ( size ) );
	area.writable = writable;
	area.image = image;

	for ( uint64_t i = 0; i < size; i++ )
		area.bytes [ static_cast < size_t > ( i ) ] = static_cast < uint8_t > ( ( i * 7 + 3 ) & 0x3F );

	return area;

}

void gauge::fake_put ( fake_memory& memory, uint64_t address, const void* data, size_t size ) {

	fake_write ( &memory, address, data, size );

}

int32_t gauge::fake_regions ( void* context, base::list < region >& out ) {

	fake_memory& memory = *static_cast < fake_memory* > ( context );

	out.clear ( );

	for ( const fake_area& area : memory.areas ) {

		region& item = out.emplace ( );

		item.base = area.base;
		item.size = static_cast < uint64_t > ( area.bytes.count ( ) );
		item.writable = area.writable;
		item.image = area.image;
		item.executable = area.executable;

	}

	return out.count ( );

}

bool gauge::fake_read ( void* context, uint64_t address, void* out, size_t size ) {

	fake_memory& memory = *static_cast < fake_memory* > ( context );

	for ( const fake_area& area : memory.areas ) {

		uint64_t end = area.base + static_cast < uint64_t > ( area.bytes.count ( ) );

		if ( address >= area.base && address + size <= end && address + size >= address ) {

			__builtin_memcpy ( out, area.bytes.data ( ) + ( address - area.base ), size );

			return true;

		}

	}

	return false;

}

bool gauge::fake_write ( void* context, uint64_t address, const void* data, size_t size ) {

	fake_memory& memory = *static_cast < fake_memory* > ( context );

	for ( fake_area& area : memory.areas ) {

		uint64_t end = area.base + static_cast < uint64_t > ( area.bytes.count ( ) );

		if ( address >= area.base && address + size <= end ) {

			__builtin_memcpy ( area.bytes.data ( ) + ( address - area.base ), data, size );

			return true;

		}

	}

	return false;

}

int32_t gauge::fake_modules ( void* context, base::list < module_span >& out ) {

	fake_memory& memory = *static_cast < fake_memory* > ( context );

	out = memory.modules;

	return out.count ( );

}

gauge::source gauge::fake_source ( fake_memory& memory, bool threaded ) {

	source made;

	made.context = &memory;
	made.regions = fake_regions;
	made.read = fake_read;
	made.write = fake_write;
	made.modules = fake_modules;
	made.threaded = threaded;
	made.pointer_size = 8;

	return made;

}

void gauge::check ( test_tally& tally, bool ok, const wchar_t* what ) {

	if ( ok ) {

		tally.passed++;

		return;

	}

	tally.failed++;
	tally.notes.add ( L"gauge fail " ).add ( what ).add ( L"\n" );

}

void gauge::test_values ( test_tally& tally ) {

	uint64_t bits = 0;
	double real = 0.0;

	check ( tally, parse_number ( value_type::DWORD, L"100", false, bits, real ) && bits == 100, L"parse 100" );
	check ( tally, parse_number ( value_type::DWORD, L"-5", false, bits, real ) && bits == 0xFFFFFFFBull && real == -5.0, L"parse -5" );
	check ( tally, parse_number ( value_type::WORD, L"0x1F", false, bits, real ) && bits == 0x1F, L"parse 0x1F" );
	check ( tally, parse_number ( value_type::BYTE, L"ff", true, bits, real ) && bits == 0xFF, L"parse hex ff" );
	check ( tally, parse_number ( value_type::QWORD, L"-1", false, bits, real ) && bits == ~0ull, L"parse qword -1" );
	check ( tally, !parse_number ( value_type::DWORD, L"12z", false, bits, real ), L"reject 12z" );
	check ( tally, parse_number ( value_type::FLOAT, L"2,5", false, bits, real ) && bits == 0x40200000ull, L"parse float 2,5" );
	check ( tally, parse_number ( value_type::DOUBLE, L"-0.75", false, bits, real ) && real == -0.75, L"parse double" );
	check ( tally, typed_decimals ( L"2.50" ) == 2 && typed_decimals ( L"3" ) == 0 && typed_decimals ( L"1.5e3" ) == 1, L"typed decimals" );

	pattern p;

	check ( tally, parse_pattern ( value_type::BYTES, L"48 8B ?? 05", p ) && p.length == 4 && p.wild && p.mask [ 2 ] == 0 && p.bytes [ 1 ] == 0x8B, L"bytes with wildcard" );
	check ( tally, parse_pattern ( value_type::BYTES, L"4889??05", p ) && p.length == 4 && p.mask [ 2 ] == 0 && p.bytes [ 3 ] == 0x05, L"packed bytes" );
	check ( tally, parse_pattern ( value_type::BYTES, L"4? C3", p ) && p.length == 2 && p.mask [ 0 ] == 0xF0 && p.bytes [ 0 ] == 0x40, L"nibble wildcard" );
	check ( tally, !parse_pattern ( value_type::BYTES, L"4G", p ), L"reject bad bytes" );
	check ( tally, parse_pattern ( value_type::UTF16, L"Hi", p ) && p.length == 4 && p.bytes [ 0 ] == 'H' && p.bytes [ 1 ] == 0 && p.bytes [ 2 ] == 'i', L"utf16 pattern" );

	uint8_t word [ 4 ] = { 0x10, 0x27, 0, 0 };
	base::writer shown;

	format_value ( value_type::DWORD, word, 4, false, shown );
	check ( tally, base::same_text ( shown.text ( ), L"10000" ), L"format dword" );
	shown.clear ( );
	format_value ( value_type::DWORD, word, 4, true, shown );
	check ( tally, base::same_text ( shown.text ( ), L"00002710" ), L"format hex dword" );

	uint8_t encoded [ 16 ];
	int32_t length = 0;

	check ( tally, encode_value ( value_type::WORD, L"-2", false, encoded, 16, length ) && length == 2 && encoded [ 0 ] == 0xFE && encoded [ 1 ] == 0xFF, L"encode word" );

	query q;
	base::writer problem;

	check ( tally, build_query ( q, value_type::FLOAT, rule::EXACT, L"2.5", nullptr, false, problem ) && q.tolerance > 0.049 && q.tolerance < 0.051, L"float tolerance from decimals" );
	check ( tally, build_query ( q, value_type::DWORD, rule::BETWEEN, L"20", L"10", false, problem ) && q.low == 10.0 && q.high == 20.0, L"range swaps ends" );
	check ( tally, !build_query ( q, value_type::DWORD, rule::EXACT, L"", nullptr, false, problem ) && problem.size ( ) > 0, L"empty value is a problem" );
	check ( tally, !build_query ( q, value_type::ASCII, rule::INCREASED, L"ab", nullptr, false, problem ), L"text cannot increase" );

}

void gauge::test_scans ( test_tally& tally ) {

	fake_memory memory;
	scan_options options;
	session s;
	query q;
	base::writer problem;

	fake_add ( memory, 0x10000, 0x10000, true, false );
	fake_add ( memory, 0x40000, 0x500000, true, false );
	fake_add ( memory, 0x1000000, 0x1000, false, true );

	uint32_t magic = 0x12345;

	fake_put ( memory, 0x10010, &magic, 4 );
	fake_put ( memory, 0x10021, &magic, 4 );
	fake_put ( memory, 0x40000 + ( 4 << 20 ) - 2, &magic, 4 );
	fake_put ( memory, 0x1000010, &magic, 4 );

	source from = fake_source ( memory, false );

	build_query ( q, value_type::DWORD, rule::EXACT, L"74565", nullptr, false, problem );
	q.aligned = true;
	first_scan ( s, from, q, options, problem );
	check ( tally, s.total == 1 && result_address ( s, 0 ) == 0x10010, L"aligned exact finds only the aligned copy in writable memory" );

	q.aligned = false;
	first_scan ( s, from, q, options, problem );
	check ( tally, s.total == 3, L"unaligned exact finds all writable copies" );

	bool straddle = false;

	for ( int64_t i = 0; i < s.total; i++ )
		straddle = straddle || result_address ( s, i ) == 0x40000 + ( 4 << 20 ) - 2;

	check ( tally, straddle, L"a value across a chunk edge is found once" );

	options.writable_only = false;
	first_scan ( s, from, q, options, problem );
	check ( tally, s.total == 4, L"read-only regions join when asked" );
	options.writable_only = true;

	q.aligned = true;
	build_query ( q, value_type::DWORD, rule::EXACT, L"74565", nullptr, false, problem );
	first_scan ( s, from, q, options, problem );

	uint32_t more = magic + 5;

	fake_put ( memory, 0x10010, &more, 4 );
	build_query ( q, value_type::DWORD, rule::INCREASED_BY, L"5", nullptr, false, problem );
	next_scan ( s, from, q, options, problem );
	check ( tally, s.total == 1 && s.rounds == 2, L"increased by 5" );

	build_query ( q, value_type::DWORD, rule::UNCHANGED, nullptr, nullptr, false, problem );
	next_scan ( s, from, q, options, problem );
	check ( tally, s.total == 1, L"unchanged keeps it" );

	uint32_t less = 7;

	fake_put ( memory, 0x10010, &less, 4 );
	build_query ( q, value_type::DWORD, rule::DECREASED, nullptr, nullptr, false, problem );
	next_scan ( s, from, q, options, problem );
	check ( tally, s.total == 1, L"decreased" );

	build_query ( q, value_type::DWORD, rule::CHANGED, nullptr, nullptr, false, problem );
	next_scan ( s, from, q, options, problem );
	check ( tally, s.total == 0, L"changed drops a still value" );

	for ( int32_t i = 0; i < 6; i++ ) {

		uint32_t n = 10 + static_cast < uint32_t > ( i ) * 4;

		fake_put ( memory, 0x18000 + static_cast < uint64_t > ( i ) * 8, &n, 4 );

	}

	build_query ( q, value_type::DWORD, rule::BETWEEN, L"14", L"22", false, problem );
	first_scan ( s, from, q, options, problem );

	int32_t inside = 0;

	for ( int64_t i = 0; i < s.total; i++ ) {

		uint64_t at = result_address ( s, i );

		if ( at >= 0x18000 && at < 0x18030 )
			inside++;

	}

	check ( tally, inside == 3, L"between is inclusive" );

	build_query ( q, value_type::DWORD, rule::BIGGER, L"0x3FFFFFFF", nullptr, false, problem );
	first_scan ( s, from, q, options, problem );

	int64_t bigger = s.total;

	build_query ( q, value_type::DWORD, rule::SMALLER, L"0x40000000", nullptr, false, problem );
	first_scan ( s, from, q, options, problem );
	check ( tally, bigger + s.total == ( 0x10000 + 0x500000 ) / 4, L"bigger and smaller split every slot" );

	float floats [ 3 ] = { 2.5f, 2.44f, 2.54f };

	fake_put ( memory, 0x1A000, floats, sizeof ( floats ) );
	build_query ( q, value_type::FLOAT, rule::EXACT, L"2.5", nullptr, false, problem );
	first_scan ( s, from, q, options, problem );

	int32_t near = 0;

	for ( int64_t i = 0; i < s.total; i++ ) {

		uint64_t at = result_address ( s, i );

		if ( at >= 0x1A000 && at < 0x1A00C )
			near++;

	}

	check ( tally, near == 2, L"float exact rounds to the typed decimals" );

	double reals [ 2 ] = { -1234.5, 99.25 };

	fake_put ( memory, 0x1B000, reals, sizeof ( reals ) );
	build_query ( q, value_type::DOUBLE, rule::EXACT, L"-1234.5", nullptr, false, problem );
	first_scan ( s, from, q, options, problem );
	check ( tally, s.total == 1 && result_address ( s, 0 ) == 0x1B000, L"double exact" );

	uint64_t big = 0x1122334455667788ull;
	uint16_t small = 0xBEEF;
	uint8_t one = 0xEE;

	fake_put ( memory, 0x1C000, &big, 8 );
	fake_put ( memory, 0x1C010, &small, 2 );
	fake_put ( memory, 0x1C021, &one, 1 );
	build_query ( q, value_type::QWORD, rule::EXACT, L"0x1122334455667788", nullptr, false, problem );
	first_scan ( s, from, q, options, problem );
	check ( tally, s.total == 1, L"qword exact" );
	build_query ( q, value_type::WORD, rule::EXACT, L"beef", nullptr, true, problem );
	first_scan ( s, from, q, options, problem );
	check ( tally, s.total >= 1 && result_address ( s, 0 ) <= 0x1C010, L"word exact in hex" );
	build_query ( q, value_type::BYTE, rule::EXACT, L"238", nullptr, false, problem );
	first_scan ( s, from, q, options, problem );

	bool found_byte = false;

	for ( int64_t i = 0; i < s.total; i++ )
		found_byte = found_byte || result_address ( s, i ) == 0x1C021;

	check ( tally, found_byte, L"byte exact" );

	session single;
	session threaded;
	source many = fake_source ( memory, true );
	scan_options split = options;

	split.threads = 4;
	build_query ( q, value_type::BYTE, rule::SMALLER, L"9", nullptr, false, problem );
	first_scan ( single, from, q, options, problem );
	first_scan ( threaded, many, q, split, problem );

	bool same = single.total == threaded.total && single.total > 1000;

	for ( int64_t i = 0; same && i < single.total; i += 97 )
		same = result_address ( single, i ) == result_address ( threaded, i );

	check ( tally, same, L"four threads give the same ordered results" );

	scan_options capped = options;

	capped.limit = 100;
	first_scan ( s, from, q, capped, problem );
	check ( tally, s.total == 100 && s.truncated, L"result limit truncates and says so" );

}

void gauge::test_sequences ( test_tally& tally ) {

	fake_memory memory;
	scan_options options;
	session s;
	query q;
	base::writer problem;

	fake_add ( memory, 0x20000, 0x8000, true, false );

	const char* text = "Player One";
	const wchar_t* wide = L"Gold";
	uint8_t code [ 6 ] = { 0x48, 0x8B, 0x05, 0x10, 0x20, 0xC3 };

	fake_put ( memory, 0x20101, text, 10 );
	fake_put ( memory, 0x20400, "player one", 10 );
	fake_put ( memory, 0x20802, wide, 8 );
	fake_put ( memory, 0x20C03, code, 6 );

	source from = fake_source ( memory, false );

	build_query ( q, value_type::ASCII, rule::EXACT, L"Player One", nullptr, false, problem );
	first_scan ( s, from, q, options, problem );
	check ( tally, s.total == 1 && result_address ( s, 0 ) == 0x20101, L"text exact is case sensitive" );

	q.case_blind = true;
	build_query ( q, value_type::ASCII, rule::EXACT, L"PLAYER one", nullptr, false, problem );
	first_scan ( s, from, q, options, problem );
	check ( tally, s.total == 2, L"text ignoring case" );
	q.case_blind = false;

	build_query ( q, value_type::UTF16, rule::EXACT, L"Gold", nullptr, false, problem );
	first_scan ( s, from, q, options, problem );
	check ( tally, s.total == 1 && result_address ( s, 0 ) == 0x20802, L"utf-16 exact" );

	build_query ( q, value_type::BYTES, rule::EXACT, L"48 8B ?? ?? 20 C3", nullptr, false, problem );
	first_scan ( s, from, q, options, problem );
	check ( tally, s.total == 1 && result_address ( s, 0 ) == 0x20C03, L"byte pattern with wildcards" );

	fake_put ( memory, 0x20C05, "\x07", 1 );
	build_query ( q, value_type::BYTES, rule::CHANGED, L"48 8B ?? ?? 20 C3", nullptr, false, problem );
	next_scan ( s, from, q, options, problem );
	check ( tally, s.total == 1, L"byte pattern changed" );

	uint8_t shown [ 8 ] = { };

	check ( tally, result_previous ( s, 0, shown, 8 ) && shown [ 2 ] == 0x07, L"previous value follows the last scan" );

}

void gauge::test_unknown ( test_tally& tally ) {

	fake_memory memory;
	scan_options options;
	session s;
	query q;
	base::writer problem;

	fake_add ( memory, 0x30000, 0x100000, true, false );
	fake_add ( memory, 0x200000, 0x40000, true, false );

	source from = fake_source ( memory, true );

	options.list_threshold = 1000;
	build_query ( q, value_type::DWORD, rule::UNKNOWN, nullptr, nullptr, false, problem );
	first_scan ( s, from, q, options, problem );
	check ( tally, s.snapshot && s.total == ( 0x100000 + 0x40000 ) / 4, L"unknown keeps every aligned slot" );
	check ( tally, result_address ( s, 5 ) == 0x30014 && result_address ( s, 0x100000 / 4 ) == 0x200000, L"snapshot index maps to addresses" );

	uint32_t value = 0;

	fake_read ( &memory, 0x30040, &value, 4 );
	value += 3;
	fake_put ( memory, 0x30040, &value, 4 );
	fake_read ( &memory, 0x2001C0, &value, 4 );
	value -= 1;
	fake_put ( memory, 0x2001C0, &value, 4 );

	build_query ( q, value_type::DWORD, rule::UNCHANGED, nullptr, nullptr, false, problem );
	next_scan ( s, from, q, options, problem );
	check ( tally, s.snapshot && s.total == ( 0x100000 + 0x40000 ) / 4 - 2, L"unchanged on a snapshot" );

	fake_read ( &memory, 0x30080, &value, 4 );
	value += 3;
	fake_put ( memory, 0x30080, &value, 4 );
	build_query ( q, value_type::DWORD, rule::INCREASED, nullptr, nullptr, false, problem );
	next_scan ( s, from, q, options, problem );
	check ( tally, !s.snapshot && s.total == 1 && result_address ( s, 0 ) == 0x30080, L"snapshot turns into a list when small" );

	session wide;
	scan_options keep_snapshot = options;

	keep_snapshot.list_threshold = 0;
	build_query ( q, value_type::QWORD, rule::UNKNOWN, nullptr, nullptr, false, problem );
	first_scan ( wide, from, q, keep_snapshot, problem );

	uint8_t flip = 0;

	fake_read ( &memory, 0x6FFFF, &flip, 1 );
	flip ^= 0x5A;
	fake_put ( memory, 0x6FFFF, &flip, 1 );
	fake_read ( &memory, 0x70000, &flip, 1 );
	flip ^= 0x5A;
	fake_put ( memory, 0x70000, &flip, 1 );
	build_query ( q, value_type::QWORD, rule::CHANGED, nullptr, nullptr, false, problem );
	next_scan ( wide, from, q, keep_snapshot, problem );
	check ( tally, wide.snapshot && wide.total == 2 && result_address ( wide, 0 ) == 0x6FFF8 && result_address ( wide, 1 ) == 0x70000, L"changed across a read piece edge" );

	build_query ( q, value_type::QWORD, rule::UNCHANGED, nullptr, nullptr, false, problem );
	next_scan ( wide, from, q, keep_snapshot, problem );
	check ( tally, wide.total == 2, L"next round compares against the fresh copy" );

	scan_options tight = options;

	tight.snapshot_budget = 0x1000;
	build_query ( q, value_type::DWORD, rule::UNKNOWN, nullptr, nullptr, false, problem );
	check ( tally, !first_scan ( s, from, q, tight, problem ) && problem.size ( ) > 0, L"unknown scan respects the memory budget" );

}

void gauge::test_pointers ( test_tally& tally ) {

	fake_memory memory;

	fake_add ( memory, 0x400000, 0x2000, true, true );
	fake_add ( memory, 0x10000000, 0x10000, true, false );

	module_span& game = memory.modules.emplace ( );

	game.name.set ( L"game.exe" );
	game.base = 0x400000;
	game.size = 0x2000;

	for ( fake_area& area : memory.areas ) {

		for ( int32_t i = 0; i < area.bytes.count ( ); i++ )
			area.bytes [ static_cast < size_t > ( i ) ] = 0;

	}

	uint64_t player = 0x10000100;
	uint64_t stats = 0x10002000;
	uint64_t target = stats + 0x4C;
	uint64_t decoy = 0x10006000;

	fake_put ( memory, 0x401000, &player, 8 );
	fake_put ( memory, player + 0x18, &stats, 8 );
	fake_put ( memory, 0x401100, &decoy, 8 );
	fake_put ( memory, decoy + 0x30, &stats, 8 );

	source from = fake_source ( memory, false );
	pointer_options options;
	pointer_scan found;
	base::writer problem;

	options.max_depth = 3;
	options.max_offset = 0x100;
	check ( tally, scan_pointers ( found, from, target, options, problem ), L"pointer scan runs" );

	bool expected = false;

	for ( const pointer_path& path : found.paths ) {

		base::writer line;

		describe_path ( found.modules, path, line );

		if ( base::same_text ( line.text ( ), L"game.exe+1000 -> 18 -> 4C" ) )
			expected = true;

	}

	check ( tally, expected && found.paths.count ( ) >= 2, L"pointer scan finds game.exe+1000 -> 18 -> 4C" );

	for ( uint64_t at = 0x10008000; at < 0x10010000; at += 0x40 ) {

		uint64_t noise = 0x10000000 + ( ( at * 7 ) & 0xFFF8 );

		fake_put ( memory, at, &noise, 8 );

	}

	source parallel = fake_source ( memory, true );
	pointer_options split = options;
	pointer_scan one;
	pointer_scan many;

	split.threads = 1;
	scan_pointers ( one, parallel, target, split, problem );
	split.threads = 4;
	scan_pointers ( many, parallel, target, split, problem );

	bool same = one.links == many.links && one.paths.count ( ) == many.paths.count ( ) && one.links > 500;

	for ( int32_t i = 0; same && i < one.paths.count ( ); i++ )
		same = one.paths [ static_cast < size_t > ( i ) ].offset == many.paths [ static_cast < size_t > ( i ) ].offset && one.paths [ static_cast < size_t > ( i ) ].depth == many.paths [ static_cast < size_t > ( i ) ].depth;

	check ( tally, same, L"pointer map on four threads matches one thread" );

	split.map_limit = 100;

	pointer_scan capped;

	scan_pointers ( capped, parallel, target, split, problem );
	check ( tally, capped.truncated && capped.links <= 100, L"pointer map stops at its limit" );

	uint64_t moved = 0x10003000;
	uint64_t elsewhere = 0x10004000;

	fake_put ( memory, player + 0x18, &moved, 8 );
	fake_put ( memory, decoy + 0x30, &elsewhere, 8 );
	check ( tally, rescan_pointers ( found, from, moved + 0x4C ) == 1, L"rescan keeps only the path that still lands" );

	uint64_t landed = 0;

	check ( tally, found.paths.count ( ) == 1 && resolve_path ( from, found.modules, found.paths [ 0 ], landed ) && landed == moved + 0x4C, L"resolve follows the chain" );

	pointer_path parsed;
	base::text module;

	check ( tally, parse_path ( L"game.exe+1000 -> 18 -> 4C", found.modules, parsed, module ) && parsed.module == 0 && parsed.depth == 2 && parsed.offsets [ 1 ] == 0x4C && base::same_text ( module.get ( ), L"game.exe" ), L"parse a path back" );

}

void gauge::test_watch ( test_tally& tally ) {

	fake_memory memory;

	fake_add ( memory, 0x400000, 0x1000, true, true );
	fake_add ( memory, 0x50000, 0x1000, true, false );

	module_span& game = memory.modules.emplace ( );

	game.name.set ( L"my game.exe" );
	game.base = 0x400000;
	game.size = 0x1000;

	uint64_t holder = 0x50100;
	int32_t health = 100;

	fake_put ( memory, 0x400200, &holder, 8 );
	fake_put ( memory, holder + 0x10, &health, 4 );

	source from = fake_source ( memory, false );
	watch_entry entry;
	base::writer problem;

	entry.description.set ( L"Player health %" );
	entry.pointer = true;
	entry.module.set ( L"my game.exe" );
	entry.path.offset = 0x200;
	entry.path.depth = 1;
	entry.path.offsets [ 0 ] = 0x10;
	entry.type = value_type::DWORD;

	base::writer shown;

	watch_text ( entry, from, memory.modules, shown );
	check ( tally, base::same_text ( shown.text ( ), L"100" ), L"pointer entry reads through the path" );
	check ( tally, watch_write ( entry, from, memory.modules, L"250", problem ), L"write a value" );
	check ( tally, watch_freeze ( entry, from, memory.modules, true ) && entry.frozen_length == 4, L"freeze captures the value" );

	int32_t hit = 1;

	fake_put ( memory, holder + 0x10, &hit, 4 );
	base::list < watch_entry > entries;

	check ( tally, freeze_tick ( entries, from, memory.modules ) == 0, L"empty list writes nothing" );
	entries.push ( entry );
	check ( tally, freeze_tick ( entries, from, memory.modules ) == 1, L"freeze writes the value back" );

	int32_t now = 0;

	fake_read ( &memory, holder + 0x10, &now, 4 );
	check ( tally, now == 250, L"frozen value restored" );
	check ( tally, freeze_tick ( entries, from, memory.modules ) == 0, L"freeze skips a value that already matches" );

	base::writer line;

	watch_line ( entry, line );

	watch_entry back;

	check ( tally, watch_parse ( 0, line.text ( ), back ) && back.pointer && back.frozen && back.frozen_length == 4 && back.path.depth == 1 && back.path.offsets [ 0 ] == 0x10 && back.path.offset == 0x200, L"pointer entry line round trip" );
	check ( tally, base::same_text ( back.module.get ( ), L"my game.exe" ) && base::same_text ( back.description.get ( ), L"Player health %" ), L"module and description survive spaces" );

	watch_entry plain;

	plain.address = 0x50020;
	plain.type = value_type::ASCII;
	plain.length = 5;
	line.clear ( );
	watch_line ( plain, line );
	check ( tally, watch_parse ( 0x50020, line.text ( ), back ) && !back.pointer && back.type == value_type::ASCII && back.length == 5 && back.description.empty ( ), L"plain text entry round trip" );

	base::writer where;

	watch_where ( entry, memory.modules, where );
	check ( tally, base::same_text ( where.text ( ), L"my game.exe+200 -> 10" ), L"pointer entry shows its path" );

}

void gauge::put_word ( fake_memory& memory, uint64_t address, uint64_t value, int32_t size ) {

	uint8_t bytes [ 8 ] = { };

	for ( int32_t i = 0; i < size; i++ )
		bytes [ i ] = static_cast < uint8_t > ( value >> ( i * 8 ) );

	fake_put ( memory, address, bytes, static_cast < size_t > ( size ) );

}

void gauge::test_objects ( test_tally& tally ) {

	fake_memory memory;
	const uint64_t image = 0x140000000ull;

	fake_add ( memory, image, 0x10000, false, true );
	fake_add ( memory, 0x20000000, 0x1000, true, false );

	put_word ( memory, 0x20000000, image + 0x3010, 8 );
	put_word ( memory, image + 0x3008, image + 0x4000, 8 );
	put_word ( memory, image + 0x3010, image + 0x1000, 8 );
	put_word ( memory, image + 0x4000, 1, 4 );
	put_word ( memory, image + 0x4004, 0x10, 4 );
	put_word ( memory, image + 0x400C, 0x5000, 4 );
	put_word ( memory, image + 0x4010, 0x4100, 4 );
	put_word ( memory, image + 0x4014, 0x4000, 4 );
	put_word ( memory, image + 0x4108, 2, 4 );
	put_word ( memory, image + 0x410C, 0x4200, 4 );
	put_word ( memory, image + 0x4200, 0x4300, 4 );
	put_word ( memory, image + 0x4204, 0x4320, 4 );
	put_word ( memory, image + 0x4300, 0x5000, 4 );
	put_word ( memory, image + 0x4320, 0x5100, 4 );
	fake_put ( memory, image + 0x5010, ".?AVDog@zoo@@", 14 );
	fake_put ( memory, image + 0x5110, ".?AVAnimal@zoo@@", 17 );

	source from = fake_source ( memory, false );
	object_type found;

	check ( tally, identify_object ( from, 0x20000000, found ) && base::same_text ( found.name.get ( ), L"zoo::Dog" ) && !found.itanium && found.offset == 0x10 && found.locator == image + 0x4000, L"msvc object named from its locator" );
	check ( tally, found.bases.count ( ) == 1 && base::same_text ( found.bases [ 0 ].get ( ), L"zoo::Animal" ), L"msvc bases from the hierarchy" );

	put_word ( memory, 0x20000100, image + 0x6010, 8 );
	put_word ( memory, image + 0x6000, 0, 8 );
	put_word ( memory, image + 0x6008, image + 0x7000, 8 );
	put_word ( memory, image + 0x6010, image + 0x1000, 8 );
	put_word ( memory, image + 0x7008, image + 0x7100, 8 );
	put_word ( memory, image + 0x7010, image + 0x7200, 8 );
	fake_put ( memory, image + 0x7100, "N3zoo3DogE", 11 );
	put_word ( memory, image + 0x7208, image + 0x7300, 8 );
	fake_put ( memory, image + 0x7300, "N3zoo6AnimalE", 14 );

	check ( tally, identify_object ( from, 0x20000100, found ) && found.itanium && base::same_text ( found.name.get ( ), L"zoo::Dog" ) && found.bases.count ( ) == 1 && base::same_text ( found.bases [ 0 ].get ( ), L"zoo::Animal" ), L"itanium object and its base" );

	put_word ( memory, 0x20000200, 0x1234, 8 );
	put_word ( memory, 0x20000300, image + 0x8010, 8 );
	put_word ( memory, image + 0x8010, image + 0x1000, 8 );

	check ( tally, !identify_object ( from, 0x20000200, found ) && !identify_object ( from, 0x20000300, found ) && !identify_object ( from, 0x30000000, found ), L"plain data is not an object" );

}

void gauge::test_anchors ( test_tally& tally ) {

	anchor_set set;

	set.count = 2;
	set.items [ 0 ].length = 9;
	set.items [ 1 ].length = 6;

	for ( int32_t a = 0; a < 2; a++ ) {

		for ( int32_t i = 0; i < set.items [ a ].length; i++ ) {

			set.items [ a ].bytes [ i ] = static_cast < uint8_t > ( 0x40 + a * 16 + i );
			set.items [ a ].fixed [ i ] = i == 3 || i == 4 ? 0 : 1;

		}

	}

	set.items [ 0 ].slot_count = 2;
	set.items [ 0 ].slots [ 0 ] = anchor_slot { slot_kind::RIP, 3, 4, 7, 0, -1 };
	set.items [ 0 ].slots [ 1 ] = anchor_slot { slot_kind::DISPLACEMENT, 8, 1, 9, 0, 0 };
	set.items [ 1 ].slot_count = 1;
	set.items [ 1 ].slots [ 0 ] = anchor_slot { slot_kind::DISPLACEMENT, 4, 4, 6, 0, 1 };

	base::writer text;
	anchor_set back;

	format_anchors ( set, text );

	bool parsed = parse_anchors ( text.text ( ), back );
	base::writer again;

	format_anchors ( back, again );
	check ( tally, parsed && back.count == 2 && base::same_text ( text.text ( ), again.text ( ) ), L"anchors survive their saved text" );
	check ( tally, back.items [ 0 ].slots [ 0 ].role == -1 && back.items [ 0 ].slots [ 1 ].role == 0 && back.items [ 1 ].slots [ 0 ].role == 1 && back.items [ 0 ].slots [ 0 ].type == slot_kind::RIP, L"anchor slots keep their role and kind" );
	check ( tally, back.items [ 0 ].fixed [ 3 ] == 0 && back.items [ 0 ].fixed [ 0 ] == 1 && back.items [ 1 ].bytes [ 5 ] == 0x55, L"anchor bytes and wildcards are kept" );

	anchor_set bad;

	check ( tally, !parse_anchors ( L"9,ZZ", bad ) && !parse_anchors ( L"", bad ), L"bad anchor text is refused" );

	analysis::pattern find;

	anchor_pattern ( set.items [ 0 ], find );
	check ( tally, find.bytes.count ( ) == 9 && find.mask.count ( ) == 9, L"anchor makes a pattern" );

	gauge_entry_anchor_line ( tally, text.text ( ) );

}

void gauge::gauge_entry_anchor_line ( test_tally& tally, const wchar_t* anchors ) {

	watch_entry entry;

	watch_parse ( 0, L"dword 4 1 - game.exe 7DD10,8 @anchors=9,404142434445464748,111001111 health points", entry );
	check ( tally, entry.pointer && entry.path.offset == 0x7DD10 && entry.path.offsets [ 0 ] == 8 && !entry.anchors.empty ( ) && base::same_text ( entry.description.get ( ), L"health points" ), L"a watch line with anchors keeps its description" );

	base::writer line;

	watch_line ( entry, line );
	check ( tally, base::compare_folded ( line.text ( ), L"dword 4 1 - game.exe 7DD10,8 @anchors=9,404142434445464748,111001111 health points" ) == 0, L"a watch line with anchors is written back the same" );

	watch_entry plain;

	watch_parse ( 0, L"dword 4 1 - game.exe 7DD10,8 health points", plain );
	check ( tally, plain.anchors.empty ( ) && base::same_text ( plain.description.get ( ), L"health points" ), L"an old watch line still reads" );

}

int32_t gauge::self_test ( wchar_t* report, int32_t room ) {

	test_tally tally;

	test_anchors ( tally );
	test_objects ( tally );

	test_values ( tally );
	test_scans ( tally );
	test_sequences ( tally );
	test_unknown ( tally );
	test_pointers ( tally );
	test_watch ( tally );

	base::writer line;

	line.add ( tally.notes.text ( ) ).add ( L"gauge: " ).number ( tally.passed ).add ( L" passed, " ).number ( tally.failed ).add ( L" failed" );
	base::copy_text ( line.text ( ), report, room );

	return tally.failed;

}

#endif