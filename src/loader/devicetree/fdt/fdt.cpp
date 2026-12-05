#include "loader/devicetree/fdt/fdt.h"
#include "loader/firmware/images/images.h"
#include "loader/uboot/image/image.h"
#include "loader/kernel/unpack/unpack.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"

bool loader::fdt_header ( const uint8_t* data, uint64_t size, fdt_info& out ) {

	out = fdt_info ( );

	if ( size < 40 || image_big32 ( data, size, 0 ) != 0xD00DFEEDu )
		return false;

	out.total = image_big32 ( data, size, 4 );
	out.structure = image_big32 ( data, size, 8 );
	out.strings = image_big32 ( data, size, 12 );
	out.reserved = image_big32 ( data, size, 16 );
	out.version = image_big32 ( data, size, 20 );
	out.strings_size = image_big32 ( data, size, 32 );
	out.structure_size = out.version >= 17 ? image_big32 ( data, size, 36 ) : out.total - out.structure;

	return out.total <= size && out.total >= 40 && out.structure < out.total && out.strings < out.total && out.structure + static_cast < uint64_t > ( out.structure_size ) <= out.total && out.strings + static_cast < uint64_t > ( out.strings_size ) <= out.total && out.version >= 16;

}

bool loader::fdt_walk ( const uint8_t* data, uint64_t size, const fdt_info& info, fdt_tree& out ) {

	base::list < int32_t > depth_lengths;
	wchar_t path [ 1024 ];
	int32_t length = 0;
	uint64_t at = info.structure;
	uint64_t end = info.structure + static_cast < uint64_t > ( info.structure_size );

	path [ 0 ] = 0;

	while ( at + 4 <= end ) {

		uint32_t token = image_big32 ( data, size, at );

		at += 4;

		if ( token == 1 ) {

			uint64_t name = at;

			while ( at < end && data [ at ] )
				at++;

			depth_lengths.push ( length );

			if ( !length )
				path [ length++ ] = L'/';
			else {

				if ( length > 1 && length < 1023 )
					path [ length++ ] = L'/';

				for ( uint64_t k = name; k < at && length < 1023; k++ )
					path [ length++ ] = static_cast < wchar_t > ( data [ k ] );

			}

			path [ length ] = 0;
			out.nodes.push ( base::text ( path ) );
			out.node_offsets.push ( name );
			at = ( at + 1 + 3 ) & ~3ull;

		} else if ( token == 2 ) {

			if ( depth_lengths.empty ( ) )
				return false;

			length = depth_lengths.back ( );
			depth_lengths.pop ( );
			path [ length ] = 0;

		} else if ( token == 3 ) {

			uint32_t value_length = image_big32 ( data, size, at );
			uint32_t name_offset = image_big32 ( data, size, at + 4 );
			uint64_t value = at + 8;

			if ( value + value_length > end || name_offset >= info.strings_size )
				return false;

			fdt_property& made = out.properties.emplace ( );
			wchar_t name [ 128 ];
			int32_t n = 0;

			for ( uint64_t k = info.strings + name_offset; k < size && data [ k ] && n < 127; k++ )
				name [ n++ ] = static_cast < wchar_t > ( data [ k ] );

			name [ n ] = 0;
			made.path.set ( length ? path : L"/" );
			made.name.set ( name );
			made.value = value;
			made.length = value_length;
			at = ( value + value_length + 3 ) & ~3ull;

		} else if ( token == 4 ) {

			continue;

		} else if ( token == 9 )
			return depth_lengths.empty ( );
		else
			return false;

	}

	return false;

}

const loader::fdt_property* loader::fdt_find ( const fdt_tree& tree, const wchar_t* path, const wchar_t* name ) {

	for ( const fdt_property& item : tree.properties ) {

		if ( base::same_text ( item.path.get ( ), path ) && base::same_text ( item.name.get ( ), name ) )
			return &item;

	}

	return nullptr;

}

bool loader::fdt_text ( const uint8_t* data, uint64_t size, const fdt_property* item, wchar_t* out, int32_t room ) {

	out [ 0 ] = 0;

	if ( !item || !item->length || item->value + item->length > size )
		return false;

	int32_t n = 0;

	for ( uint32_t k = 0; k < item->length && n < room - 1; k++ ) {

		uint8_t c = data [ item->value + k ];

		if ( !c ) {

			if ( k + 1 < item->length && n < room - 3 ) {

				out [ n++ ] = L',';
				out [ n++ ] = L' ';

			}

			continue;

		}

		if ( c < 0x20 || c > 0x7E )
			return false;

		out [ n++ ] = static_cast < wchar_t > ( c );

	}

	out [ n ] = 0;

	return n > 0;

}

bool loader::fdt_number ( const uint8_t* data, uint64_t size, const fdt_property* item, uint64_t& out ) {

	out = 0;

	if ( !item || ( item->length != 4 && item->length != 8 ) || item->value + item->length > size )
		return false;

	out = image_big32 ( data, size, item->value );

	if ( item->length == 8 )
		out = ( out << 32 ) | image_big32 ( data, size, item->value + 4 );

	return true;

}

