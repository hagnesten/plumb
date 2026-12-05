#include "loader/uefi/volume/volume.h"
#include "loader/firmware/images/images.h"
#include "base/lzma/lzma.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"

const uint8_t* loader::fv_walk::bytes ( int32_t blob ) const {

	return blob < 0 ? file : blobs [ static_cast < size_t > ( blob ) ].data ( );

}

uint64_t loader::fv_walk::size ( int32_t blob ) const {

	return blob < 0 ? file_size : static_cast < uint64_t > ( blobs [ static_cast < size_t > ( blob ) ].count ( ) );

}

bool loader::fv_valid ( const uint8_t* data, uint64_t size, uint64_t at, uint64_t& length, uint32_t& header ) {

	if ( at + 0x48 > size || data [ at + 0x28 ] != '_' || data [ at + 0x29 ] != 'F' || data [ at + 0x2A ] != 'V' || data [ at + 0x2B ] != 'H' )
		return false;

	length = image_little32 ( data, size, at + 0x20 ) | static_cast < uint64_t > ( image_little32 ( data, size, at + 0x24 ) ) << 32;
	header = data [ at + 0x30 ] | static_cast < uint32_t > ( data [ at + 0x31 ] ) << 8;

	if ( length < 0x48 || length > size - at || header < 0x38 || header > length || header & 1 )
		return false;

	uint32_t sum = 0;

	for ( uint32_t k = 0; k < header; k += 2 )
		sum += data [ at + k ] | static_cast < uint32_t > ( data [ at + k + 1 ] ) << 8;

	return ( sum & 0xFFFF ) == 0;

}

bool loader::fv_same_guid ( const uint8_t* at, const uint8_t* guid ) {

	for ( int32_t i = 0; i < 16; i++ ) {

		if ( at [ i ] != guid [ i ] )
			return false;

	}

	return true;

}

void loader::fv_sections ( fv_walk& walk, int32_t blob, uint64_t at, uint64_t end, int32_t depth, base::text& name ) {

	static const uint8_t lzma_guid [ 16 ] = { 0x98, 0x58, 0x4E, 0xEE, 0x14, 0x39, 0x59, 0x42, 0x9D, 0x6E, 0xDC, 0x7B, 0xD7, 0x94, 0x03, 0xCF };
	static const uint8_t crc_guid [ 16 ] = { 0xB0, 0xCD, 0x1B, 0xFC, 0x31, 0x7D, 0xAA, 0x49, 0x93, 0x6A, 0xA4, 0x60, 0x0D, 0x9D, 0xD0, 0x83 };

	if ( depth > 12 )
		return;

	for ( uint64_t pos = at; pos + 4 <= end; ) {

		const uint8_t* d = walk.bytes ( blob );
		uint64_t limit = walk.size ( blob );
		uint64_t span = d [ pos ] | static_cast < uint64_t > ( d [ pos + 1 ] ) << 8 | static_cast < uint64_t > ( d [ pos + 2 ] ) << 16;
		uint8_t type = d [ pos + 3 ];
		uint64_t head = 4;

		if ( span == 0xFFFFFF ) {

			span = image_little32 ( d, limit, pos + 4 );
			head = 8;

		}

		if ( span < head || pos + span > end )
			break;

		uint64_t payload = pos + head;
		uint64_t stop = pos + span;

		if ( type == 0x10 || type == 0x12 ) {

			fv_found& made = walk.images.emplace ( );

			made.blob = blob;
			made.offset = payload;
			made.length = stop - payload;
			made.te = type == 0x12;
			made.name = name;

		} else if ( type == 0x15 ) {

			wchar_t text [ 128 ];
			int32_t n = 0;

			for ( uint64_t k = payload; k + 1 < stop && n < 127; k += 2 ) {

				wchar_t c = static_cast < wchar_t > ( d [ k ] | d [ k + 1 ] << 8 );

				if ( !c )
					break;

				text [ n++ ] = c;

			}

			text [ n ] = 0;
			name.set ( text );

		} else if ( type == 0x17 ) {

			uint64_t length = 0;
			uint32_t header = 0;

			if ( fv_valid ( d, stop, payload, length, header ) )
				fv_volume ( walk, blob, payload, length, header, depth + 1 );

		} else if ( type == 0x01 && stop - payload >= 5 ) {

			if ( d [ payload + 4 ] == 0 )
				fv_sections ( walk, blob, payload + 5, stop, depth + 1, name );
			else
				walk.skipped++;

		} else if ( type == 0x02 && stop - payload >= 20 ) {

			uint64_t data_at = pos + ( d [ payload + 16 ] | static_cast < uint64_t > ( d [ payload + 17 ] ) << 8 );

			if ( data_at >= stop )
				data_at = payload + 20;

			if ( fv_same_guid ( d + payload, lzma_guid ) ) {

				base::list < uint8_t > out;

				if ( walk.budget && base::lzma_decode ( d + data_at, stop - data_at, out, walk.budget ) ) {

					walk.budget -= base::min ( walk.budget, static_cast < uint64_t > ( out.count ( ) ) );
					walk.blobs.push ( base::move ( out ) );
					walk.unpacked++;

					int32_t made = walk.blobs.count ( ) - 1;

					fv_sections ( walk, made, 0, walk.size ( made ), depth + 1, name );

				} else
					walk.skipped++;

			} else if ( fv_same_guid ( d + payload, crc_guid ) )
				fv_sections ( walk, blob, data_at, stop, depth + 1, name );
			else
				walk.skipped++;

		}

		pos = at + ( ( stop - at + 3 ) & ~3ull );

	}

}

