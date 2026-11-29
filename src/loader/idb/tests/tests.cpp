#include "loader/idb/tests/tests.h"
#include "loader/idb/btree/btree.h"
#include "loader/idb/database/database.h"
#include "loader/idb/header/header.h"
#include "loader/idb/packed/packed.h"
#include "loader/idb/types/types.h"
#include "decompiler/prototypes/prototypes.h"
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

	for ( uint32_t i = 0; i < ( narrow ? 2u : 4u ); i++ )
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
	uint32_t step = narrow ? 4u : 6u;
	uint8_t* entry = bytes.data ( ) + step + count * step;
	uint32_t counter = narrow ? 2u : 4u;

	entry [ 0 ] = static_cast < uint8_t > ( indent );

	if ( !narrow )
		entry [ 1 ] = static_cast < uint8_t > ( indent >> 8 );

	entry [ step - 2 ] = static_cast < uint8_t > ( offset );
	entry [ step - 1 ] = static_cast < uint8_t > ( offset >> 8 );
	count++;
	bytes [ counter ] = static_cast < uint8_t > ( count );
	bytes [ counter + 1 ] = static_cast < uint8_t > ( count >> 8 );

}

void loader::idb::test_page::index ( uint32_t child, const uint8_t* key, uint32_t key_size, const uint8_t* value, uint32_t value_size ) {

	uint32_t offset = place ( key, key_size, value, value_size );
	uint32_t step = narrow ? 4u : 6u;
	uint8_t* entry = bytes.data ( ) + step + count * step;
	uint32_t counter = narrow ? 2u : 4u;

	for ( uint32_t i = 0; i < step - 2; i++ )
		entry [ i ] = static_cast < uint8_t > ( child >> ( i * 8 ) );

	entry [ step - 2 ] = static_cast < uint8_t > ( offset );
	entry [ step - 1 ] = static_cast < uint8_t > ( offset >> 8 );
	count++;
	bytes [ counter ] = static_cast < uint8_t > ( count );
	bytes [ counter + 1 ] = static_cast < uint8_t > ( count >> 8 );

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

	build_tree ( out, keys, values, page_size, 20 );

}

