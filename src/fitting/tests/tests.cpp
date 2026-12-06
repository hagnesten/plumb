#ifdef PLUMB_HARNESS

#include "fitting/tests/tests.h"
#include "fitting/model/model.h"
#include "fitting/values/values.h"
#include "fitting/address/address.h"
#include "fitting/guess/guess.h"
#include "fitting/export/export.h"
#include "fitting/snapshots/snapshots.h"
#include "base/strings/strings.h"

void fitting::expect ( gauge::test_tally& tally, bool ok, const wchar_t* what ) {

	if ( ok ) {

		tally.passed++;

		return;

	}

	tally.failed++;
	tally.notes.add ( L"fitting fail " ).add ( what ).add ( L"\n" );

}

void fitting::test_layout ( gauge::test_tally& tally ) {

	model m;
	int32_t player = add_class ( m, L"Player", L"", 32 );

	expect ( tally, m.classes [ 0 ].nodes.count ( ) == 4 && class_size ( m, player, 8 ) == 32, L"new class is hex64 rows" );

	retype ( m, player, 0, kind::FLOAT, 8 );
	expect ( tally, m.classes [ 0 ].nodes [ 1 ].type == kind::HEX32 && class_size ( m, player, 8 ) == 32, L"smaller type pads with hex" );

	retype ( m, player, 1, kind::INT32, 8 );
	retype ( m, player, 2, kind::VEC4, 8 );
	expect ( tally, class_size ( m, player, 8 ) == 32 && m.classes [ 0 ].nodes.count ( ) == 4 && m.classes [ 0 ].nodes [ 3 ].type == kind::HEX64, L"bigger type consumes the next rows" );
	expect ( tally, node_offset ( m, player, 3, 8 ) == 24 && node_at_offset ( m, player, 20, 8 ) == 2, L"offsets follow sizes" );

	retype ( m, player, 3, kind::VEC3, 8 );
	expect ( tally, class_size ( m, player, 8 ) == 36, L"a type past the end grows the class" );

	move_node ( m, player, 0, 2 );
	expect ( tally, m.classes [ 0 ].nodes [ 2 ].type == kind::FLOAT && m.classes [ 0 ].nodes [ 0 ].type == kind::INT32, L"move reorders rows" );

	int32_t before = m.classes.count ( );

	retype ( m, player, 3, kind::INSTANCE, 8 );
	expect ( tally, m.classes.count ( ) == before + 1 && m.classes [ 0 ].nodes [ 3 ].target == before && class_size ( m, before, 8 ) == 12, L"class field makes a new class the size of the field" );
	expect ( tally, class_size ( m, player, 8 ) == 36, L"nested class counts its own size" );

	add_bytes ( m, before, -1, 16 );
	expect ( tally, class_size ( m, player, 8 ) == 52, L"growing the nested class grows the owner" );

	remove_class ( m, before );
	expect ( tally, m.classes [ 0 ].nodes [ 3 ].target == -1 && m.classes [ 0 ].nodes [ 3 ].type == kind::HEX64, L"removing a class unhooks its users" );

	remove_nodes ( m, player, 0, 2 );
	expect ( tally, m.classes [ 0 ].nodes [ 0 ].type == kind::FLOAT, L"remove rows" );

	node array;

	array.type = kind::ARRAY;
	array.element = kind::DOUBLE;
	array.length = 5;
	expect ( tally, node_size ( m, array, 8 ) == 40, L"array size" );

	m.classes [ 0 ].nodes [ 0 ].target = 0;
	m.classes [ 0 ].nodes [ 0 ].type = kind::INSTANCE;
	expect ( tally, class_size ( m, 0, 8 ) >= 0, L"a class holding itself does not recurse forever" );

}

