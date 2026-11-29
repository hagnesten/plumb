#include "loader/idb/tests/tests.h"
#include "loader/idb/btree/btree.h"
#include "loader/idb/database/database.h"
#include "loader/idb/header/header.h"
#include "loader/idb/packed/packed.h"
#include "loader/idb/types/types.h"
#include "base/inflate/inflate.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const uint8_t loader::idb::sample_function_type [ 8 ] = { 0x0C, 0x71, 0x07, 0x03, 0x07, 0x0A, 0x32, 0x00 };

const uint8_t loader::idb::sample_function_fields [ 12 ] = { 0x06, 'c', 'o', 'u', 'n', 't', 0x05, 't', 'e', 'x', 't', 0x00 };

const uint8_t loader::idb::sample_cdecl_type [ 10 ] = { 0x0C, 0x31, 0x0A, 0x3D, 0x05, 'F', 'I', 'L', 'E', 0x01 };

const uint8_t loader::idb::sample_ordinal_type [ 14 ] = { 0x0C, 0x70, 0x05, 0x03, 0x3D, 0x03, '#', 'G', 0x0A, 0x0D, 0x01, 0x02, 'T', 0x00 };

const uint8_t loader::idb::sample_pointer_type [ 10 ] = { 0x0A, 0x0C, 0x30, 0x01, 0x03, 0x07, 0x07, 0x1B, 0x09, 0x22 };

const uint8_t loader::idb::sample_packed [ 12 ] = { 0x05, 0x80, 0xD3, 0xC0, 0x40, 0x14, 0xC0, 0xFF, 0x40, 0x00, 0x10, 0x10 };

void loader::idb::test_log::put ( const wchar_t* text ) {

	for ( ; text && *text && length < room - 1; text++ )
		out [ length++ ] = *text;

	if ( room > 0 )
		out [ length < room ? length : room - 1 ] = 0;

}

void loader::idb::test_log::check ( bool good, const wchar_t* what ) {

	if ( good ) {

		passed++;

		return;

	}

	failures++;
	put ( L"FAIL idb: " );
	put ( what );
	put ( L"\n" );

}

void loader::idb::test_log::same ( const wchar_t* got, const wchar_t* want, const wchar_t* what ) {

	if ( base::same_text ( got ? got : L"", want ) ) {

		passed++;

		return;

	}

	failures++;
	put ( L"FAIL idb: " );
	put ( what );
	put ( L" got \"" );
	put ( got ? got : L"" );
	put ( L"\" want \"" );
	put ( want );
	put ( L"\"\n" );

}

void loader::idb::test_page::open ( uint32_t size, uint32_t first ) {

	bytes.resize ( size );

	for ( uint32_t i = 0; i < size; i++ )
		bytes [ i ] = 0;

	count = 0;
	top = size;

	for ( uint32_t i = 0; i < 4; i++ )
		bytes [ i ] = static_cast < uint8_t > ( first >> ( i * 8 ) );

}

uint32_t loader::idb::test_page::place ( const uint8_t* key, uint32_t key_size, const uint8_t* value, uint32_t value_size ) {

	uint32_t size = 4 + key_size + value_size;

	top -= size;

	uint8_t* at = bytes.data ( ) + top;

	at [ 0 ] = static_cast < uint8_t > ( key_size );
	at [ 1 ] = static_cast < uint8_t > ( key_size >> 8 );

	for ( uint32_t i = 0; i < key_size; i++ )
		at [ 2 + i ] = key [ i ];

	at [ 2 + key_size ] = static_cast < uint8_t > ( value_size );
	at [ 3 + key_size ] = static_cast < uint8_t > ( value_size >> 8 );

	for ( uint32_t i = 0; i < value_size; i++ )
		at [ 4 + key_size + i ] = value [ i ];

	return top;

}

void loader::idb::test_page::leaf ( uint32_t indent, const uint8_t* key, uint32_t key_size, const uint8_t* value, uint32_t value_size ) {

	uint32_t offset = place ( key + indent, key_size - indent, value, value_size );
	uint8_t* entry = bytes.data ( ) + 6 + count * 6;

	entry [ 0 ] = static_cast < uint8_t > ( indent );
	entry [ 1 ] = static_cast < uint8_t > ( indent >> 8 );
	entry [ 4 ] = static_cast < uint8_t > ( offset );
	entry [ 5 ] = static_cast < uint8_t > ( offset >> 8 );
	count++;
	bytes [ 4 ] = static_cast < uint8_t > ( count );
	bytes [ 5 ] = static_cast < uint8_t > ( count >> 8 );

}

