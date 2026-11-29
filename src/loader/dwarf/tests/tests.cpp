#include "loader/dwarf/tests/tests.h"
#include "loader/dwarf/parse/parse.h"
#include "base/inflate/inflate.h"
#include "loader/dwarf/constants/constants.h"
#include "base/strings/strings.h"

const uint8_t loader::dwarf::stored_stream [ 36 ] = {
	0x78, 0x01, 0x01, 0x19, 0x00, 0xE6, 0xFF, 0x73, 0x74, 0x6F, 0x72, 0x65, 0x64, 0x20, 0x62, 0x6C, 0x6F, 0x63, 0x6B, 0x2C,
	0x20, 0x70, 0x6C, 0x61, 0x69, 0x6E, 0x20, 0x62, 0x79, 0x74, 0x65, 0x73, 0x7A, 0xB7, 0x09, 0x64,
};

const uint8_t loader::dwarf::fixed_stream [ 27 ] = {
	0x78, 0xDA, 0x4B, 0x4C, 0x4A, 0x4E, 0x84, 0x21, 0x85, 0xB4, 0xCC, 0x8A, 0xD4, 0x14, 0x85, 0x8C, 0xD2, 0xB4, 0xB4, 0xDC,
	0xC4, 0x3C, 0x00, 0x83, 0x59, 0x09, 0xCE,
};

const uint8_t loader::dwarf::dynamic_stream [ 219 ] = {
	0x78, 0xDA, 0xB5, 0x8C, 0xE9, 0x5A, 0xC2, 0x30, 0x14, 0x44, 0x5F, 0xE5, 0xBA, 0x8B, 0x22, 0xA2, 0xE0, 0xBE, 0x82, 0x88,
	0xB8, 0x2B, 0x56, 0x71, 0xC7, 0xA4, 0x4D, 0xC3, 0x85, 0x34, 0xB7, 0x24, 0x69, 0x59, 0x5C, 0x9E, 0x5D, 0x3E, 0x7D, 0x06,
	0x7E, 0xCE, 0x9C, 0x39, 0xE3, 0xB5, 0x04, 0x74, 0x13, 0xF4, 0x3B, 0xC0, 0x0D, 0xF5, 0x34, 0x84, 0xD4, 0x87, 0x76, 0x12,
	0xC5, 0x16, 0x28, 0x15, 0x06, 0xDC, 0x08, 0x2B, 0x36, 0x1C, 0x40, 0x40, 0x32, 0x07, 0xDE, 0xD8, 0xC6, 0x95, 0x46, 0xA9,
	0x5E, 0x85, 0x40, 0xF0, 0x44, 0x4A, 0xD4, 0x12, 0x50, 0x87, 0x64, 0x22, 0xE6, 0x90, 0x34, 0x08, 0xED, 0x0C, 0x0A, 0x9B,
	0x05, 0xC6, 0xB9, 0x11, 0x29, 0xFE, 0xB5, 0xA3, 0xA8, 0x50, 0x0B, 0x88, 0x0D, 0x49, 0xC3, 0x22, 0x0B, 0x4C, 0x07, 0xA0,
	0xC8, 0xFF, 0x57, 0x14, 0x5A, 0x67, 0xC7, 0xF5, 0x0A, 0x13, 0x93, 0x53, 0xD3, 0x33, 0xB3, 0x73, 0xF3, 0x99, 0x85, 0xC5,
	0xEC, 0x52, 0x6E, 0x39, 0xBF, 0xB2, 0x5A, 0x28, 0xAE, 0xAD, 0x6F, 0x6C, 0x6E, 0x6D, 0xEF, 0xEC, 0xEE, 0xED, 0x1F, 0x1C,
	0x96, 0xCA, 0x47, 0x95, 0xE3, 0xEA, 0x49, 0xED, 0xF4, 0xEC, 0xFC, 0xE2, 0xF2, 0xEA, 0xFA, 0xE6, 0xB6, 0x7E, 0xE7, 0xDD,
	0x3F, 0x34, 0x1E, 0x9F, 0x9E, 0x5F, 0x5E, 0xDF, 0xDE, 0x9B, 0x1F, 0x8C, 0xFB, 0x81, 0x08, 0x65, 0x0B, 0xDB, 0x1D, 0x15,
	0x69, 0x8A, 0xBB, 0xC6, 0xBA, 0x24, 0xED, 0xF5, 0x07, 0xC3, 0xCF, 0xAF, 0xEF, 0x9F, 0x5F, 0xEB, 0xCE, 0x8D, 0x41,
};

const uint8_t loader::dwarf::dwarf4_abbrev [ 80 ] = {
	0x01, 0x11, 0x01, 0x03, 0x08, 0x13, 0x0B, 0x11, 0x01, 0x12, 0x06, 0x10, 0x17, 0x00, 0x00,
	0x02, 0x24, 0x00, 0x03, 0x08, 0x0B, 0x0B, 0x3E, 0x0B, 0x00, 0x00,
	0x03, 0x2E, 0x01, 0x03, 0x0E, 0x11, 0x01, 0x12, 0x06, 0x49, 0x13, 0x3F, 0x19, 0x00, 0x00,
	0x04, 0x05, 0x00, 0x03, 0x08, 0x49, 0x13, 0x02, 0x18, 0x00, 0x00,
	0x05, 0x0F, 0x00, 0x49, 0x13, 0x00, 0x00,
	0x06, 0x13, 0x01, 0x03, 0x08, 0x0B, 0x0B, 0x00, 0x00,
	0x07, 0x0D, 0x00, 0x03, 0x08, 0x49, 0x13, 0x38, 0x0B, 0x00, 0x00,
	0x00,
};