void fitting::test_values ( gauge::test_tally& tally ) {

	node item;
	base::writer out;
	uint8_t bytes [ 64 ] = { };
	float vec [ 3 ] = { 1.5f, -2.0f, 0.25f };

	item.type = kind::VEC3;
	__builtin_memcpy ( bytes, vec, 12 );
	format_value ( item, bytes, 12, 8, out );
	expect ( tally, base::same_text ( out.text ( ), L"(1.5, -2.0, 0.25)" ), L"vector text" );

	uint8_t encoded [ 64 ];
	int32_t length = 0;

	expect ( tally, encode_value ( item, L"3, 4.5, -1", 8, encoded, 64, length ) && length == 12, L"vector edit" );

	float back [ 3 ];

	__builtin_memcpy ( back, encoded, 12 );
	expect ( tally, back [ 0 ] == 3.0f && back [ 1 ] == 4.5f && back [ 2 ] == -1.0f, L"vector edit values" );

	item.type = kind::INT16;
	expect ( tally, encode_value ( item, L"-3", 8, encoded, 64, length ) && length == 2 && encoded [ 0 ] == 0xFD, L"int16 edit" );

	item.type = kind::HEX32;
	expect ( tally, encode_value ( item, L"DEADBEEF", 8, encoded, 64, length ) && encoded [ 0 ] == 0xEF && encoded [ 3 ] == 0xDE, L"hex edit" );

	item.type = kind::TEXT;
	item.length = 8;
	expect ( tally, encode_value ( item, L"abc", 8, encoded, 64, length ) && length == 4 && encoded [ 3 ] == 0, L"text edit ends with a zero" );

	out.clear ( );
	item.type = kind::MAT3;

	float matrix [ 9 ] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 };

	__builtin_memcpy ( bytes, matrix, 36 );
	format_value ( item, bytes, 36, 8, out );
	expect ( tally, base::same_text ( out.text ( ), L"(1.0, 0.0, 0.0; 0.0, 1.0, 0.0; 0.0, 0.0, 1.0)" ), L"matrix text" );

	out.clear ( );
	item.type = kind::BOOL;
	bytes [ 0 ] = 1;
	format_value ( item, bytes, 1, 8, out );
	expect ( tally, base::same_text ( out.text ( ), L"true" ), L"bool text" );

}

void fitting::test_address ( gauge::test_tally& tally ) {

	gauge::fake_memory memory;

	gauge::fake_add ( memory, 0x400000, 0x1000, true, true );
	gauge::fake_add ( memory, 0x900000, 0x1000, true, false );

	gauge::module_span& game = memory.modules.emplace ( );

	game.name.set ( L"game.exe" );
	game.base = 0x400000;
	game.size = 0x1000;

	uint64_t holder = 0x900100;
	uint64_t inner = 0x900800;

	gauge::fake_put ( memory, 0x400010, &holder, 8 );
	gauge::fake_put ( memory, holder + 0x18, &inner, 8 );

	gauge::source from = gauge::fake_source ( memory, false );
	uint64_t value = 0;

	expect ( tally, evaluate_address ( L"900010", from, memory.modules, value ) && value == 0x900010, L"plain hex address" );
	expect ( tally, evaluate_address ( L"game.exe+10", from, memory.modules, value ) && value == 0x400010, L"module plus offset" );
	expect ( tally, evaluate_address ( L"[game.exe+10]", from, memory.modules, value ) && value == holder, L"read through brackets" );
	expect ( tally, evaluate_address ( L"[[game.exe+10]+18]+4", from, memory.modules, value ) && value == inner + 4, L"nested pointer chain" );
	expect ( tally, evaluate_address ( L"\"game.exe\" + 0x20 - 8", from, memory.modules, value ) && value == 0x400018, L"quoted module and subtraction" );
	expect ( tally, !evaluate_address ( L"other.dll+10", from, memory.modules, value ), L"unknown module fails" );
	expect ( tally, !evaluate_address ( L"[123]", from, memory.modules, value ), L"unreadable pointer fails" );

}