void loader::idb::test_page::index ( uint32_t child, const uint8_t* key, uint32_t key_size, const uint8_t* value, uint32_t value_size ) {

	uint32_t offset = place ( key, key_size, value, value_size );
	uint8_t* entry = bytes.data ( ) + 6 + count * 6;

	for ( uint32_t i = 0; i < 4; i++ )
		entry [ i ] = static_cast < uint8_t > ( child >> ( i * 8 ) );

	entry [ 4 ] = static_cast < uint8_t > ( offset );
	entry [ 5 ] = static_cast < uint8_t > ( offset >> 8 );
	count++;
	bytes [ 4 ] = static_cast < uint8_t > ( count );
	bytes [ 5 ] = static_cast < uint8_t > ( count >> 8 );

}

loader::idb::test_key& loader::idb::test_key::text ( const char* value ) {

	for ( ; *value && size < 64; value++ )
		bytes [ size++ ] = static_cast < uint8_t > ( *value );

	return *this;

}

loader::idb::test_key& loader::idb::test_key::u8 ( uint32_t value ) {

	if ( size < 64 )
		bytes [ size++ ] = static_cast < uint8_t > ( value );

	return *this;

}

loader::idb::test_key& loader::idb::test_key::be32 ( uint32_t value ) {

	for ( int32_t i = 3; i >= 0; i-- )
		u8 ( value >> ( i * 8 ) );

	return *this;

}