const uint8_t loader::dwarf::dwarf4_info [ 100 ] = {
	0x60, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08,
	0x01, 0x74, 0x2E, 0x63, 0x00, 0x0C, 0x00, 0x10, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x02, 0x69, 0x6E, 0x74, 0x00, 0x04, 0x05,
	0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x5E, 0x00, 0x00, 0x00,
	0x04, 0x61, 0x00, 0x21, 0x00, 0x00, 0x00, 0x02, 0x91, 0x7C,
	0x00,
	0x06, 0x70, 0x74, 0x00, 0x08,
	0x07, 0x78, 0x00, 0x21, 0x00, 0x00, 0x00, 0x00,
	0x07, 0x79, 0x00, 0x21, 0x00, 0x00, 0x00, 0x04,
	0x00,
	0x05, 0x48, 0x00, 0x00, 0x00,
	0x00,
};

const uint8_t loader::dwarf::dwarf4_str [ 4 ] = { 0x61, 0x64, 0x64, 0x00 };

const uint8_t loader::dwarf::dwarf4_line [ 60 ] = {
	0x38, 0x00, 0x00, 0x00, 0x04, 0x00, 0x20, 0x00, 0x00, 0x00,
	0x01, 0x01, 0x01, 0xFB, 0x0E, 0x0D,
	0x00, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x01,
	0x2F, 0x73, 0x72, 0x63, 0x00, 0x00,
	0x74, 0x2E, 0x63, 0x00, 0x01, 0x00, 0x00, 0x00,
	0x00, 0x09, 0x02, 0x00, 0x10, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x13,
	0x4B,
	0x02, 0x0C,
	0x00, 0x01, 0x01,
};

void loader::dwarf::dynamic_text ( base::list < uint8_t >& out ) {

	const char* first = "The quick brown fox jumps over the lazy dog. ";
	const char* second = "DWARF debugging information entries, abbreviations, line programs and location lists. ";

	for ( int32_t i = 0; i < 3; i++ ) {

		for ( const char* at = first; *at; at++ )
			out.push ( static_cast < uint8_t > ( *at ) );

	}

	for ( int32_t i = 0; i < 2; i++ ) {

		for ( const char* at = second; *at; at++ )
			out.push ( static_cast < uint8_t > ( *at ) );

	}

	for ( int32_t c = 32; c < 127; c++ )
		out.push ( static_cast < uint8_t > ( c ) );

}

bool loader::dwarf::tests_same_bytes ( const base::list < uint8_t >& a, const uint8_t* b, size_t size ) {

	if ( a.size ( ) != size )
		return false;

	for ( size_t i = 0; i < size; i++ ) {

		if ( a [ i ] != b [ i ] )
			return false;

	}

	return true;

}

void loader::dwarf::set_input ( loader::dwarf::input& item, const wchar_t* name, const uint8_t* data, uint64_t size ) {

	item.name = name;
	item.data = data;
	item.size = size;
	item.compressed = false;

}

void loader::dwarf::set_input ( loader::dwarf::input& item, const wchar_t* name, const loader::dwarf::byte_builder& data ) {

	set_input ( item, name, data.bytes.data ( ), data.bytes.size ( ) );

}

uint64_t loader::dwarf::tests_next_random ( uint64_t& seed ) {

	seed = seed * 6364136223846793005ull + 1442695040888963407ull;

	return seed >> 33;

}

void loader::dwarf::test_report::put ( const wchar_t* text ) {

	for ( ; out && text && *text && length < room - 1; text++ )
		out [ length++ ] = *text;

	if ( out && room > 0 )
		out [ length < room ? length : room - 1 ] = 0;

}

void loader::dwarf::test_report::number ( int64_t value ) {

	wchar_t digits [ 24 ];
	int32_t count = 0;
	bool negative = value < 0;
	uint64_t magnitude = negative ? static_cast < uint64_t > ( -( value + 1 ) ) + 1 : static_cast < uint64_t > ( value );

	do {

		digits [ count++ ] = static_cast < wchar_t > ( L'0' + magnitude % 10 );
		magnitude /= 10;

	} while ( magnitude );

	if ( negative )
		digits [ count++ ] = L'-';

	wchar_t text [ 26 ];
	int32_t n = 0;

	while ( count )
		text [ n++ ] = digits [ --count ];

	text [ n ] = 0;
	put ( text );

}

void loader::dwarf::test_report::check ( bool good, const wchar_t* what ) {

	if ( good ) {

		passed++;

		return;

	}

	failures++;
	put ( L"dwarf fail: " );
	put ( what );
	put ( L"\n" );

}

void loader::dwarf::test_report::same ( const wchar_t* got, const wchar_t* want, const wchar_t* what ) {

	if ( base::same_text ( got ? got : L"", want ) ) {

		passed++;

		return;

	}

	failures++;
	put ( L"dwarf fail: " );
	put ( what );
	put ( L": got \"" );
	put ( got ? got : L"" );
	put ( L"\" want \"" );
	put ( want );
	put ( L"\"\n" );

}

void loader::dwarf::byte_builder::sized ( uint64_t value, uint32_t width ) {

	for ( uint32_t i = 0; i < width; i++ )
		bytes.push ( static_cast < uint8_t > ( value >> ( big ? ( width - 1 - i ) * 8 : i * 8 ) ) );

}

void loader::dwarf::byte_builder::u8 ( uint64_t value ) {

	sized ( value, 1 );

}

void loader::dwarf::byte_builder::u16 ( uint64_t value ) {

	sized ( value, 2 );

}

void loader::dwarf::byte_builder::u32 ( uint64_t value ) {

	sized ( value, 4 );

}

void loader::dwarf::byte_builder::u64 ( uint64_t value ) {

	sized ( value, 8 );

}

void loader::dwarf::byte_builder::offset ( uint64_t value ) {

	sized ( value, wide ? 8 : 4 );

}

void loader::dwarf::byte_builder::uleb ( uint64_t value ) {

	do {

		uint8_t byte = static_cast < uint8_t > ( value & 0x7F );

		value >>= 7;
		bytes.push ( static_cast < uint8_t > ( value ? byte | 0x80 : byte ) );

	} while ( value );

}