void fitting::test_guess ( gauge::test_tally& tally ) {

	gauge::fake_memory memory;

	gauge::fake_add ( memory, 0x400000, 0x1000, false, true );
	gauge::fake_add ( memory, 0x900000, 0x2000, true, false );

	for ( gauge::fake_area& area : memory.areas ) {

		for ( int32_t i = 0; i < area.bytes.count ( ); i++ )
			area.bytes [ static_cast < size_t > ( i ) ] = 0;

	}

	memory.areas [ 0 ].bytes [ 0 ] = 0xC3;
	memory.areas [ 0 ].executable = true;

	uint64_t base = 0x900000;
	uint64_t table = 0x900800;
	uint64_t code [ 3 ] = { 0x400000, 0x400010, 0x400020 };
	int32_t level = 7;
	float speed = 2.5f;
	double health = 100.0;
	uint64_t name_pointer = 0x900900;
	float position [ 2 ] = { 12.5f, -3.0f };

	gauge::fake_put ( memory, table, code, sizeof ( code ) );
	gauge::fake_put ( memory, base, &table, 8 );
	gauge::fake_put ( memory, base + 8, &level, 4 );
	gauge::fake_put ( memory, base + 12, &speed, 4 );
	gauge::fake_put ( memory, base + 16, &health, 8 );
	gauge::fake_put ( memory, base + 24, "Hero One", 8 );
	gauge::fake_put ( memory, base + 32, &name_pointer, 8 );
	gauge::fake_put ( memory, name_pointer, "Sword of Dawn", 14 );
	gauge::fake_put ( memory, base + 40, position, 8 );

	uint64_t elsewhere = 0x901000;

	gauge::fake_put ( memory, base + 48, &elsewhere, 8 );

	model m;
	int32_t index = add_class ( m, L"Hero", L"900000", 64 );
	gauge::source from = gauge::fake_source ( memory, false );
	guess_context context;

	prepare_guess ( context, from );

	int32_t changed = guess_class ( m, index, context, base );
	const base::list < node >& nodes = m.classes [ 0 ].nodes;

	expect ( tally, changed >= 8, L"guess changes most rows" );
	expect ( tally, nodes [ 0 ].type == kind::VTABLE && nodes [ 0 ].length == 3, L"guess finds the vtable and its size" );
	expect ( tally, nodes [ 1 ].type == kind::INT32 && nodes [ 2 ].type == kind::FLOAT, L"guess splits int and float" );
	expect ( tally, nodes [ 3 ].type == kind::DOUBLE, L"guess finds a double" );
	expect ( tally, nodes [ 4 ].type == kind::TEXT, L"guess finds inline text" );
	expect ( tally, nodes [ 5 ].type == kind::TEXT_POINTER, L"guess finds a string pointer" );
	expect ( tally, nodes [ 6 ].type == kind::FLOAT && nodes [ 7 ].type == kind::FLOAT, L"guess finds a float pair" );
	expect ( tally, nodes [ 8 ].type == kind::POINTER, L"guess finds a data pointer" );
	expect ( tally, nodes [ 9 ].type == kind::HEX64 && class_size ( m, index, 8 ) == 64, L"zero stays hex and size holds" );

}

void fitting::test_export ( gauge::test_tally& tally ) {

	model m;
	int32_t stats = add_class ( m, L"Stats", L"", 16 );
	int32_t player = add_class ( m, L"Player", L"", 48 );

	retype ( m, stats, 0, kind::INT32, 8 );
	retype ( m, stats, 1, kind::FLOAT, 8 );
	m.classes [ static_cast < size_t > ( stats ) ].nodes [ 0 ].name.set ( L"level" );
	retype ( m, player, 0, kind::VTABLE, 8 );
	m.classes [ static_cast < size_t > ( player ) ].nodes [ 0 ].length = 2;
	retype ( m, player, 1, kind::INSTANCE, 8 );
	m.classes [ static_cast < size_t > ( player ) ].nodes [ 1 ].target = stats;
	retype ( m, player, 2, kind::HEX64, 8 );

	int32_t pointer_at = node_at_offset ( m, player, 24, 8 );

	retype ( m, player, pointer_at, kind::POINTER, 8 );
	m.classes [ static_cast < size_t > ( player ) ].nodes [ static_cast < size_t > ( pointer_at ) ].target = stats;
	m.classes [ static_cast < size_t > ( player ) ].nodes [ static_cast < size_t > ( pointer_at ) ].name.set ( L"backup" );

	base::list < wchar_t > text;
	vtable_names names;

	header_text ( m, 8, names, text );
	text.push ( 0 );

	auto contains = [ & ] ( const wchar_t* needle ) {

		int32_t n = base::text_length ( needle );

		for ( int32_t i = 0; i + n <= text.count ( ); i++ ) {

			int32_t k = 0;

			while ( k < n && text [ static_cast < size_t > ( i + k ) ] == needle [ k ] )
				k++;

			if ( k == n )
				return i;

		}

		return -1;

	};

	expect ( tally, contains ( L"struct Player_vtable" ) >= 0 && contains ( L"void* virtual_1;" ) >= 0, L"header has the vtable struct" );
	expect ( tally, contains ( L"\tint32_t level;" ) >= 0 && contains ( L"\tfloat field_0004;" ) >= 0, L"header has typed fields" );
	expect ( tally, contains ( L"\tStats field_0008;" ) >= 0 && contains ( L"\tStats* backup;" ) >= 0, L"header has nested and pointer classes" );
	expect ( tally, contains ( L"struct Stats\n{" ) >= 0 && contains ( L"struct Stats\n{" ) < contains ( L"struct Player\n{" ), L"nested class comes first" );
	expect ( tally, contains ( L"static_assert(sizeof(Player) == 0x30" ) >= 0, L"header checks the size" );
	expect ( tally, contains ( L"uint8_t pad_0018[0];" ) < 0, L"no empty padding" );

	base::list < field_out > fields;

	decompiler_fields ( m, player, 8, fields );
	expect ( tally, fields.count ( ) >= 3 && base::same_text ( fields [ 1 ].type.get ( ), L"Stats" ) && fields [ 1 ].offset == 8 && fields [ 1 ].size == 16, L"decompiler fields keep nested classes" );

	bool backup = false;

	for ( const field_out& item : fields )
		backup = backup || ( base::same_text ( item.name.get ( ), L"backup" ) && base::same_text ( item.type.get ( ), L"Stats *" ) && item.offset == 24 );

	expect ( tally, backup, L"decompiler fields keep pointer types" );

}