void loader::fv_volume ( fv_walk& walk, int32_t blob, uint64_t at, uint64_t length, uint32_t header, int32_t depth ) {

	if ( depth > 12 )
		return;

	walk.volumes++;

	const uint8_t* d = walk.bytes ( blob );
	uint64_t limit = walk.size ( blob );
	uint32_t attributes = image_little32 ( d, limit, at + 0x2C );
	uint8_t empty = ( attributes & 0x800 ) ? 0xFF : 0x00;
	uint64_t start = header;
	uint32_t extension = d [ at + 0x34 ] | static_cast < uint32_t > ( d [ at + 0x35 ] ) << 8;

	if ( extension && extension + 20 <= length )
		start = extension + image_little32 ( d, limit, at + extension + 16 );

	for ( uint64_t pos = ( start + 7 ) & ~7ull; pos + 24 <= length; ) {

		d = walk.bytes ( blob );

		uint64_t here = at + pos;
		bool blank = true;

		for ( int32_t k = 0; k < 24 && blank; k++ )
			blank = d [ here + static_cast < uint64_t > ( k ) ] == empty;

		if ( blank )
			break;

		uint64_t span = d [ here + 20 ] | static_cast < uint64_t > ( d [ here + 21 ] ) << 8 | static_cast < uint64_t > ( d [ here + 22 ] ) << 16;
		uint8_t type = d [ here + 18 ];
		uint8_t flags = d [ here + 19 ];
		uint64_t head = 24;

		if ( ( flags & 0x01 ) || span == 0xFFFFFF ) {

			span = image_little32 ( d, limit, here + 24 ) | static_cast < uint64_t > ( image_little32 ( d, limit, here + 28 ) ) << 32;
			head = 32;

		}

		if ( span < head || pos + span > length )
			break;

		walk.files++;

		if ( type != 0x01 && type != 0xF0 ) {

			base::text name;
			int32_t before = walk.images.count ( );

			fv_sections ( walk, blob, here + head, here + span, depth + 1, name );

			for ( int32_t k = before; k < walk.images.count ( ); k++ ) {

				if ( walk.images [ static_cast < size_t > ( k ) ].name.empty ( ) )
					walk.images [ static_cast < size_t > ( k ) ].name = name;

			}

		}

		pos = ( pos + span + 7 ) & ~7ull;

	}

}