void loader::idb::put_le ( base::list < uint8_t >& out, uint64_t value, uint32_t width ) {

	for ( uint32_t i = 0; i < width; i++ )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

void loader::idb::build_tree ( base::list < uint8_t >& out, const base::list < test_key >& keys, const base::list < test_key >& values, uint32_t page_size ) {

	base::list < int32_t > order;

	for ( int32_t i = 0; i < keys.count ( ); i++ )
		order.push ( i );

	base::sort ( order.data ( ), order.count ( ), [ & keys ] ( int32_t a, int32_t b ) {

		const test_key& left = keys [ static_cast < size_t > ( a ) ];
		const test_key& right = keys [ static_cast < size_t > ( b ) ];

		return compare_keys ( left.bytes, left.size, right.bytes, right.size ) < 0;

	} );

	base::list < test_page > leaves;
	test_page root;
	int32_t at = 0;

	root.open ( page_size, 2 );

	while ( at < order.count ( ) ) {

		test_page& page = leaves.emplace ( );
		const test_key* previous = nullptr;

		page.open ( page_size, 0 );

		for ( int32_t k = 0; k < 3 && at < order.count ( ); k++, at++ ) {

			const test_key& key = keys [ static_cast < size_t > ( order [ static_cast < size_t > ( at ) ] ) ];
			const test_key& value = values [ static_cast < size_t > ( order [ static_cast < size_t > ( at ) ] ) ];
			uint32_t indent = 0;

			while ( previous && indent < previous->size && indent < key.size && previous->bytes [ indent ] == key.bytes [ indent ] )
				indent++;

			page.leaf ( indent, key.bytes, key.size, value.bytes, value.size );
			previous = &key;

		}

		if ( at < order.count ( ) ) {

			const test_key& key = keys [ static_cast < size_t > ( order [ static_cast < size_t > ( at ) ] ) ];
			const test_key& value = values [ static_cast < size_t > ( order [ static_cast < size_t > ( at ) ] ) ];

			root.index ( static_cast < uint32_t > ( 2 + leaves.count ( ) ), key.bytes, key.size, value.bytes, value.size );
			at++;

			if ( at >= order.count ( ) ) {

				test_page& empty = leaves.emplace ( );

				empty.open ( page_size, 0 );

			}

		}

	}

	out.clear ( );

	base::list < uint8_t > head;

	head.resize ( page_size );

	for ( uint32_t i = 0; i < page_size; i++ )
		head [ i ] = 0;

	uint32_t pages = static_cast < uint32_t > ( 2 + leaves.count ( ) );

	head [ 4 ] = static_cast < uint8_t > ( page_size );
	head [ 5 ] = static_cast < uint8_t > ( page_size >> 8 );
	head [ 6 ] = 1;
	head [ 10 ] = static_cast < uint8_t > ( keys.count ( ) );
	head [ 14 ] = static_cast < uint8_t > ( pages );

	for ( int32_t i = 0; i < 9; i++ )
		head [ static_cast < size_t > ( 19 + i ) ] = static_cast < uint8_t > ( tree_signature [ i ] );

	for ( uint8_t value : head )
		out.push ( value );

	for ( uint8_t value : root.bytes )
		out.push ( value );

	for ( const test_page& page : leaves ) {

		for ( uint8_t value : page.bytes )
			out.push ( value );

	}

}

void loader::idb::build_file ( base::list < uint8_t >& out, const base::list < uint8_t >& tree_bytes, bool compress ) {

	out.clear ( );

	for ( int32_t i = 0; i < 0x80; i++ )
		out.push ( 0 );

	out [ 0 ] = 'I';
	out [ 1 ] = 'D';
	out [ 2 ] = 'A';
	out [ 3 ] = '1';
	out [ 6 ] = 0x80;
	out [ 26 ] = 0xDD;
	out [ 27 ] = 0xCC;
	out [ 28 ] = 0xBB;
	out [ 29 ] = 0xAA;
	out [ 30 ] = 6;

	base::list < uint8_t > body;

	if ( compress ) {

		body.push ( 0x78 );
		body.push ( 0x01 );

		size_t at = 0;

		do {

			size_t chunk = tree_bytes.size ( ) - at;

			if ( chunk > 1000 )
				chunk = 1000;

			bool last = at + chunk >= tree_bytes.size ( );

			body.push ( last ? 1 : 0 );
			put_le ( body, chunk, 2 );
			put_le ( body, ~chunk & 0xFFFF, 2 );

			for ( size_t i = 0; i < chunk; i++ )
				body.push ( tree_bytes [ at + i ] );

			at += chunk;

		} while ( at < tree_bytes.size ( ) );

		uint32_t check = base::adler32 ( tree_bytes.data ( ), tree_bytes.size ( ) );

		for ( int32_t i = 3; i >= 0; i-- )
			body.push ( static_cast < uint8_t > ( check >> ( i * 8 ) ) );

	} else {

		for ( uint8_t value : tree_bytes )
			body.push ( value );

	}

	out.push ( compress ? 2 : 0 );
	put_le ( out, body.size ( ), 8 );

	for ( uint8_t value : body )
		out.push ( value );

}

void loader::idb::test_packed ( test_log& log ) {

	unpacker in;

	in.at = sample_packed;
	in.end = sample_packed + 12;

	uint32_t a = in.dd ( );
	uint32_t b = in.dd ( );
	uint32_t c = in.dd ( );
	uint32_t d = in.dd ( );

	log.check ( a == 5 && b == 0xD3 && c == 0x4014C0 && d == 0x40001010 && in.done ( ) && !in.failed, L"packed dd forms" );

	in.at = sample_packed + 7;
	in.end = sample_packed + 12;
	log.check ( in.ea ( true ) == 0x40001010ull && in.failed, L"packed ea runs out cleanly" );

	const uint8_t words [ 6 ] = { 0x7F, 0x81, 0x02, 0xFF, 0x54, 0x00 };

	in.at = words;
	in.end = words + 6;
	in.failed = false;
	a = in.dw ( );
	b = in.dw ( );
	c = in.dw ( );
	log.check ( a == 0x7F && b == 0x102 && c == 0x5400 && !in.failed, L"packed dw forms" );

}

void loader::idb::test_tree ( test_log& log ) {

	base::list < test_key > keys;
	base::list < test_key > values;
	const char* names [ 11 ] = { "Nalpha", "Nalphabet", "Nalpine", "Nbeta", "Nbetamax", "Ngamma", "Ndelta", "Nepsilon", "Nepsilons", "Nzeta", "Neta" };

	for ( int32_t i = 0; i < 11; i++ ) {

		keys.emplace ( ).text ( names [ i ] );
		values.emplace ( ).u8 ( static_cast < uint32_t > ( i ) ).u8 ( 0xAB );

	}

	base::list < uint8_t > image;
	tree index;
	base::writer problem;

	build_tree ( image, keys, values, 256 );

	bool read = read_tree ( image.data ( ), image.size ( ), index, problem );

	log.check ( read, L"b-tree reads" );
	log.check ( index.records.count ( ) == 11 && index.sorted && index.visited == 4, L"b-tree keeps every record in order" );

	bool all = read;

	for ( int32_t i = 0; i < 11 && all; i++ ) {

		test_key& key = keys [ static_cast < size_t > ( i ) ];
		int32_t found = find_record ( index, key.bytes, key.size );

		all = found >= 0 && index.records [ static_cast < size_t > ( found ) ].value_size == 2 && record_value ( index, found ) [ 0 ] == i;

	}

	log.check ( all, L"b-tree finds prefix-compressed keys" );

	test_key missing;

	missing.text ( "Nalph" );
	log.check ( find_record ( index, missing.bytes, missing.size ) < 0 && lower_bound ( index, missing.bytes, missing.size ) == 0, L"b-tree lower bound" );

	base::list < uint8_t > looped = image;

	looped [ 256 + 6 ] = 1;
	looped [ 256 + 7 ] = 0;
	looped [ 256 + 8 ] = 0;
	looped [ 256 + 9 ] = 0;

	tree broken;
	base::writer complaint;

	log.check ( !read_tree ( looped.data ( ), looped.size ( ), broken, complaint ) && complaint.size ( ) > 0, L"b-tree rejects a page cycle" );

}

void loader::idb::test_netnodes ( test_log& log, bool compress ) {

	base::list < test_key > keys;
	base::list < test_key > values;

	auto add = [ & ] ( const test_key& key, const test_key& value ) {

		keys.push ( key );
		values.push ( value );

	};

	uint32_t funcs = 0xFF000010u;
	uint32_t root = 0xFF000002u;
	uint32_t start = 0x401000u;

	add ( test_key ( ).text ( "N$ funcs" ), test_key ( ).u8 ( 0x10 ).u8 ( 0 ).u8 ( 0 ).u8 ( 0xFF ) );
	add ( test_key ( ).text ( "NRoot Node" ), test_key ( ).u8 ( 0x02 ).u8 ( 0 ).u8 ( 0 ).u8 ( 0xFF ) );
	add ( test_key ( ).text ( "Nmain" ), test_key ( ).be32 ( 0x00104000 ) );
	add ( test_key ( ).text ( "." ).be32 ( root ).text ( "V" ), test_key ( ).text ( "C:\\x\\sample.exe" ).u8 ( 0 ) );
	add ( test_key ( ).text ( "." ).be32 ( root ).text ( "A" ).be32 ( 0xFFFFFFF8u ), test_key ( ).u8 ( 0x34 ).u8 ( 0x12 ).u8 ( 0 ).u8 ( 0 ) );
	add ( test_key ( ).text ( "." ).be32 ( funcs ).text ( "S" ).be32 ( start ), test_key ( ).u8 ( 0xC0 ).u8 ( 0x40 ).u8 ( 0x10 ).u8 ( 0x00 ).u8 ( 0x20 ).u8 ( 0x00 ) );
	add ( test_key ( ).text ( "." ).be32 ( funcs ).text ( "S" ).be32 ( start + 0x40 ), test_key ( ).u8 ( 0xC0 ).u8 ( 0x40 ).u8 ( 0x10 ).u8 ( 0x40 ).u8 ( 0x08 ).u8 ( 0xFF ).u8 ( 0x80 ).u8 ( 0x00 ) );
	add ( test_key ( ).text ( "." ).be32 ( funcs ).text ( "C" ).be32 ( start ), test_key ( ).text ( "entry note" ).u8 ( 0 ) );
	add ( test_key ( ).text ( "." ).be32 ( start ).text ( "N" ), test_key ( ).text ( "main" ) );
	add ( test_key ( ).text ( "." ).be32 ( start ).text ( "S" ).be32 ( 0 ), test_key ( ).text ( "hello" ).u8 ( 0 ) );
	add ( test_key ( ).text ( "." ).be32 ( start + 4 ).text ( "S" ).be32 ( 1 ), test_key ( ).text ( "again" ).u8 ( 0 ) );

	test_key type;
	test_key fields;

	for ( uint8_t value : sample_function_type )
		type.u8 ( value );

	for ( uint8_t value : sample_function_fields )
		fields.u8 ( value );

	add ( test_key ( ).text ( "." ).be32 ( start ).text ( "S" ).be32 ( 0x3000 ), type );
	add ( test_key ( ).text ( "." ).be32 ( start ).text ( "S" ).be32 ( 0x3001 ), fields );

	base::list < uint8_t > image;
	base::list < uint8_t > file;
	database data;
	base::writer problem;

	build_tree ( image, keys, values, 256 );
	build_file ( file, image, compress );

	bool read = read_database ( file.data ( ), file.size ( ), data, problem );
	const wchar_t* label = compress ? L"compressed database reads" : L"plain database reads";

	log.check ( read && !data.wide && data.header.sections [ 0 ].method == ( compress ? 2 : 0 ), label );

	if ( !read )
		return;

	log.same ( data.input_path.get ( ), L"C:\\x\\sample.exe", L"root input path" );
	log.check ( data.input_size == 0x1234, L"root input size" );
	log.check ( data.functions.count ( ) == 1 && data.functions [ 0 ].start == start && data.functions [ 0 ].end == start + 0x20, L"function bounds and tail skip" );
	log.check ( data.names.count ( ) == 1 && data.names [ 0 ].address == start, L"address names" );
	log.same ( data.names.count ( ) ? data.names [ 0 ].text.get ( ) : L"", L"main", L"name text" );
	log.check ( data.comments.count ( ) == 2 && !data.comments [ 0 ].repeatable && data.comments [ 1 ].repeatable && data.comments [ 1 ].address == start + 4, L"regular and repeatable comments" );
	log.check ( data.function_comments.count ( ) == 1, L"function comment" );
	log.same ( data.prototypes.count ( ) ? data.prototypes [ 0 ].text.get ( ) : L"", L"int __fastcall main(int count, char *text)", L"prototype from netnode type" );

}

void loader::idb::test_types ( test_log& log ) {

	database data;
	base::writer out;

	data.wide = true;

	local_type& item = data.local_types.emplace ( );

	item.ordinal = 7;
	item.name.set ( L"DWORD" );

	type_text ( data, sample_function_type, 8, sample_function_fields, 12, L"f", out );
	log.same ( out.text ( ), L"int __fastcall f(int count, char *text)", L"fastcall with names" );
	out.clear ( );
	type_text ( data, sample_cdecl_type, 10, nullptr, 0, L"g", out );
	log.same ( out.text ( ), L"FILE *__cdecl g()", L"typedef pointer result" );
	out.clear ( );
	type_text ( data, sample_ordinal_type, 14, nullptr, 0, L"h", out );
	log.same ( out.text ( ), L"__int64 __fastcall h(DWORD, struct T *)", L"ordinal typedef and struct reference" );
	out.clear ( );
	type_text ( data, sample_pointer_type, 7, nullptr, 0, L"p", out );
	log.same ( out.text ( ), L"void (__cdecl *p)(int, int)", L"pointer to function" );
	out.clear ( );
	type_text ( data, sample_pointer_type + 7, 3, nullptr, 0, L"x", out );
	log.same ( out.text ( ), L"unsigned __int8 x[8]", L"array declarator" );
	out.clear ( );
	flag_type ( 0x20000400u, 12, out );
	log.same ( out.text ( ), L"int[3]", L"member type from flags" );

}

void loader::idb::test_damage ( test_log& log ) {

	base::list < test_key > keys;
	base::list < test_key > values;

	for ( uint32_t i = 0; i < 9; i++ ) {

		keys.emplace ( ).text ( "." ).be32 ( 0x401000 + i ).text ( "N" );
		values.emplace ( ).text ( "name" ).u8 ( '0' + i );

	}

	base::list < uint8_t > image;
	base::list < uint8_t > file;

	build_tree ( image, keys, values, 128 );
	build_file ( file, image, false );

	int32_t survived = 0;
	uint64_t seed = 0x9E3779B97F4A7C15ull;

	for ( size_t cut = 0; cut < file.size ( ); cut += 7 ) {

		database data;
		base::writer problem;

		read_database ( file.data ( ), cut, data, problem );
		survived++;

	}

	for ( int32_t round = 0; round < 200; round++ ) {

		base::list < uint8_t > bent = file;

		for ( int32_t k = 0; k < 4; k++ ) {

			seed = seed * 6364136223846793005ull + 1442695040888963407ull;
			bent [ static_cast < size_t > ( ( seed >> 33 ) % bent.size ( ) ) ] ^= static_cast < uint8_t > ( seed >> 13 );

		}

		database data;
		base::writer problem;

		read_database ( bent.data ( ), bent.size ( ), data, problem );
		survived++;

	}

	database data;
	base::writer problem;

	log.check ( read_database ( file.data ( ), file.size ( ), data, problem ) && data.names.count ( ) == 9 && survived > 200, L"damaged databases fail cleanly" );

}

int32_t loader::idb::self_test ( wchar_t* report, int32_t room ) {

	test_log log;

	log.out = report;
	log.room = room;

	if ( report && room > 0 )
		report [ 0 ] = 0;

	test_packed ( log );
	test_tree ( log );
	test_netnodes ( log, false );
	test_netnodes ( log, true );
	test_types ( log );
	test_damage ( log );

	base::writer line;

	line.add ( L"idb: " ).number ( log.passed ).add ( L" passed, " ).number ( log.failures ).add ( L" failed" );
	log.put ( line.text ( ) );

	return log.failures;

}