void fitting::test_lines ( gauge::test_tally& tally ) {

	model m;
	int32_t index = add_class ( m, L"Inventory", L"[game.exe+10] + 8", 16 );

	retype ( m, index, 0, kind::WTEXT, 8 );
	m.classes [ 0 ].nodes [ 0 ].name.set ( L"item name" );
	m.classes [ 0 ].nodes [ 0 ].comment.set ( L"shown in the shop" );
	m.classes [ 0 ].nodes [ 0 ].open = true;

	base::writer head;

	class_line ( m, 0, head );

	model back;

	expect ( tally, parse_class ( back, 0, head.text ( ) ) && base::same_text ( back.classes [ 0 ].address.get ( ), L"[game.exe+10] + 8" ) && base::same_text ( back.classes [ 0 ].name.get ( ), L"Inventory" ), L"class line round trip" );

	for ( const node& item : m.classes [ 0 ].nodes ) {

		base::writer line;

		node_line ( item, line );
		parse_node ( back, 0, line.text ( ) );

	}

	const node& first = back.classes [ 0 ].nodes [ 0 ];

	expect ( tally, back.classes [ 0 ].nodes.count ( ) == m.classes [ 0 ].nodes.count ( ) && first.type == kind::WTEXT && first.length == m.classes [ 0 ].nodes [ 0 ].length && first.open, L"node line round trip" );
	expect ( tally, base::same_text ( first.name.get ( ), L"item name" ) && base::same_text ( first.comment.get ( ), L"shown in the shop" ), L"node names and comments survive" );

}