bool loader::fv_scan ( const uint8_t* data, uint64_t size, fv_walk& walk ) {

	walk.file = data;
	walk.file_size = size;

	uint64_t limit = base::min ( size, static_cast < uint64_t > ( 0x4000000 ) );

	for ( uint64_t at = 0; at + 0x48 <= limit; ) {

		uint64_t length = 0;
		uint32_t header = 0;

		if ( fv_valid ( data, size, at, length, header ) ) {

			fv_volume ( walk, -1, at, length, header, 0 );
			at += ( length + 15 ) & ~15ull;

			continue;

		}

		at += 16;

	}

	return walk.volumes > 0;

}

bool loader::uefi_volume_parse ( binary& file ) {

	fv_walk walk;

	if ( !fv_scan ( file.data, file.size, walk ) )
		return false;

	base::list < uint8_t > combined;
	base::list < uint64_t > bases;

	combined.resize ( static_cast < size_t > ( file.size ) );

	for ( uint64_t i = 0; i < file.size; i++ )
		combined [ static_cast < size_t > ( i ) ] = file.data [ i ];

	for ( const base::list < uint8_t >& blob : walk.blobs ) {

		uint64_t at = ( static_cast < uint64_t > ( combined.count ( ) ) + 15 ) & ~15ull;

		bases.push ( at );
		combined.resize ( static_cast < size_t > ( at + blob.count ( ) ) );

		for ( int32_t i = 0; i < blob.count ( ); i++ )
			combined [ static_cast < size_t > ( at ) + static_cast < size_t > ( i ) ] = blob [ static_cast < size_t > ( i ) ];

	}

	base::list < efi_image > images;
	int32_t counts [ 16 ] = { };
	machine kinds [ 16 ] = { };
	int32_t distinct = 0;

	for ( const fv_found& item : walk.images ) {

		efi_image& made = images.emplace ( );
		uint64_t offset = item.blob < 0 ? item.offset : bases [ static_cast < size_t > ( item.blob ) ] + item.offset;

		if ( !efi_image_read ( combined.data ( ), combined.count ( ), offset, item.length, item.te, made ) ) {

			images.pop ( );

			continue;

		}

		made.name = item.name;

		machine arch = efi_machine ( made.machine_code );
		int32_t slot = -1;

		for ( int32_t k = 0; k < distinct; k++ )
			slot = kinds [ k ] == arch ? k : slot;

		if ( slot < 0 && distinct < 16 ) {

			slot = distinct++;
			kinds [ slot ] = arch;

		}

		if ( slot >= 0 )
			counts [ slot ]++;

	}

	machine chosen = machine::UNKNOWN;
	int32_t best = 0;

	for ( int32_t k = 0; k < distinct; k++ ) {

		if ( counts [ k ] > best || ( counts [ k ] == best && kinds [ k ] == machine::X64 ) ) {

			best = counts [ k ];
			chosen = kinds [ k ];

		}

	}

	file.owned = base::move ( combined );
	file.data = file.owned.data ( );
	file.size = static_cast < uint64_t > ( file.owned.count ( ) );
	image_reset ( file, format::UEFI_VOLUME, chosen );
	file.wide_layout = chosen == machine::X64 || chosen == machine::ARM64 || chosen == machine::RISCV || chosen == machine::LOONGARCH;

	base::list < uint64_t > starts;
	base::list < uint64_t > ends;
	uint64_t next = 0x10000000ull;
	int32_t mapped = 0;
	int32_t listed = 0;
	int32_t other = 0;
	base::writer modules;

	for ( const efi_image& image : images ) {

		if ( efi_machine ( image.machine_code ) != chosen ) {

			other++;

			continue;

		}

		uint64_t want = image.base;
		uint64_t span = image.span;
		bool clash = !want || want + span < want;

		for ( int32_t k = 0; k < starts.count ( ) && !clash; k++ )
			clash = want < ends [ static_cast < size_t > ( k ) ] && want + span > starts [ static_cast < size_t > ( k ) ];

		uint64_t address = clash ? next : want;
		uint64_t end = efi_map_image ( file, image, address );

		starts.push ( address );
		ends.push ( address + image.span );

		if ( end > next && end < 0xF0000000ull )
			next = ( end + 0xFFFF ) & ~0xFFFFull;

		if ( listed < 10 && !image.name.empty ( ) )
			modules.add ( listed++ ? L", " : L" " ).add ( image.name.get ( ) );

		mapped++;

	}

	if ( !file.mappings.empty ( ) )
		base::sort ( file.mappings.data ( ), file.mappings.count ( ), [ ] ( const mapping& a, const mapping& b ) { return a.address < b.address; } );

	base::sort ( file.functions.data ( ), file.functions.count ( ), [ ] ( const symbol& a, const symbol& b ) { return a.address < b.address; } );
	base::sort ( file.sections.data ( ), file.sections.count ( ), [ ] ( const section& a, const section& b ) { return a.address < b.address; } );

	if ( !file.sections.empty ( ) ) {

		uint64_t low = ~0ull;

		for ( const section& item : file.sections )
			low = base::min ( low, item.address );

		file.base = low;

		section head;

		base::copy_text ( L"HEADER", head.name, 32 );
		head.address = low;
		head.type = kind::HEADER;
		head.read = true;
		file.sections.insert ( 0, head );

	}

	base::writer line;

	line.add ( L"UEFI firmware: " ).number ( walk.volumes ).add ( walk.volumes == 1 ? L" volume, " : L" volumes, " ).number ( walk.files ).add ( walk.files == 1 ? L" file, " : L" files, " ).number ( mapped ).add ( mapped == 1 ? L" image" : L" images" ).add ( L" mapped" );

	if ( walk.unpacked )
		line.add ( L", " ).number ( walk.unpacked ).add ( L" LZMA sections unpacked" );

	line.add ( L"." );
	file.notes.push ( base::text ( line.text ( ) ) );

	if ( modules.text ( ) [ 0 ] )
		file.notes.push ( base::text ( base::writer ( ).add ( L"Modules:" ).add ( modules.text ( ) ).add ( mapped > 10 ? L", ..." : L"." ).text ( ) ) );

	if ( other )
		file.notes.push ( base::text ( base::writer ( ).number ( other ).add ( other == 1 ? L" image for another processor was left out." : L" images for other processors were left out." ).text ( ) ) );

	if ( walk.skipped )
		file.notes.push ( base::text ( base::writer ( ).number ( walk.skipped ).add ( walk.skipped == 1 ? L" section uses a compression Plumb can't unpack yet." : L" sections use a compression Plumb can't unpack yet." ).text ( ) ) );

	return true;

}

bool loader::uefi_te_parse ( binary& file ) {

	efi_image image;

	if ( file.size < 40 || file.data [ 0 ] != 'V' || file.data [ 1 ] != 'Z' || !efi_image_read ( file.data, file.size, 0, file.size, true, image ) )
		return false;

	machine arch = efi_machine ( image.machine_code );

	image_reset ( file, format::UEFI_TE, arch );
	file.wide_layout = arch == machine::X64 || arch == machine::ARM64;
	image.name.set ( L"te" );
	efi_map_image ( file, image, image.base );
	file.base = image.base;
	file.entry = image.base + image.entry;

	if ( !file.functions.empty ( ) ) {

		file.functions.back ( ).name.set ( L"_ModuleEntryPoint" );
		file.functions.back ( ).type = symbol_kind::ENTRY;

	}

	const wchar_t* kind_text = efi_subsystem ( image.subsystem );

	file.notes.push ( base::text ( base::writer ( ).add ( L"UEFI terse executable" ).add ( kind_text ? L", " : L"" ).add ( kind_text ? kind_text : L"" ).add ( L", image base 0x" ).hex ( image.base ).add ( L"." ).text ( ) ) );

	return true;

}