#include "loader/dyld/cache/cache.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"

bool loader::dyld_cache_file ( const uint8_t* data, uint64_t size ) {

	static const char magic [ 8 ] = { 'd', 'y', 'l', 'd', '_', 'v', '1', ' ' };

	if ( !data || size < 0x100 )
		return false;

	for ( int32_t i = 0; i < 7; i++ ) {

		if ( data [ i ] != static_cast < uint8_t > ( magic [ i ] ) )
			return false;

	}

	return data [ 15 ] != 0 || data [ 14 ] != 0;

}

bool loader::dyld_header ( const uint8_t* data, uint64_t size, dyld_layout& out ) {

	out = dyld_layout ( );

	if ( !dyld_cache_file ( data, size ) )
		return false;

	macho_reader r;

	r.data = data;
	r.size = size;

	int32_t n = 0;

	for ( int32_t i = 7; i < 16; i++ ) {

		if ( data [ i ] != ' ' && data [ i ] && n < 15 )
			out.arch_name [ n++ ] = static_cast < wchar_t > ( data [ i ] );

	}

	out.arch_name [ n ] = 0;
	out.arch = base::contains_folded ( out.arch_name, L"arm64" ) ? machine::ARM64 : ( base::contains_folded ( out.arch_name, L"x86_64" ) ? machine::X64 : ( base::contains_folded ( out.arch_name, L"i386" ) ? machine::X86 : ( base::contains_folded ( out.arch_name, L"armv7" ) ? machine::ARM : machine::UNKNOWN ) ) );

	uint32_t mapping_offset = r.u32 ( 0x10 );
	uint32_t mapping_count = r.u32 ( 0x14 );
	uint64_t images_offset = r.u32 ( 0x18 );
	uint64_t images_count = r.u32 ( 0x1C );

	if ( !images_offset && mapping_offset >= 0x1C8 ) {

		images_offset = r.u32 ( 0x1C0 );
		images_count = r.u32 ( 0x1C4 );

	}

	if ( mapping_offset >= 0x190 )
		out.subcaches = r.u32 ( 0x18C );

	if ( !mapping_count || mapping_count > 64 || mapping_offset + mapping_count * 32ull > size || images_count > 100000 || images_offset + images_count * 32ull > size )
		return false;

	for ( uint32_t i = 0; i < mapping_count; i++ ) {

		uint64_t at = mapping_offset + i * 32ull;
		dyld_mapping& made = out.mappings.emplace ( );

		made.address = r.u64 ( at );
		made.size = r.u64 ( at + 8 );
		made.offset = r.u64 ( at + 16 );
		made.protection = r.u32 ( at + 28 );

	}

	for ( uint64_t i = 0; i < images_count; i++ ) {

		uint64_t at = images_offset + i * 32;
		uint32_t path = r.u32 ( at + 24 );
		wchar_t text [ 512 ];

		if ( path >= size )
			continue;

		r.cstring ( path, size, text, 512 );

		dyld_image& made = out.images.emplace ( );

		made.address = r.u64 ( at );
		made.path.set ( text );

	}

	return true;

}

bool loader::dyld_offset ( const dyld_layout& layout, uint64_t address, uint64_t& offset ) {

	for ( const dyld_mapping& item : layout.mappings ) {

		if ( address >= item.address && address < item.address + item.size ) {

			offset = item.offset + ( address - item.address );

			return true;

		}

	}

	return false;

}

int32_t loader::dyld_image_exports ( const macho_reader& r, const dyld_layout& layout, uint64_t image, int32_t& budget, base::list < exported >& out ) {

	uint64_t header = 0;

	if ( !dyld_offset ( layout, image, header ) || header + 32 > r.size || r.u32 ( header ) != 0xFEEDFACFu )
		return 0;

	uint32_t commands = r.u32 ( header + 16 );
	uint64_t at = header + 32;
	uint64_t end = at + r.u32 ( header + 20 );
	uint64_t trie = 0;
	uint64_t trie_size = 0;

	for ( uint32_t i = 0; i < commands && at + 8 <= end && at + 8 <= r.size; i++ ) {

		uint32_t command = r.u32 ( at );
		uint32_t span = r.u32 ( at + 4 );

		if ( span < 8 )
			break;

		if ( command == 0x80000033u ) {

			trie = r.u32 ( at + 8 );
			trie_size = r.u32 ( at + 12 );

		} else if ( ( command == 0x22 || command == 0x80000022u ) && !trie_size ) {

			trie = r.u32 ( at + 40 );
			trie_size = r.u32 ( at + 44 );

		}

		at += span;

	}

	if ( !trie_size || trie + trie_size > r.size )
		return 0;

	int32_t before = out.count ( );
	wchar_t prefix [ 1024 ];
	bool stripped = false;

	macho_walk_trie ( r, trie, trie + trie_size, 0, prefix, 0, 0, budget, image, out, stripped );

	return out.count ( ) - before;

}

