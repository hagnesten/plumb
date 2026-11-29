#include "loader/dos/segments/segments.h"
#include "loader/dos/le/le.h"
#include "base/strings/strings.h"

void loader::real_paragraph ( binary& file, uint32_t paragraph ) {

	int32_t at = 0;

	while ( at < file.paragraphs.count ( ) && file.paragraphs [ static_cast < size_t > ( at ) ] < paragraph )
		at++;

	if ( at < file.paragraphs.count ( ) && file.paragraphs [ static_cast < size_t > ( at ) ] == paragraph )
		return;

	file.paragraphs.insert ( static_cast < size_t > ( at ), paragraph );

}

bool loader::real_split ( const binary& file, uint64_t linear, uint32_t& segment, uint32_t& offset ) {

	int32_t low = 0;
	int32_t high = file.paragraphs.count ( ) - 1;
	int32_t found = -1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;

		if ( static_cast < uint64_t > ( file.paragraphs [ static_cast < size_t > ( middle ) ] ) * 16 <= linear ) {

			found = middle;
			low = middle + 1;

		} else
			high = middle - 1;

	}

	if ( found < 0 )
		return false;

	uint64_t start = static_cast < uint64_t > ( file.paragraphs [ static_cast < size_t > ( found ) ] ) * 16;

	if ( linear - start > 0xFFFF )
		return false;

	segment = file.paragraphs [ static_cast < size_t > ( found ) ];
	offset = static_cast < uint32_t > ( linear - start );

	return true;

}

int32_t loader::real_text ( const binary& file, uint64_t linear, wchar_t* out, int32_t room ) {

	static const wchar_t digits [ ] = L"0123456789ABCDEF";
	uint32_t segment = 0;
	uint32_t offset = 0;
	int32_t length = 0;

	if ( room < 12 )
		return 0;

	if ( !real_split ( file, linear, segment, offset ) ) {

		segment = static_cast < uint32_t > ( ( linear >> 4 ) & 0xF000 );
		offset = static_cast < uint32_t > ( linear - static_cast < uint64_t > ( segment ) * 16 );

		if ( offset > 0xFFFF || linear > 0x10FFEF )
			return 0;

	}

	for ( int32_t shift = 12; shift >= 0; shift -= 4 )
		out [ length++ ] = digits [ ( segment >> shift ) & 15 ];

	out [ length++ ] = L':';

	for ( int32_t shift = 12; shift >= 0; shift -= 4 )
		out [ length++ ] = digits [ ( offset >> shift ) & 15 ];

	out [ length ] = 0;

	return length;

}

loader::section& loader::real_section ( binary& file, const wchar_t* name, int32_t number, uint64_t address, uint64_t size, uint64_t offset, uint64_t raw, kind type ) {

	section& item = file.sections.emplace ( );
	int32_t length = 0;

	for ( ; name [ length ] && length < 24; length++ )
		item.name [ length ] = name [ length ];

	if ( number >= 0 ) {

		wchar_t digits [ 8 ];
		int32_t count = 0;

		do {

			digits [ count++ ] = static_cast < wchar_t > ( L'0' + number % 10 );
			number /= 10;

		} while ( number && count < 6 );

		while ( count < 3 )
			digits [ count++ ] = L'0';

		while ( count && length < 31 )
			item.name [ length++ ] = digits [ --count ];

	}

	item.name [ length ] = 0;
	item.address = address;
	item.size = size;
	item.offset = offset;
	item.raw = raw;
	item.type = type;
	item.read = true;
	item.write = type != kind::HEADER;
	item.execute = type == kind::CODE;

	return item;

}

bool loader::real_extension ( const binary& file, const wchar_t* extension ) {

	return base::ends_with_folded ( file.name.get ( ), extension );

}

int32_t loader::real_pascal ( const binary& file, uint64_t offset, base::text& out ) {

	wchar_t buffer [ 260 ];
	int32_t length = offset < file.size ? file.data [ offset ] : 0;

	if ( offset + 1 + static_cast < uint64_t > ( length ) > file.size )
		length = 0;

	for ( int32_t i = 0; i < length; i++ )
		buffer [ i ] = static_cast < wchar_t > ( file.data [ offset + 1 + static_cast < uint64_t > ( i ) ] );

	buffer [ length ] = 0;
	out.set ( buffer );

	return length;

}

void loader::real_note ( binary& file, const base::writer& text ) {

	file.notes.emplace ( ).set ( text.text ( ) );

}

void loader::real_own ( binary& file ) {

	base::list < uint8_t > copy;

	copy.resize ( static_cast < size_t > ( file.size ) );

	for ( uint64_t i = 0; i < file.size; i++ )
		copy [ static_cast < size_t > ( i ) ] = file.data [ i ];

	file.owned = base::move ( copy );
	file.data = file.owned.data ( );

}

void loader::real_start ( binary& file, format type, uint8_t bits ) {

	file.sections.clear ( );
	file.labels.clear ( );
	file.functions.clear ( );
	file.exports.clear ( );
	file.imports.clear ( );
	file.modules.clear ( );
	file.paragraphs.clear ( );
	file.type = type;
	file.arch = machine::X86;
	file.code_bits = bits;
	file.base = 0;
	file.entry = 0;

}

int32_t loader::real_object_bits ( const binary& file, uint64_t linear ) {

	if ( file.type != format::LE && file.type != format::LX )
		return 0;

	int32_t index = file.section_at ( linear );

	if ( index <= 0 )
		return 0;

	uint32_t flags = file.sections [ static_cast < size_t > ( index ) ].flags;

	if ( !( flags & le_section_object ) )
		return 0;

	return ( flags & le_object_big ) ? 32 : 16;

}

bool loader::real_wide ( const binary& file, uint64_t linear ) {

	return file.code_bits == 16 && real_object_bits ( file, linear ) == 32;

}

bool loader::real_narrow ( const binary& file, uint64_t linear ) {

	return file.code_bits != 16 && real_object_bits ( file, linear ) == 16;

}