void fitting::test_snapshots ( gauge::test_tally& tally ) {

	gauge::fake_memory memory;
	gauge::fake_add ( memory, 0x200000, 0x1000, true, false );

	for ( gauge::fake_area& area : memory.areas ) {

		for ( int32_t i = 0; i < area.bytes.count ( ); i++ )
			area.bytes [ static_cast < size_t > ( i ) ] = 0;

	}

	gauge::source from = gauge::fake_source ( memory, false );
	snapshot_timeline line;
	int32_t health [ 3 ] = { 100, 97, 94 };
	int32_t gold [ 3 ] = { 250, 255, 260 };
	float position [ 3 ] = { 1.5f, 2.0f, 2.5f };
	uint64_t pointer [ 3 ] = { 0x1A2B3C4D50ull, 0x1A2B3C4DA0ull, 0x1A2B3C4E00ull };
	uint32_t flags [ 3 ] = { 0x1100, 0x1110, 0x1100 };
	uint32_t state [ 3 ] = { 0, 1, 0 };
	uint32_t constant = 0xDEADBEEF;

	for ( int32_t step = 0; step < 3; step++ ) {

		gauge::fake_put ( memory, 0x200000, &constant, 4 );
		gauge::fake_put ( memory, 0x200008, &health [ step ], 4 );
		gauge::fake_put ( memory, 0x20000C, &gold [ step ], 4 );
		gauge::fake_put ( memory, 0x200010, &position [ step ], 4 );
		gauge::fake_put ( memory, 0x200018, &pointer [ step ], 8 );
		gauge::fake_put ( memory, 0x200020, &flags [ step ], 4 );
		gauge::fake_put ( memory, 0x200024, &state [ step ], 4 );

		expect ( tally, take_snapshot ( line, from, 0x200000, 64, 0, L"step", static_cast < double > ( step ) ), L"snapshot is taken" );

	}

	base::list < field_change > changes;

	diff_timeline ( line, 0, 2, changes );
	expect ( tally, changes.count ( ) == 6, L"six fields changed and the constant did not" );

	auto find = [ & ] ( int32_t offset ) -> const field_change* {

		for ( const field_change& item : changes ) {

			if ( item.offset == offset )
				return &item;

		}

		return nullptr;

	};

	const field_change* count_down = find ( 0x8 );
	const field_change* count_up = find ( 0xC );
	const field_change* floating = find ( 0x10 );
	const field_change* address = find ( 0x18 );
	const field_change* bits = find ( 0x20 );
	const field_change* toggled = find ( 0x24 );

	expect ( tally, count_down && count_down->type == kind::INT32 && count_down->steps == 2 && count_down->downs == 2 && count_down->ups == 0, L"a value falling by 3 reads as a count down" );
	expect ( tally, count_up && count_up->type == kind::INT32 && count_up->ups == 2 && count_up->downs == 0, L"a value rising by 5 reads as a count up" );
	expect ( tally, floating && floating->type == kind::FLOAT && floating->ups == 2, L"a position that grows is a float" );
	expect ( tally, address && address->type == kind::POINTER && address->size == 8 && !find ( 0x1C ), L"a moving address is one 8 byte pointer" );
	expect ( tally, bits && bits->type == kind::HEX32, L"single bit flips read as flags" );
	expect ( tally, toggled && toggled->type == kind::INT32 && toggled->ups == 1 && toggled->downs == 1, L"a value that goes up and down is a plain int" );

	base::writer before;
	base::writer after;
	base::writer delta;

	if ( count_down )
		describe_change ( *count_down, before, after, delta );

	expect ( tally, base::same_text ( before.text ( ), L"100" ) && base::same_text ( after.text ( ), L"94" ) && base::same_text ( delta.text ( ), L"\x2212" L"6" ), L"change text shows old, new and delta" );

	diff_timeline ( line, 1, 2, changes );
	expect ( tally, changes.count ( ) == 6 && find ( 0x8 ) && find ( 0x8 )->steps == 1, L"a later pair only sees one step" );

	diff_timeline ( line, 2, 1, changes );
	expect ( tally, changes.empty ( ), L"a backwards pair is empty" );

	diff_timeline ( line, 0, 2, changes );

	model m;
	int32_t owner = add_class ( m, L"player", L"0x200000", 64 );

	expect ( tally, apply_changes ( m, owner, changes, 8 ), L"changes apply to a class" );

	int32_t node_index = node_at_offset ( m, owner, 0x10, 8 );

	expect ( tally, node_index >= 0 && m.classes [ static_cast < size_t > ( owner ) ].nodes [ static_cast < size_t > ( node_index ) ].type == kind::FLOAT && m.classes [ static_cast < size_t > ( owner ) ].nodes [ static_cast < size_t > ( node_index ) ].name.get ( ) [ 0 ] == L'f', L"applied field is a named float" );

}

int32_t fitting::self_test ( wchar_t* report, int32_t room ) {

	gauge::test_tally tally;

	test_snapshots ( tally );
	test_layout ( tally );
	fitting::test_values ( tally );
	test_address ( tally );
	test_guess ( tally );
	test_export ( tally );
	test_lines ( tally );

	base::writer line;

	line.add ( tally.notes.text ( ) ).add ( L"fitting: " ).number ( tally.passed ).add ( L" passed, " ).number ( tally.failed ).add ( L" failed" );
	base::copy_text ( line.text ( ), report, room );

	return tally.failed;

}

#endif