void loader::dwarf::byte_builder::sleb ( int64_t value ) {

	while ( true ) {

		uint8_t byte = static_cast < uint8_t > ( value & 0x7F );

		value >>= 7;

		bool done = ( value == 0 && !( byte & 0x40 ) ) || ( value == -1 && ( byte & 0x40 ) );

		bytes.push ( static_cast < uint8_t > ( done ? byte : byte | 0x80 ) );

		if ( done )
			return;

	}

}

void loader::dwarf::byte_builder::text ( const char* value ) {

	for ( ; *value; value++ )
		bytes.push ( static_cast < uint8_t > ( *value ) );

	bytes.push ( 0 );

}

size_t loader::dwarf::byte_builder::open_length ( ) {

	if ( wide )
		u32 ( 0xFFFFFFFFull );

	return hold ( wide ? 8 : 4 );

}

void loader::dwarf::byte_builder::close_length ( size_t start ) {

	uint32_t width = wide ? 8 : 4;

	patch ( start, bytes.size ( ) - start - width, width );

}

size_t loader::dwarf::byte_builder::hold ( uint32_t width ) {

	size_t at = bytes.size ( );

	sized ( 0, width );

	return at;

}

void loader::dwarf::byte_builder::patch ( size_t at, uint64_t value, uint32_t width ) {

	for ( uint32_t i = 0; i < width; i++ )
		bytes [ at + i ] = static_cast < uint8_t > ( value >> ( big ? ( width - 1 - i ) * 8 : i * 8 ) );

}

size_t loader::dwarf::byte_builder::size ( ) const {

	return bytes.size ( );

}

int32_t loader::dwarf::test_strings::add ( const char* value ) {

	offsets.push ( pool.size ( ) );
	pool.text ( value );

	return offsets.count ( ) - 1;

}

const loader::dwarf::variable* loader::dwarf::find_variable ( const base::list < variable >& items, const wchar_t* name ) {

	for ( const variable& item : items ) {

		if ( base::same_text ( item.name.get ( ), name ) )
			return &item;

	}

	return nullptr;

}

const loader::dwarf::type_record* loader::dwarf::find_record ( const result& data, const wchar_t* name ) {

	for ( const type_record& item : data.types ) {

		if ( base::same_text ( item.name.get ( ), name ) )
			return &item;

	}

	return nullptr;

}

void loader::dwarf::test_inflate ( test_report& report ) {

	base::list < uint8_t > out;
	const char* stored_text = "stored block, plain bytes";
	const char* fixed_text = "abcabcabcabc fixed huffman";
	base::list < uint8_t > expected;

	report.check ( base::inflate_zlib ( stored_stream, sizeof ( stored_stream ), out, 25 ) && tests_same_bytes ( out, reinterpret_cast < const uint8_t* > ( stored_text ), 25 ), L"inflate stored block" );
	report.check ( base::inflate_zlib ( fixed_stream, sizeof ( fixed_stream ), out, 26 ) && tests_same_bytes ( out, reinterpret_cast < const uint8_t* > ( fixed_text ), 26 ), L"inflate fixed block" );

	dynamic_text ( expected );
	report.check ( base::inflate_zlib ( dynamic_stream, sizeof ( dynamic_stream ), out, expected.size ( ) ) && tests_same_bytes ( out, expected.data ( ), expected.size ( ) ), L"inflate dynamic block" );
	report.check ( !base::inflate_zlib ( dynamic_stream, sizeof ( dynamic_stream ), out, expected.size ( ) - 1 ), L"inflate rejects a short size" );
	report.check ( !base::inflate_zlib ( dynamic_stream, sizeof ( dynamic_stream ) - 40, out, expected.size ( ) ), L"inflate rejects a cut stream" );

	uint8_t broken [ sizeof ( dynamic_stream ) ];

	for ( size_t i = 0; i < sizeof ( dynamic_stream ); i++ )
		broken [ i ] = dynamic_stream [ i ];

	broken [ sizeof ( broken ) - 1 ] ^= 0x5A;
	report.check ( !base::inflate_zlib ( broken, sizeof ( broken ), out, expected.size ( ) ), L"inflate checks adler32" );

	uint64_t seed = 7;

	for ( int32_t round = 0; round < 500; round++ ) {

		for ( size_t i = 0; i < sizeof ( dynamic_stream ); i++ )
			broken [ i ] = dynamic_stream [ i ];

		broken [ 2 + tests_next_random ( seed ) % ( sizeof ( broken ) - 2 ) ] ^= static_cast < uint8_t > ( 1 + tests_next_random ( seed ) % 255 );
		base::inflate_zlib ( broken, sizeof ( broken ), out, expected.size ( ) );

	}

	report.check ( true, L"inflate fuzz" );

}