bool loader::fdt_parse ( binary& file ) {

	fdt_info info;
	fdt_tree tree;

	if ( !fdt_header ( file.data, file.size, info ) || !fdt_walk ( file.data, file.size, info, tree ) )
		return false;

	wchar_t model [ 256 ];
	wchar_t compatible [ 256 ];
	wchar_t text [ 256 ];
	bool fit = false;

	fdt_text ( file.data, file.size, fdt_find ( tree, L"/", L"model" ), model, 256 );
	fdt_text ( file.data, file.size, fdt_find ( tree, L"/", L"compatible" ), compatible, 256 );

	for ( const base::text& node : tree.nodes )
		fit = fit || base::same_text ( node.get ( ), L"/images" );

	machine arch = machine::UNKNOWN;
	uint64_t load = 0;
	uint64_t entry = 0;
	const fdt_property* payload = nullptr;
	const wchar_t* payload_path = nullptr;

	if ( fit ) {

		for ( const base::text& node : tree.nodes ) {

			const wchar_t* path = node.get ( );

			if ( !base::starts_with ( path, base::text_length ( path ), L"/images/" ) )
				continue;

			if ( !fdt_text ( file.data, file.size, fdt_find ( tree, path, L"type" ), text, 256 ) || !( base::same_text ( text, L"kernel" ) || base::same_text ( text, L"firmware" ) || base::same_text ( text, L"standalone" ) ) )
				continue;

			payload = fdt_find ( tree, path, L"data" );
			payload_path = path;
			fdt_number ( file.data, file.size, fdt_find ( tree, path, L"load" ), load );
			fdt_number ( file.data, file.size, fdt_find ( tree, path, L"entry" ), entry );

			if ( fdt_text ( file.data, file.size, fdt_find ( tree, path, L"arch" ), text, 256 ) ) {

				static const wchar_t* const names [ 7 ] = { L"arm", L"arm64", L"x86", L"x86_64", L"riscv", L"mips", L"powerpc" };
				static const uint8_t codes [ 7 ] = { 2, 22, 3, 24, 26, 5, 7 };

				for ( int32_t k = 0; k < 7; k++ ) {

					if ( base::same_text ( text, names [ k ] ) ) {

						bool big = false;
						bool wide = false;

						arch = uboot_machine ( codes [ k ], big, wide );

					}

				}

			}

			break;

		}

	}

	uint64_t data_at = payload ? payload->value : 0;
	uint64_t data_length = payload ? payload->length : 0;
	bool compressed = false;

	if ( payload && fdt_text ( file.data, file.size, fdt_find ( tree, payload_path, L"compression" ), text, 256 ) && base::same_text ( text, L"gzip" ) ) {

		base::list < uint8_t > out;

		if ( gzip_member ( file.data + data_at, data_length, out ) ) {

			base::list < uint8_t > combined;
			uint64_t at = ( file.size + 15 ) & ~15ull;

			combined.resize ( static_cast < size_t > ( at + out.count ( ) ) );

			for ( uint64_t i = 0; i < file.size; i++ )
				combined [ static_cast < size_t > ( i ) ] = file.data [ i ];

			for ( int32_t i = 0; i < out.count ( ); i++ )
				combined [ static_cast < size_t > ( at ) + static_cast < size_t > ( i ) ] = out [ static_cast < size_t > ( i ) ];

			file.owned = base::move ( combined );
			file.data = file.owned.data ( );
			file.size = static_cast < uint64_t > ( file.owned.count ( ) );
			data_at = at;
			data_length = static_cast < uint64_t > ( out.count ( ) );
			compressed = true;

		}

	}

	image_reset ( file, format::DEVICE_TREE, payload ? arch : machine::UNKNOWN );
	file.wide_layout = arch == machine::ARM64 || arch == machine::X64 || arch == machine::RISCV;
	file.big_layout = false;
	image_section ( file, L"fdt", 0, 0, info.total, info.total, kind::CONSTANT );
	file.sections.back ( ).write = false;

	for ( int32_t i = 0; i < tree.nodes.count ( ); i++ ) {

		symbol& made = file.labels.emplace ( );

		made.name = tree.nodes [ static_cast < size_t > ( i ) ];
		made.address = tree.node_offsets [ static_cast < size_t > ( i ) ];
		made.type = symbol_kind::DEBUG;

	}

	for ( const fdt_property& item : tree.properties ) {

		symbol& made = file.labels.emplace ( );
		base::writer label;

		label.add ( item.path.get ( ) ).add ( base::same_text ( item.path.get ( ), L"/" ) ? L"" : L"/" ).add ( item.name.get ( ) );
		made.name.set ( label.text ( ) );
		made.address = item.value;
		made.type = symbol_kind::DEBUG;

	}

	if ( payload && data_length ) {

		uint64_t address = load ? load : 0x10000000ull;

		image_section ( file, L"payload", address, data_at, data_length, data_length, arch != machine::UNKNOWN ? kind::CODE : kind::DATA );

		if ( arch != machine::UNKNOWN )
			image_symbol ( file, L"start", entry >= address && entry < address + data_length ? entry : address, true );

	}

	base::sort ( file.labels.data ( ), file.labels.count ( ), [ ] ( const symbol& a, const symbol& b ) { return a.address < b.address; } );

	base::writer line;

	line.add ( L"Device tree" ).add ( fit ? L" (FIT image)" : L"" ).add ( L", version " ).number ( info.version ).add ( L", " ).number ( tree.nodes.count ( ) ).add ( L" nodes, " ).number ( tree.properties.count ( ) ).add ( L" properties" );

	if ( model [ 0 ] )
		line.add ( L", model \"" ).add ( model ).add ( L"\"" );

	if ( compatible [ 0 ] )
		line.add ( L", compatible " ).add ( compatible );

	line.add ( L"." );
	file.notes.push ( base::text ( line.text ( ) ) );

	if ( payload )
		file.notes.push ( base::text ( base::writer ( ).add ( L"FIT payload " ).add ( payload_path ).add ( compressed ? L" (gzip, unpacked)" : L"" ).add ( L" mapped at 0x" ).hex ( load ).add ( L", entry 0x" ).hex ( entry ).add ( L"." ).text ( ) ) );

	return true;

}