bool loader::dyld_parse ( binary& file ) {

	dyld_layout layout;

	if ( !dyld_header ( file.data, file.size, layout ) )
		return false;

	file.type = format::MACHO64;
	file.arch = layout.arch;
	file.base = ~0ull;
	file.entry = 0;

	section& head = file.sections.emplace ( );

	base::copy_text ( L"HEADER", head.name, 32 );
	head.type = kind::HEADER;
	head.read = true;

	int32_t text_count = 0;
	int32_t data_count = 0;
	int32_t other_count = 0;

	for ( const dyld_mapping& item : layout.mappings ) {

		if ( item.offset >= file.size )
			continue;

		bool code = ( item.protection & 4 ) != 0;
		bool write = ( item.protection & 2 ) != 0;
		section& made = file.sections.emplace ( );
		base::writer name;
		int32_t& counter = code ? text_count : ( write ? data_count : other_count );

		name.add ( code ? L"__TEXT" : ( write ? L"__DATA" : L"__LINKEDIT" ) );

		if ( counter )
			name.number ( counter );

		counter++;
		base::copy_text ( name.text ( ), made.name, 32 );
		made.address = item.address;
		made.size = item.size;
		made.offset = item.offset;
		made.raw = base::min ( item.size, file.size - item.offset );
		made.read = true;
		made.write = write;
		made.execute = code;
		made.type = code ? kind::CODE : ( write ? kind::DATA : kind::CONSTANT );
		file.base = base::min ( file.base, item.address );

	}

	if ( file.base == ~0ull )
		file.base = 0;

	file.sections [ 0 ].address = file.base;

	macho_reader r;

	r.data = file.data;
	r.size = file.size;

	base::list < exported > all;
	int32_t budget = 4000000;
	int32_t with_exports = 0;

	for ( const dyld_image& image : layout.images )
		with_exports += dyld_image_exports ( r, layout, image.address, budget, all ) > 0 ? 1 : 0;

	base::sort ( all.data ( ), all.count ( ), [ ] ( const exported& a, const exported& b ) { return a.address < b.address; } );

	int32_t named = 0;
	uint64_t last = ~0ull;

	for ( const exported& item : all ) {

		if ( !item.address || item.address == last || !item.forward.empty ( ) )
			continue;

		int32_t place = file.section_at ( item.address );

		if ( place < 0 )
			continue;

		symbol made;

		made.name = item.name;
		made.address = item.address;
		made.type = symbol_kind::EXPORT;

		if ( file.sections [ static_cast < size_t > ( place ) ].execute ) {

			file.functions.push ( base::move ( made ) );
			named++;

		} else
			file.labels.push ( base::move ( made ) );

		last = item.address;

	}

	for ( exported& item : all )
		file.exports.push ( base::move ( item ) );

	base::writer line;

	line.add ( L"dyld shared cache for " ).add ( layout.arch_name ).add ( L": " ).grouped ( static_cast < uint64_t > ( layout.images.count ( ) ) ).add ( layout.images.count ( ) == 1 ? L" image in " : L" images in " ).number ( layout.mappings.count ( ) ).add ( layout.mappings.count ( ) == 1 ? L" mapping, " : L" mappings, " ).grouped ( static_cast < uint64_t > ( named ) ).add ( L" exported functions named from " ).grouped ( static_cast < uint64_t > ( with_exports ) ).add ( with_exports == 1 ? L" image." : L" images." );
	file.notes.push ( base::text ( line.text ( ) ) );

	if ( !layout.images.empty ( ) ) {

		line.clear ( );
		line.add ( L"Images:" );

		for ( int32_t i = 0; i < layout.images.count ( ) && i < 8; i++ )
			line.add ( i ? L", " : L" " ).add ( layout.images [ static_cast < size_t > ( i ) ].path.get ( ) );

		line.add ( layout.images.count ( ) > 8 ? L", ..." : L"." );
		file.notes.push ( base::text ( line.text ( ) ) );

	}

	if ( layout.subcaches )
		file.notes.push ( base::text ( base::writer ( ).add ( L"This cache is split into " ).number ( layout.subcaches ).add ( L" sub-caches; code that lives in them isn't in this file." ).text ( ) ) );

	return true;

}