void loader::dwarf::test_dwarf4 ( test_report& report ) {

	input inputs [ 4 ];
	result data;

	set_input ( inputs [ 0 ], L".debug_info", dwarf4_info, sizeof ( dwarf4_info ) );
	set_input ( inputs [ 1 ], L".debug_abbrev", dwarf4_abbrev, sizeof ( dwarf4_abbrev ) );
	set_input ( inputs [ 2 ], L"__DWARF,__debug_str", dwarf4_str, sizeof ( dwarf4_str ) );
	set_input ( inputs [ 3 ], L"__debug_line", dwarf4_line, sizeof ( dwarf4_line ) );

	report.check ( parse ( inputs, 4, false, 8, data ), L"dwarf4 parses" );
	report.check ( data.units.count ( ) == 1 && data.units [ 0 ].version == 4, L"dwarf4 unit header" );
	report.check ( data.problems.empty ( ), L"dwarf4 has no problems" );
	report.check ( data.functions.count ( ) == 1, L"dwarf4 function count" );

	if ( data.functions.count ( ) == 1 ) {

		const function& item = data.functions [ 0 ];

		report.same ( item.name.get ( ), L"add", L"dwarf4 function name" );
		report.same ( item.returns.get ( ), L"struct pt *", L"dwarf4 return type" );
		report.check ( item.start == 0x401000 && item.end == 0x401010 && item.external, L"dwarf4 function range" );
		report.check ( item.parameters.count ( ) == 1, L"dwarf4 parameter count" );

		if ( item.parameters.count ( ) == 1 ) {

			report.same ( item.parameters [ 0 ].name.get ( ), L"a", L"dwarf4 parameter name" );
			report.same ( item.parameters [ 0 ].type.get ( ), L"int", L"dwarf4 parameter type" );
			report.check ( item.parameters [ 0 ].where.type == place::FRAME_OFFSET && item.parameters [ 0 ].where.offset == -4, L"dwarf4 parameter location" );

		}

	}

	const type_record* point = find_record ( data, L"pt" );

	report.check ( point && point->size == 8 && point->members.count ( ) == 2, L"dwarf4 struct layout" );

	if ( point && point->members.count ( ) == 2 ) {

		report.same ( point->members [ 1 ].name.get ( ), L"y", L"dwarf4 member name" );
		report.check ( point->members [ 1 ].offset == 4 && point->members [ 1 ].bit_size == 0, L"dwarf4 member offset" );

	}

	const line_row* row = find_line ( data, 0x401006 );

	report.check ( row && row->line == 3, L"dwarf4 line lookup" );
	report.check ( find_line ( data, 0x401000 ) && find_line ( data, 0x401000 )->line == 2, L"dwarf4 first row" );
	report.check ( !find_line ( data, 0x401010 ) && !find_line ( data, 0x400FFF ), L"dwarf4 rows end" );

	if ( row )
		report.same ( file_name ( data, row->file ), L"/src/t.c", L"dwarf4 line file" );

	const function* owner = find_function ( data, 0x40100F );

	report.check ( owner && base::same_text ( owner->name.get ( ), L"add" ), L"dwarf4 function lookup" );

}