void loader::idb::build_tree ( base::list < uint8_t >& out, const base::list < test_key >& keys, const base::list < test_key >& values, uint32_t page_size, uint32_t format ) {

	base::list < int32_t > order;
	bool narrow = format == 15;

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

	root.narrow = narrow;
	root.open ( page_size, 2 );

	while ( at < order.count ( ) ) {

		test_page& page = leaves.emplace ( );
		const test_key* previous = nullptr;

		page.narrow = narrow;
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

				empty.narrow = narrow;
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

	if ( format == 20 ) {

		head [ 4 ] = static_cast < uint8_t > ( page_size );
		head [ 5 ] = static_cast < uint8_t > ( page_size >> 8 );
		head [ 6 ] = 1;
		head [ 10 ] = static_cast < uint8_t > ( keys.count ( ) );
		head [ 14 ] = static_cast < uint8_t > ( pages );

		for ( int32_t i = 0; i < 9; i++ )
			head [ static_cast < size_t > ( 19 + i ) ] = static_cast < uint8_t > ( tree_signature [ i ] );

	} else {

		const char* signature = format == 15 ? early_signature : middle_signature;

		head [ 2 ] = static_cast < uint8_t > ( page_size );
		head [ 3 ] = static_cast < uint8_t > ( page_size >> 8 );
		head [ 4 ] = 1;
		head [ 6 ] = static_cast < uint8_t > ( keys.count ( ) );
		head [ 10 ] = static_cast < uint8_t > ( pages );

		for ( int32_t i = 0; i < 25; i++ )
			head [ static_cast < size_t > ( 13 + i ) ] = static_cast < uint8_t > ( signature [ i ] );

	}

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

const uint8_t loader::idb::usercall_types [ 9 ] [ 40 ] = {
	{ 0x0C, 0xF3, 0x07, 0x01, 0x04, 0x07, 0x02, 0x07, 0x03, 0x07, 0x80, 0x00 },
	{ 0x0C, 0xF3, 0x05, 0x81, 0x03, 0x04, 0x32, 0x12, 0x03, 0x07, 0x07, 0x08, 0x00 },
	{ 0x0C, 0xAF, 0x80, 0x88, 0x40, 0xF3, 0x07, 0x01, 0x04, 0x07, 0xFF, 0x21, 0x44, 0x40, 0x07, 0x01, 0x07, 0x80, 0x00 },
	{ 0x0C, 0xE3, 0x01, 0x04, 0x07, 0x04, 0x07, 0x80, 0x07, 0x80, 0x00 },
	{ 0x0C, 0xD3, 0x07, 0x01, 0x03, 0x07, 0x02, 0x07, 0x80, 0x00 },
	{ 0x0C, 0xF0, 0x05, 0x01, 0x06, 0x07, 0x02, 0x0A, 0x01, 0x03, 0x3D, 0x07, 's', 'i', 'z', 'e', '_', 't', 0x09, 0x3D, 0x07, 's', 'i', 'z', 'e', '_', 't', 0x80, 0x07, 0x80, 0x00 },
	{ 0x0C, 0xF3, 0x07, 0x07, 0x04, 0x09, 0x42, 0x07, 0x04, 0x19, 0x41, 0x00 },
	{ 0x0C, 0xF3, 0x07, 0x06, 0x06, 0x07, 0x05, 0x07, 0x06, 0x32, 0x15, 0x32, 0x16, 0x32, 0x17, 0x00 },
	{ 0x0C, 0xAF, 0x80, 0x88, 0x40, 0xF3, 0x07, 0x01, 0x04, 0x07, 0xFF, 0x21, 0x48, 0x40, 0x07, 0xFF, 0x21, 0x84, 0x40, 0x40, 0x07, 0xFF, 0x21, 0x4C, 0x40, 0x00 }
};

const uint32_t loader::idb::usercall_sizes [ 9 ] = { 12, 13, 19, 11, 10, 31, 12, 16, 26 };

const uint8_t loader::idb::usercall_fields [ 9 ] [ 16 ] = {
	{ 0x02, 'a', 0x02, 'b', 0x02, 'c', 0x00 },
	{ 0x02, 'x', 0x02, 'y', 0x02, 'z', 0x00 },
	{ 0x02, 'a', 0x02, 'b', 0x02, 'c', 0x00 },
	{ 0x02, 'a', 0x02, 'b', 0x02, 'c', 0x00 },
	{ 0x02, 'a', 0x02, 'b', 0x00 },
	{ 0x01, 0x05, 'B', 'u', 'f', '1', 0x05, 'S', 'i', 'z', 'e', 0x00 },
	{ 0x02, 'a', 0x02, 'b', 0x02, 'd', 0x00 },
	{ 0x02, 'a', 0x02, 'b', 0x02, 'c', 0x02, 'd', 0x02, 'e', 0x00 },
	{ 0x02, 'a', 0x02, 'b', 0x02, 'c', 0x00 }
};

const uint32_t loader::idb::usercall_field_sizes [ 9 ] = { 7, 7, 7, 7, 5, 12, 7, 11, 7 };

const bool loader::idb::usercall_wide [ 9 ] = { false, false, false, false, false, true, false, false, false };

const wchar_t* const loader::idb::usercall_texts [ 9 ] = {
	L"int __usercall f@<eax>(int a@<ecx>, int b@<edx>, int c)",
	L"__int64 __usercall f@<edx:eax>(char x@<cl>, __int16 y@<si>, int z@<edi>)",
	L"int __usercall f@<eax>(int a@<^4.4>, int b@<eax>, int c@<^0.4>)",
	L"void __userpurge f(int a@<ebx>, int b, int c)",
	L"int __usercall f@<eax>(int a@<ecx>, int b, ...)",
	L"__int64 __usercall f@<rax>(int@<ecx>, void *Buf1@<rdx>, size_t Size@<r8>, size_t, int)",
	L"int __usercall f@<esi>(float a@<xmm1>, int b@<ebx>, double d@<xmm0>)",
	L"int __usercall f@<ebp>(int a@<esp>, int b@<ebp>, char c@<ah>, char d@<ch>, char e@<dh>)",
	L"int __usercall f@<eax>(int a@<^8.4>, int b@<^256.4>, int c@<^12.4>)"
};

void loader::idb::test_usercall ( test_log& log ) {

	for ( int32_t i = 0; i < 9; i++ ) {

		database data;
		base::writer out;

		data.wide = usercall_wide [ i ];

		bool made = type_text ( data, usercall_types [ i ], usercall_sizes [ i ], usercall_fields [ i ], usercall_field_sizes [ i ], L"f", out );

		log.check ( made, L"usercall type renders" );
		log.same ( out.text ( ), usercall_texts [ i ], L"usercall prototype text" );

	}

	database data;
	base::writer out;
	const uint8_t broken [ 6 ] = { 0x0C, 0xF3, 0x07, 0xFF, 0x05, 0x00 };

	log.check ( !type_text ( data, broken, 6, nullptr, 0, L"f", out ), L"unknown argument location kinds are refused" );

}

void loader::idb::test_prototypes ( test_log& log ) {

	decompiler::c_prototype* shape = new decompiler::c_prototype ( );
	decompiler::c_prototype* plain = new decompiler::c_prototype ( );
	base::writer problem;

	bool read = decompiler::parse_prototype ( L"__int64 __usercall sub_140007004@<rax>(int@<ecx>, void *Buf1@<rdx>, size_t Size@<r8>, size_t, int)", true, *shape, problem );

	log.check ( read && shape->located && shape->count == 5 && !shape->purges, L"usercall prototype parses" );
	log.same ( shape->name, L"sub_140007004", L"usercall name drops the location" );
	log.check ( shape->result_place.family == 0 && shape->result_place.size == 8, L"usercall result register" );
	log.check ( shape->places [ 0 ].family == 1 && shape->places [ 0 ].size == 4 && shape->places [ 1 ].family == 2 && shape->places [ 2 ].family == 8 && shape->places [ 2 ].size == 8, L"usercall argument registers" );
	log.check ( !shape->places [ 3 ].given && decompiler::stack_place ( *shape, 3, true ) == 0x20 && decompiler::stack_place ( *shape, 4, true ) == 0x28, L"usercall natural stack slots on x64" );
	log.same ( shape->types [ 1 ], L"void *", L"usercall argument type" );
	log.same ( shape->names [ 2 ], L"Size", L"usercall argument name" );
	log.same ( shape->places [ 2 ].text, L"r8", L"usercall location text" );

	read = decompiler::parse_prototype ( L"int __usercall sub_4067D5@<eax>(void *@<ecx>, size_t Size@<edx>, void *Src, size_t)", false, *shape, problem );
	log.check ( read && shape->count == 4 && shape->places [ 0 ].family == 1 && shape->places [ 1 ].family == 2 && decompiler::stack_place ( *shape, 2, false ) == 0 && decompiler::stack_place ( *shape, 3, false ) == 4, L"usercall on x86 with stack arguments" );

	read = decompiler::parse_prototype ( L"__int64 __usercall f@<edx:eax>(char x@<cl>, __int16 y@<si>, int a@<^8.4>, float b@<xmm1>, int c@<r10d>)", true, *shape, problem );
	log.check ( read && shape->result_place.family == 0 && shape->result_place.high == 2 && shape->places [ 0 ].family == 1 && shape->places [ 0 ].size == 1 && shape->places [ 1 ].family == 6 && shape->places [ 1 ].size == 2 && shape->places [ 2 ].stack == 8 && shape->places [ 2 ].size == 4 && shape->places [ 3 ].family == 17 && shape->places [ 4 ].family == 10 && shape->places [ 4 ].size == 4, L"register pairs, sub-registers, stack offsets and vectors" );

	read = decompiler::parse_prototype ( L"void __userpurge f(int a@<ebx>, int b, int c)", false, *shape, problem );
	log.check ( read && shape->purges && shape->result_type.empty && shape->places [ 0 ].family == 3 && decompiler::stack_place ( *shape, 2, false ) == 4, L"userpurge prototype" );

	read = decompiler::parse_prototype ( L"int __usercall f@<eax>(int a@<ecx>, int b, ...)", false, *shape, problem );
	log.check ( read && shape->variadic && shape->count == 2, L"variadic usercall" );

	log.check ( !decompiler::parse_prototype ( L"int __usercall f@<eax(int a)", false, *shape, problem ), L"unclosed location is refused" );

	read = decompiler::parse_prototype ( L"int __fastcall f(int count, char *text)", true, *shape, problem );

	bool same = read && decompiler::parse_plain ( L"int __fastcall f(int count, char *text)", true, *plain, problem );

	same = same && !shape->located && shape->count == plain->count && base::same_text ( shape->name, plain->name ) && base::same_text ( shape->types [ 1 ], plain->types [ 1 ] ) && base::same_text ( shape->names [ 0 ], plain->names [ 0 ] ) && shape->params [ 1 ].size == plain->params [ 1 ].size;
	log.check ( same, L"prototypes without locations parse exactly as before" );

	delete shape;
	delete plain;

}

void loader::idb::sample_keys ( base::list < test_key >& keys, base::list < test_key >& values ) {

	keys.emplace ( ).text ( "NRoot Node" );
	values.emplace ( ).u8 ( 0x02 ).u8 ( 0 ).u8 ( 0 ).u8 ( 0xFF );
	keys.emplace ( ).text ( "." ).be32 ( 0xFF000002u ).text ( "V" );
	values.emplace ( ).text ( "C:\\old\\app.exe" ).u8 ( 0 );

	for ( uint32_t i = 0; i < 7; i++ ) {

		keys.emplace ( ).text ( "." ).be32 ( 0x401000 + i * 16 ).text ( "N" );
		values.emplace ( ).text ( "old_name" ).u8 ( '0' + i );

	}

}

void loader::idb::build_layout_file ( base::list < uint8_t >& out, const base::list < uint8_t >& tree_bytes, header_layout layout, char magic, uint16_t version, bool checksum ) {

	out.clear ( );

	for ( int32_t i = 0; i < 0x80; i++ )
		out.push ( 0 );

	out [ 0 ] = 'I';
	out [ 1 ] = 'D';
	out [ 2 ] = 'A';
	out [ 3 ] = static_cast < uint8_t > ( magic );

	if ( layout == header_layout::CURRENT ) {

		out [ 6 ] = 0x80;
		out [ 26 ] = 0xDD;
		out [ 27 ] = 0xCC;
		out [ 28 ] = 0xBB;
		out [ 29 ] = 0xAA;
		out [ 30 ] = static_cast < uint8_t > ( version );
		out.push ( 0 );
		put_le ( out, tree_bytes.size ( ), 8 );

	} else {

		out [ 6 ] = 0x80;

		if ( layout == header_layout::EARLY ) {

			out [ 26 ] = 0xDD;
			out [ 27 ] = 0xCC;
			out [ 28 ] = 0xBB;
			out [ 29 ] = 0xAA;
			out [ 30 ] = static_cast < uint8_t > ( version );

		}

		out.push ( 0 );
		put_le ( out, tree_bytes.size ( ), 4 );

	}

	for ( uint8_t value : tree_bytes )
		out.push ( value );

	if ( checksum ) {

		uint32_t check = base::crc32 ( tree_bytes.data ( ), tree_bytes.size ( ) );
		uint32_t slot = layout == header_layout::CURRENT ? 56 : 36;

		for ( uint32_t i = 0; i < 4; i++ )
			out [ slot + i ] = static_cast < uint8_t > ( check >> ( i * 8 ) );

	}

}

void loader::idb::test_layouts ( test_log& log ) {

	base::list < test_key > keys;
	base::list < test_key > values;

	sample_keys ( keys, values );

	const header_layout layouts [ 3 ] = { header_layout::UNSIGNED, header_layout::EARLY, header_layout::CURRENT };
	const uint32_t formats [ 3 ] = { 15, 16, 20 };
	const char magics [ 3 ] = { '0', '1', '2' };
	const uint16_t versions [ 3 ] = { 0, 4, 6 };
	int32_t good = 0;
	int32_t tried = 0;

	for ( int32_t l = 0; l < 3; l++ ) {

		for ( int32_t f = 0; f < 3; f++ ) {

			for ( int32_t m = 0; m < 2; m++ ) {

				base::list < uint8_t > image;
				base::list < uint8_t > file;
				database data;
				base::writer problem;

				build_tree ( image, keys, values, 256, formats [ f ] );
				build_layout_file ( file, image, layouts [ l ], magics [ m ], versions [ l ], l != 0 );
				tried++;

				bool read = read_database ( file.data ( ), file.size ( ), data, problem );
				bool names = read && data.names.count ( ) == 7 && base::same_text ( data.names [ 6 ].text.get ( ), L"old_name6" ) && base::same_text ( data.input_path.get ( ), L"C:\\old\\app.exe" );
				bool shape = read && data.header.layout == layouts [ l ] && data.index.format == formats [ f ] && data.header.magic [ 3 ] == magics [ m ] && ( l == 0 || ( data.header.sections [ 0 ].checked && data.header.sections [ 0 ].matches ) );

				good += names && shape ? 1 : 0;

			}

		}

	}

	log.check ( good == tried, L"unsigned, early and current headers with B-tree v1.5, v1.6 and v2 and IDA0/IDA1 magic" );

	base::list < uint8_t > image;
	base::list < uint8_t > file;
	database data;
	base::writer problem;

	build_tree ( image, keys, values, 256, 15 );
	build_layout_file ( file, image, header_layout::UNSIGNED, '1', 0, false );
	log.check ( is_database ( file.data ( ), file.size ( ) ) && unsigned_header ( file.data ( ), file.size ( ) ), L"unsigned header is recognized" );

	file [ 0x80 + 5 + 13 + 9 ] = '9';
	log.check ( !read_database ( file.data ( ), file.size ( ), data, problem ) && problem.size ( ) > 0, L"unknown B-tree version is refused" );

}

void loader::idb::test_checksums ( test_log& log ) {

	base::list < test_key > keys;
	base::list < test_key > values;

	sample_keys ( keys, values );

	base::list < uint8_t > image;
	base::list < uint8_t > file;
	database data;
	base::writer problem;

	build_tree ( image, keys, values, 256 );
	build_layout_file ( file, image, header_layout::CURRENT, '1', 6, true );

	bool read = read_database ( file.data ( ), file.size ( ), data, problem );
	bool quiet = true;

	for ( const base::text& note : data.notes )
		quiet = quiet && !base::contains_folded ( note.get ( ), L"CRC-32" );

	log.check ( read && data.header.sections [ 0 ].checked && data.header.sections [ 0 ].matches && quiet, L"section CRC-32 verifies" );

	file [ 56 ] ^= 0x5A;
	read = read_database ( file.data ( ), file.size ( ), data, problem );

	bool warned = false;

	for ( const base::text& note : data.notes )
		warned = warned || base::contains_folded ( note.get ( ), L"CRC-32" );

	log.check ( read && data.header.sections [ 0 ].checked && !data.header.sections [ 0 ].matches && warned, L"section CRC-32 mismatch is a warning, not a failure" );

	const uint8_t sample [ 9 ] = { '1', '2', '3', '4', '5', '6', '7', '8', '9' };

	log.check ( base::crc32 ( sample, 9 ) == 0xCBF43926u, L"CRC-32 check value" );

}

void loader::idb::test_extras ( test_log& log ) {

	base::list < test_key > keys;
	base::list < test_key > values;
	uint32_t funcs = 0xFF000010u;
	uint32_t start = 0x401000u;

	keys.emplace ( ).text ( "N$ funcs" );
	values.emplace ( ).u8 ( 0x10 ).u8 ( 0 ).u8 ( 0 ).u8 ( 0xFF );
	keys.emplace ( ).text ( "." ).be32 ( funcs ).text ( "S" ).be32 ( start );
	values.emplace ( ).u8 ( 0xC0 ).u8 ( 0x40 ).u8 ( 0x10 ).u8 ( 0x00 ).u8 ( 0x20 ).u8 ( 0x00 );
	keys.emplace ( ).text ( "." ).be32 ( funcs ).text ( "S" ).be32 ( start + 0x66 );
	values.emplace ( ).u8 ( 0xC0 ).u8 ( 0x40 ).u8 ( 0x10 ).u8 ( 0x66 ).u8 ( 0x06 ).u8 ( 0xFF ).u8 ( 0x80 ).u8 ( 0x00 ).u8 ( 0x42 ).u8 ( 0x00 );
	keys.emplace ( ).text ( "." ).be32 ( start ).text ( "S" ).be32 ( 0 );
	values.emplace ( ).text ( "user note" ).u8 ( 0 );
	keys.emplace ( ).text ( "." ).be32 ( start + 4 ).text ( "S" ).be32 ( 0 );
	values.emplace ( ).text ( "hWnd" ).u8 ( 0 );
	keys.emplace ( ).text ( "." ).be32 ( start + 4 ).text ( "A" ).be32 ( 8 );
	values.emplace ( ).u8 ( 0x00 ).u8 ( 0x80 ).u8 ( 0x00 ).u8 ( 0x00 );
	keys.emplace ( ).text ( "." ).be32 ( start + 8 ).text ( "S" ).be32 ( 1000 );
	values.emplace ( ).text ( "anterior one" ).u8 ( 0 );
	keys.emplace ( ).text ( "." ).be32 ( start + 8 ).text ( "S" ).be32 ( 1001 );
	values.emplace ( ).u8 ( 0 );
	keys.emplace ( ).text ( "." ).be32 ( start + 8 ).text ( "S" ).be32 ( 2000 );
	values.emplace ( ).text ( "posterior one" ).u8 ( 0 );

	base::list < uint8_t > image;
	base::list < uint8_t > file;
	database data;
	base::writer problem;

	build_tree ( image, keys, values, 256 );
	build_file ( file, image, false );

	bool read = read_database ( file.data ( ), file.size ( ), data, problem );

	log.check ( read && data.functions.count ( ) == 1 && data.tails.count ( ) == 1 && data.tails [ 0 ].start == start + 0x66 && data.tails [ 0 ].end == start + 0x6C && data.tails [ 0 ].owner == start + 0x24, L"function tail with its owner" );
	log.check ( read && data.comments.count ( ) == 2 && !data.comments [ 0 ].automatic && data.comments [ 1 ].automatic, L"type comments flagged automatic by AFL_TILCMT" );
	log.check ( read && data.extra.count ( ) == 3 && !data.extra [ 0 ].posterior && data.extra [ 0 ].line == 0 && data.extra [ 1 ].line == 1 && data.extra [ 1 ].text.empty ( ) && data.extra [ 2 ].posterior, L"anterior and posterior extra lines" );
	log.same ( read && data.extra.count ( ) ? data.extra [ 0 ].text.get ( ) : L"", L"anterior one", L"extra line text" );

}

void loader::idb::test_member_types ( test_log& log ) {

	base::writer out;
	const uint32_t flags [ 9 ] = { 0x00000400u, 0x10000400u, 0x20000400u, 0x30000400u, 0x40000400u, 0x70000400u, 0x80000400u, 0x90000400u, 0x10000400u };
	const uint64_t sizes [ 9 ] = { 3, 2, 4, 8, 10, 16, 4, 8, 8 };
	const wchar_t* const wanted [ 9 ] = { L"char[3]", L"__int16", L"int", L"__int64", L"_TBYTE", L"__int128", L"float", L"double", L"__int16[4]" };

	for ( int32_t i = 0; i < 9; i++ ) {

		out.clear ( );
		flag_type ( flags [ i ], sizes [ i ], out );
		log.same ( out.text ( ), wanted [ i ], L"member type from flags" );

	}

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
	test_usercall ( log );
	test_prototypes ( log );
	test_layouts ( log );
	test_checksums ( log );
	test_extras ( log );
	test_member_types ( log );

	base::writer line;

	line.add ( L"idb: " ).number ( log.passed ).add ( L" passed, " ).number ( log.failures ).add ( L" failed" );
	log.put ( line.text ( ) );

	return log.failures;

}