void loader::dwarf::test_dwarf5 ( test_report& report, bool big, bool wide ) {

	byte_builder abbrev;
	byte_builder info;
	byte_builder addr;
	byte_builder offsets;
	byte_builder ranges;
	byte_builder line;
	byte_builder line_str;
	test_strings strings;
	byte_builder* all [ ] = { &abbrev, &info, &addr, &offsets, &ranges, &line, &line_str, &strings.pool };

	for ( byte_builder* item : all ) {

		item->big = big;
		item->wide = wide;

	}

	auto spec = [ & ] ( uint32_t name, uint32_t form ) {

		abbrev.uleb ( name );
		abbrev.uleb ( form );

	};

	auto entry = [ & ] ( uint32_t code, uint32_t tag, bool children ) {

		abbrev.uleb ( code );
		abbrev.uleb ( tag );
		abbrev.u8 ( children ? 1 : 0 );

	};

	auto end = [ & ] ( ) {

		abbrev.u8 ( 0 );
		abbrev.u8 ( 0 );

	};

	entry ( 1, tag_compile_unit, true );
	spec ( at_producer, form_strx1 );
	spec ( at_language, form_data2 );
	spec ( at_name, form_strx1 );
	spec ( at_str_offsets_base, form_sec_offset );
	spec ( at_stmt_list, form_sec_offset );
	spec ( at_low_pc, form_addrx );
	spec ( at_high_pc, form_data4 );
	spec ( at_addr_base, form_sec_offset );
	spec ( at_rnglists_base, form_sec_offset );
	end ( );
	entry ( 2, tag_subprogram, true );
	spec ( at_ranges, form_rnglistx );
	spec ( at_name, form_strx2 );
	spec ( at_type, form_ref4 );
	spec ( at_external, form_flag_present );
	spec ( at_frame_base, form_exprloc );
	end ( );
	entry ( 3, tag_formal_parameter, false );
	spec ( at_name, form_strx1 );
	spec ( at_type, form_ref_udata );
	spec ( at_location, form_exprloc );
	abbrev.uleb ( at_decl_line );
	abbrev.uleb ( form_implicit_const );
	abbrev.sleb ( 7 );
	end ( );
	entry ( 4, tag_base, false );
	spec ( at_name, form_strx1 );
	spec ( at_encoding, form_data1 );
	spec ( at_byte_size, form_data1 );
	end ( );
	entry ( 5, tag_structure, true );
	spec ( at_name, form_strx1 );
	spec ( at_byte_size, form_data1 );
	end ( );
	entry ( 6, tag_member, false );
	spec ( at_name, form_strx1 );
	spec ( at_type, form_ref4 );
	spec ( at_bit_size, form_data1 );
	spec ( at_data_bit_offset, form_data1 );
	end ( );
	entry ( 7, tag_enumeration, true );
	spec ( at_name, form_strx1 );
	spec ( at_type, form_ref4 );
	spec ( at_byte_size, form_data1 );
	end ( );
	entry ( 8, tag_enumerator, false );
	spec ( at_name, form_strx1 );
	spec ( at_const_value, form_sdata );
	end ( );
	entry ( 9, tag_variable, false );
	spec ( at_name, form_strx1 );
	spec ( at_type, form_ref4 );
	spec ( at_location, form_exprloc );
	end ( );
	entry ( 10, tag_array, true );
	spec ( at_type, form_ref4 );
	end ( );
	entry ( 11, tag_subrange, false );
	spec ( at_count, form_data1 );
	end ( );
	entry ( 12, tag_subroutine, true );
	spec ( at_type, form_ref4 );
	spec ( at_prototyped, form_flag_present );
	end ( );
	entry ( 13, tag_formal_parameter, false );
	spec ( at_type, form_ref4 );
	end ( );
	entry ( 14, tag_pointer, false );
	spec ( at_type, form_ref4 );
	end ( );
	entry ( 15, tag_typedef, false );
	spec ( at_name, form_strx1 );
	spec ( at_type, form_ref4 );
	end ( );
	entry ( 16, tag_const, false );
	spec ( at_type, form_ref4 );
	end ( );
	entry ( 17, tag_variable, false );
	spec ( at_name, form_strx1 );
	spec ( at_const_value, form_data16 );
	spec ( 0x3FE1, form_block1 );
	end ( );
	entry ( 18, tag_member, false );
	spec ( at_name, form_strx1 );
	spec ( at_type, form_ref4 );
	spec ( at_data_member_location, form_data1 );
	end ( );
	abbrev.u8 ( 0 );

	int32_t s_producer = strings.add ( "clang" );
	int32_t s_unit = strings.add ( "t5.c" );
	int32_t s_function = strings.add ( "f5" );
	int32_t s_p = strings.add ( "p" );
	int32_t s_int = strings.add ( "int" );
	int32_t s_bits = strings.add ( "bits" );
	int32_t s_lo = strings.add ( "lo" );
	int32_t s_hi = strings.add ( "hi" );
	int32_t s_color = strings.add ( "color" );
	int32_t s_red = strings.add ( "RED" );
	int32_t s_blue = strings.add ( "BLUE" );
	int32_t s_global = strings.add ( "g5" );
	int32_t s_unsigned = strings.add ( "unsigned int" );
	int32_t s_char = strings.add ( "char" );
	int32_t s_handler = strings.add ( "handler" );
	int32_t s_name = strings.add ( "name" );
	int32_t s_table = strings.add ( "table" );

	uint64_t header = wide ? 16 : 8;
	size_t info_length = info.open_length ( );

	info.u16 ( 5 );
	info.u8 ( ut_compile );
	info.u8 ( 8 );
	info.offset ( 0 );
	info.u8 ( 1 );
	info.u8 ( static_cast < uint64_t > ( s_producer ) );
	info.u16 ( 0x1D );
	info.u8 ( static_cast < uint64_t > ( s_unit ) );
	info.offset ( header );
	info.offset ( 0 );
	info.uleb ( 0 );
	info.u32 ( 0x100 );
	info.offset ( header );
	info.offset ( wide ? 20 : 12 );

	auto base_type = [ & ] ( int32_t name, uint32_t encoding, uint32_t size ) {

		uint64_t at = info.size ( );

		info.u8 ( 4 );
		info.u8 ( static_cast < uint64_t > ( name ) );
		info.u8 ( encoding );
		info.u8 ( size );

		return at;

	};

	auto wrapped = [ & ] ( uint32_t code, uint64_t target ) {

		uint64_t at = info.size ( );

		info.u8 ( code );
		info.u32 ( target );

		return at;

	};

	uint64_t off_int = base_type ( s_int, ate_signed, 4 );
	uint64_t off_uint = base_type ( s_unsigned, 8, 4 );
	uint64_t off_char = base_type ( s_char, ate_signed_char, 1 );
	uint64_t off_cchar = wrapped ( 16, off_char );
	uint64_t off_pcchar = wrapped ( 14, off_cchar );
	uint64_t off_pchar = wrapped ( 14, off_char );
	uint64_t off_ppchar = wrapped ( 14, off_pchar );
	uint64_t off_fn = wrapped ( 12, off_int );

	wrapped ( 13, off_int );
	wrapped ( 13, off_ppchar );
	info.u8 ( 0 );

	uint64_t off_pfn = wrapped ( 14, off_fn );
	uint64_t off_handler = info.size ( );

	info.u8 ( 15 );
	info.u8 ( static_cast < uint64_t > ( s_handler ) );
	info.u32 ( off_pfn );

	uint64_t off_arr = wrapped ( 10, off_uint );

	info.u8 ( 11 );
	info.u8 ( 16 );
	info.u8 ( 0 );
	info.u8 ( 5 );
	info.u8 ( static_cast < uint64_t > ( s_bits ) );
	info.u8 ( 68 );
	info.u8 ( 6 );
	info.u8 ( static_cast < uint64_t > ( s_lo ) );
	info.u32 ( off_uint );
	info.u8 ( 3 );
	info.u8 ( 0 );
	info.u8 ( 6 );
	info.u8 ( static_cast < uint64_t > ( s_hi ) );
	info.u32 ( off_uint );
	info.u8 ( 5 );
	info.u8 ( 3 );
	info.u8 ( 18 );
	info.u8 ( static_cast < uint64_t > ( s_table ) );
	info.u32 ( off_arr );
	info.u8 ( 4 );
	info.u8 ( 0 );
	info.u8 ( 7 );
	info.u8 ( static_cast < uint64_t > ( s_color ) );
	info.u32 ( off_int );
	info.u8 ( 4 );
	info.u8 ( 8 );
	info.u8 ( static_cast < uint64_t > ( s_red ) );
	info.sleb ( -1 );
	info.u8 ( 8 );
	info.u8 ( static_cast < uint64_t > ( s_blue ) );
	info.sleb ( 2 );
	info.u8 ( 0 );
	info.u8 ( 2 );
	info.uleb ( 0 );
	info.u16 ( static_cast < uint64_t > ( s_function ) );
	info.u32 ( off_int );
	info.uleb ( 1 );
	info.u8 ( op_call_frame_cfa );
	info.u8 ( 3 );
	info.u8 ( static_cast < uint64_t > ( s_p ) );
	info.uleb ( off_pcchar );
	info.uleb ( 2 );
	info.u8 ( op_fbreg );
	info.sleb ( -24 );
	info.u8 ( 3 );
	info.u8 ( static_cast < uint64_t > ( s_name ) );
	info.uleb ( off_handler );
	info.uleb ( 1 );
	info.u8 ( op_reg0 + 5 );
	info.u8 ( 17 );
	info.u8 ( static_cast < uint64_t > ( s_table ) );

	for ( int32_t i = 0; i < 16; i++ )
		info.u8 ( static_cast < uint64_t > ( i ) );

	info.u8 ( 3 );
	info.u8 ( 1 );
	info.u8 ( 2 );
	info.u8 ( 3 );
	info.u8 ( 0 );
	info.u8 ( 9 );
	info.u8 ( static_cast < uint64_t > ( s_global ) );
	info.u32 ( off_int );
	info.uleb ( 2 );
	info.u8 ( op_addrx );
	info.uleb ( 1 );
	info.u8 ( 0 );
	info.close_length ( info_length );

	size_t offsets_length = offsets.open_length ( );

	offsets.u16 ( 5 );
	offsets.u16 ( 0 );

	for ( uint64_t value : strings.offsets )
		offsets.offset ( value );

	offsets.close_length ( offsets_length );

	size_t addr_length = addr.open_length ( );

	addr.u16 ( 5 );
	addr.u8 ( 8 );
	addr.u8 ( 0 );
	addr.u64 ( 0x500000 );
	addr.u64 ( 0x600010 );
	addr.close_length ( addr_length );

	size_t ranges_length = ranges.open_length ( );

	ranges.u16 ( 5 );
	ranges.u8 ( 8 );
	ranges.u8 ( 0 );
	ranges.u32 ( 1 );

	size_t ranges_base = ranges.size ( );
	size_t ranges_slot = ranges.hold ( wide ? 8 : 4 );

	ranges.patch ( ranges_slot, ranges.size ( ) - ranges_base, wide ? 8 : 4 );
	ranges.u8 ( rle_startx_length );
	ranges.uleb ( 0 );
	ranges.uleb ( 0x40 );
	ranges.u8 ( rle_offset_pair );
	ranges.uleb ( 0x80 );
	ranges.uleb ( 0x90 );
	ranges.u8 ( rle_end_of_list );
	ranges.close_length ( ranges_length );

	line_str.text ( "/work" );
	line_str.text ( "t5.c" );

	size_t line_length = line.open_length ( );

	line.u16 ( 5 );
	line.u8 ( 8 );
	line.u8 ( 0 );

	size_t header_slot = line.hold ( wide ? 8 : 4 );
	size_t header_start = line.size ( );
	const uint8_t lengths [ 12 ] = { 0, 1, 1, 1, 1, 0, 0, 0, 1, 0, 0, 1 };

	line.u8 ( 1 );
	line.u8 ( 1 );
	line.u8 ( 1 );
	line.u8 ( 0xFB );
	line.u8 ( 14 );
	line.u8 ( 13 );

	for ( uint8_t value : lengths )
		line.u8 ( value );

	line.u8 ( 1 );
	line.uleb ( lnct_path );
	line.uleb ( form_line_strp );
	line.uleb ( 1 );
	line.offset ( 0 );
	line.u8 ( 3 );
	line.uleb ( lnct_path );
	line.uleb ( form_line_strp );
	line.uleb ( lnct_directory_index );
	line.uleb ( form_data1 );
	line.uleb ( 5 );
	line.uleb ( form_data16 );
	line.uleb ( 1 );
	line.offset ( 6 );
	line.u8 ( 0 );

	for ( int32_t i = 0; i < 16; i++ )
		line.u8 ( 0xA0 + static_cast < uint64_t > ( i ) );

	line.patch ( header_slot, line.size ( ) - header_start, wide ? 8 : 4 );
	line.u8 ( 0 );
	line.uleb ( 9 );
	line.u8 ( lne_set_address );
	line.u64 ( 0x500000 );
	line.u8 ( lns_set_file );
	line.uleb ( 0 );
	line.u8 ( lns_advance_line );
	line.sleb ( 9 );
	line.u8 ( lns_copy );
	line.u8 ( 0x84 );
	line.u8 ( lns_advance_pc );
	line.uleb ( 0x38 );
	line.u8 ( 0 );
	line.uleb ( 1 );
	line.u8 ( lne_end_sequence );
	line.close_length ( line_length );

	input inputs [ 8 ];
	result data;

	set_input ( inputs [ 0 ], L".debug_info", info );
	set_input ( inputs [ 1 ], L".debug_abbrev", abbrev );
	set_input ( inputs [ 2 ], L".debug_str", strings.pool );
	set_input ( inputs [ 3 ], L".debug_str_offsets", offsets );
	set_input ( inputs [ 4 ], L".debug_addr", addr );
	set_input ( inputs [ 5 ], L".debug_rnglists", ranges );
	set_input ( inputs [ 6 ], L".debug_line", line );
	set_input ( inputs [ 7 ], L".debug_line_str", line_str );

	const wchar_t* label = big ? ( wide ? L"dwarf5 big 64: " : L"dwarf5 big: " ) : ( wide ? L"dwarf5 64: " : L"dwarf5: " );

	report.check ( parse ( inputs, 8, big, 8, data ), label );
	report.check ( data.units.count ( ) == 1 && data.units [ 0 ].version == 5 && data.units [ 0 ].wide == wide, L"dwarf5 unit header" );
	report.same ( data.units.count ( ) ? data.units [ 0 ].name.get ( ) : L"", L"t5.c", L"dwarf5 unit name" );
	report.check ( data.problems.empty ( ), L"dwarf5 has no problems" );
	report.check ( data.functions.count ( ) == 1, L"dwarf5 function count" );

	if ( data.functions.count ( ) == 1 ) {

		const function& item = data.functions [ 0 ];

		report.same ( item.name.get ( ), L"f5", L"dwarf5 function name" );
		report.same ( item.returns.get ( ), L"int", L"dwarf5 return type" );
		report.check ( item.start == 0x500000 && item.end == 0x500040, L"dwarf5 rnglistx start" );
		report.check ( item.extra.count ( ) == 1 && item.extra [ 0 ].start == 0x500080 && item.extra [ 0 ].end == 0x500090, L"dwarf5 extra range" );
		report.check ( item.frame_base.type == place::CFA, L"dwarf5 frame base" );

		const variable* p = find_variable ( item.parameters, L"p" );
		const variable* name = find_variable ( item.parameters, L"name" );

		report.check ( p && name && item.parameters.count ( ) == 2, L"dwarf5 parameters" );

		if ( p ) {

			report.same ( p->type.get ( ), L"const char *", L"dwarf5 const char pointer" );
			report.check ( p->where.type == place::FRAME_OFFSET && p->where.offset == -24 && p->line == 7, L"dwarf5 fbreg and implicit const" );

		}

		if ( name ) {

			report.same ( name->type.get ( ), L"handler", L"dwarf5 typedef parameter" );
			report.check ( name->where.type == place::REGISTER && name->where.reg == 5, L"dwarf5 register location" );

		}

		report.check ( item.locals.count ( ) == 1 && item.locals [ 0 ].where.type == place::CONSTANT, L"dwarf5 data16 local" );

	}

	const type_record* bits = find_record ( data, L"bits" );

	report.check ( bits && bits->size == 68 && bits->members.count ( ) == 3, L"dwarf5 struct" );

	if ( bits && bits->members.count ( ) == 3 ) {

		report.check ( bits->members [ 0 ].bit_size == 3 && bits->members [ 0 ].bit_offset == 0, L"dwarf5 first bitfield" );
		report.check ( bits->members [ 1 ].bit_size == 5 && bits->members [ 1 ].bit_offset == 3, L"dwarf5 second bitfield" );
		report.same ( bits->members [ 2 ].type.get ( ), L"unsigned int[16]", L"dwarf5 array member" );
		report.check ( bits->members [ 2 ].offset == 4, L"dwarf5 array offset" );

	}

	const type_record* handler = find_record ( data, L"handler" );

	report.check ( handler && handler->type == record_kind::TYPEDEF, L"dwarf5 typedef" );

	if ( handler )
		report.same ( handler->target.get ( ), L"int (*)(int, char **)", L"dwarf5 function pointer" );

	const type_record* color = find_record ( data, L"color" );

	report.check ( color && color->values.count ( ) == 2 && color->values [ 0 ].value == -1 && color->values [ 1 ].value == 2, L"dwarf5 enumerators" );
	report.check ( data.globals.count ( ) == 1 && data.globals [ 0 ].address == 0x600010, L"dwarf5 addrx global" );

	const line_row* row = find_line ( data, 0x500009 );

	report.check ( row && row->line == 12, L"dwarf5 line lookup" );

	if ( row )
		report.same ( file_name ( data, row->file ), L"/work/t5.c", L"dwarf5 line file" );

	report.check ( !find_line ( data, 0x500040 ), L"dwarf5 end sequence" );

	const function* owner = find_function ( data, 0x500085 );

	report.check ( owner && base::same_text ( owner->name.get ( ), L"f5" ), L"dwarf5 extra range lookup" );

	if ( big || wide )
		return;

	uint64_t seed = 0x5EED;
	base::list < uint8_t > copies [ 8 ];

	for ( int32_t round = 0; round < 3000; round++ ) {

		input damaged [ 8 ];

		for ( int32_t i = 0; i < 8; i++ ) {

			copies [ i ].clear ( );

			for ( uint64_t k = 0; k < inputs [ i ].size; k++ )
				copies [ i ].push ( inputs [ i ].data [ k ] );

		}

		int32_t flips = 1 + static_cast < int32_t > ( tests_next_random ( seed ) % 4 );

		for ( int32_t f = 0; f < flips; f++ ) {

			int32_t which = static_cast < int32_t > ( tests_next_random ( seed ) % 8 );

			if ( copies [ which ].empty ( ) )
				continue;

			copies [ which ] [ tests_next_random ( seed ) % copies [ which ].size ( ) ] ^= static_cast < uint8_t > ( 1 + tests_next_random ( seed ) % 255 );

		}

		for ( int32_t i = 0; i < 8; i++ ) {

			damaged [ i ] = inputs [ i ];
			damaged [ i ].data = copies [ i ].data ( );
			damaged [ i ].size = round % 7 == 3 && i == round % 8 ? copies [ i ].size ( ) / 2 : copies [ i ].size ( );

		}

		result scratch;

		parse ( damaged, 8, false, 8, scratch );

	}

	report.check ( true, L"dwarf5 mutation fuzz" );

}

void loader::dwarf::test_cycles ( test_report& report ) {

	byte_builder abbrev;
	byte_builder info;

	abbrev.uleb ( 1 );
	abbrev.uleb ( tag_compile_unit );
	abbrev.u8 ( 1 );
	abbrev.uleb ( at_language );
	abbrev.uleb ( form_data1 );
	abbrev.u16 ( 0 );
	abbrev.uleb ( 2 );
	abbrev.uleb ( tag_pointer );
	abbrev.u8 ( 0 );
	abbrev.uleb ( at_type );
	abbrev.uleb ( form_ref4 );
	abbrev.u16 ( 0 );
	abbrev.uleb ( 3 );
	abbrev.uleb ( tag_const );
	abbrev.u8 ( 0 );
	abbrev.uleb ( at_type );
	abbrev.uleb ( form_ref4 );
	abbrev.u16 ( 0 );
	abbrev.uleb ( 4 );
	abbrev.uleb ( tag_variable );
	abbrev.u8 ( 0 );
	abbrev.uleb ( at_name );
	abbrev.uleb ( form_string );
	abbrev.uleb ( at_type );
	abbrev.uleb ( form_ref4 );
	abbrev.uleb ( at_location );
	abbrev.uleb ( form_exprloc );
	abbrev.u16 ( 0 );
	abbrev.uleb ( 5 );
	abbrev.uleb ( tag_typedef );
	abbrev.u8 ( 0 );
	abbrev.uleb ( at_name );
	abbrev.uleb ( form_string );
	abbrev.uleb ( at_type );
	abbrev.uleb ( form_ref4 );
	abbrev.u16 ( 0 );
	abbrev.uleb ( 6 );
	abbrev.uleb ( tag_subprogram );
	abbrev.u8 ( 1 );
	abbrev.uleb ( at_name );
	abbrev.uleb ( form_string );
	abbrev.uleb ( at_low_pc );
	abbrev.uleb ( form_addr );
	abbrev.uleb ( at_high_pc );
	abbrev.uleb ( form_data4 );
	abbrev.uleb ( at_abstract_origin );
	abbrev.uleb ( form_ref4 );
	abbrev.u16 ( 0 );
	abbrev.u8 ( 0 );

	size_t length = info.open_length ( );

	info.u16 ( 4 );
	info.u32 ( 0 );
	info.u8 ( 8 );
	info.u8 ( 1 );
	info.u8 ( 0x0C );

	uint64_t self_pointer = info.size ( );

	info.u8 ( 2 );
	info.u32 ( self_pointer );

	uint64_t first_const = info.size ( );

	info.u8 ( 3 );

	size_t first_slot = info.hold ( 4 );
	uint64_t second_const = info.size ( );

	info.u8 ( 3 );
	info.u32 ( first_const );
	info.patch ( first_slot, second_const, 4 );

	uint64_t looped = info.size ( );

	info.u8 ( 5 );
	info.text ( "loop" );
	info.u32 ( looped );

	const uint64_t targets [ 3 ] = { self_pointer, first_const, looped };

	for ( int32_t i = 0; i < 3; i++ ) {

		char name [ 3 ] = { 'v', static_cast < char > ( '1' + i ), 0 };

		info.u8 ( 4 );
		info.text ( name );
		info.u32 ( targets [ i ] );
		info.uleb ( 9 );
		info.u8 ( op_addr );
		info.u64 ( 0x1000 + static_cast < uint64_t > ( i ) * 8 );

	}

	uint64_t function_at = info.size ( );

	info.u8 ( 6 );
	info.text ( "selfish" );
	info.u64 ( 0x2000 );
	info.u32 ( 0x10 );
	info.u32 ( function_at );
	info.u8 ( 0 );
	info.u8 ( 0 );
	info.close_length ( length );

	input inputs [ 2 ];
	result data;

	set_input ( inputs [ 0 ], L".debug_info", info );
	set_input ( inputs [ 1 ], L".debug_abbrev", abbrev );
	parse ( inputs, 2, false, 8, data );

	report.check ( data.globals.count ( ) == 3, L"cyclic types still list globals" );
	report.check ( data.functions.count ( ) == 1, L"self origin function" );

}

void loader::dwarf::test_damage ( test_report& report ) {

	input inputs [ 4 ];

	set_input ( inputs [ 0 ], L".debug_info", dwarf4_info, sizeof ( dwarf4_info ) );
	set_input ( inputs [ 1 ], L".debug_abbrev", dwarf4_abbrev, sizeof ( dwarf4_abbrev ) );
	set_input ( inputs [ 2 ], L".debug_str", dwarf4_str, sizeof ( dwarf4_str ) );
	set_input ( inputs [ 3 ], L".debug_line", dwarf4_line, sizeof ( dwarf4_line ) );

	int32_t rounds = 0;

	for ( int32_t which = 0; which < 4; which++ ) {

		uint64_t full = inputs [ which ].size;

		for ( uint64_t cut = 0; cut < full; cut++ ) {

			input copy [ 4 ];
			result data;

			for ( int32_t i = 0; i < 4; i++ )
				copy [ i ] = inputs [ i ];

			copy [ which ].size = cut;
			parse ( copy, 4, false, 8, data );
			rounds++;

		}

	}

	report.check ( rounds > 0, L"truncated sections" );

	uint8_t bad_version [ sizeof ( dwarf4_info ) ];

	for ( size_t i = 0; i < sizeof ( dwarf4_info ); i++ )
		bad_version [ i ] = dwarf4_info [ i ];

	bad_version [ 4 ] = 9;

	input versioned [ 2 ];
	result rejected;

	set_input ( versioned [ 0 ], L".debug_info", bad_version, sizeof ( bad_version ) );
	set_input ( versioned [ 1 ], L".debug_abbrev", dwarf4_abbrev, sizeof ( dwarf4_abbrev ) );
	parse ( versioned, 2, false, 8, rejected );
	report.check ( rejected.units.empty ( ) && !rejected.problems.empty ( ), L"unknown version is skipped" );

	uint8_t two_units [ sizeof ( dwarf4_info ) * 2 ];

	for ( size_t i = 0; i < sizeof ( dwarf4_info ); i++ ) {

		two_units [ i ] = dwarf4_info [ i ];
		two_units [ sizeof ( dwarf4_info ) + i ] = dwarf4_info [ i ];

	}

	two_units [ 0x0B ] = 0x7E;

	input pair [ 3 ];
	result recovered;

	set_input ( pair [ 0 ], L".debug_info", two_units, sizeof ( two_units ) );
	set_input ( pair [ 1 ], L".debug_abbrev", dwarf4_abbrev, sizeof ( dwarf4_abbrev ) );
	set_input ( pair [ 2 ], L".debug_str", dwarf4_str, sizeof ( dwarf4_str ) );
	parse ( pair, 3, false, 8, recovered );
	report.check ( recovered.functions.count ( ) == 1 && !recovered.problems.empty ( ), L"broken unit skips to the next" );

}

int32_t loader::dwarf::self_test ( wchar_t* report, int32_t room ) {

	test_report out;

	out.out = report;
	out.room = room;

	if ( report && room > 0 )
		report [ 0 ] = 0;

	test_inflate ( out );
	test_dwarf4 ( out );
	test_dwarf5 ( out, false, false );
	test_dwarf5 ( out, true, false );
	test_dwarf5 ( out, false, true );
	test_dwarf5 ( out, true, true );
	test_cycles ( out );
	test_damage ( out );

	out.put ( L"dwarf passed " );
	out.number ( out.passed );
	out.put ( L", failed " );
	out.number ( out.failures );
	out.put ( L"\n" );

	return out.failures;

}
