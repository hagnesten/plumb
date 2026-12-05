#include "loader/pe_resources/pe_resources.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

const wchar_t* const loader::resource_type_names [ 25 ] = { L"", L"Cursor", L"Bitmap", L"Icon", L"Menu", L"Dialog", L"String table", L"Font directory", L"Font", L"Accelerators", L"Raw data", L"Message table", L"Cursor group", L"", L"Icon group", L"", L"Version", L"Dialog include", L"", L"Plug and play", L"VxD", L"Animated cursor", L"Animated icon", L"HTML", L"Manifest" };

bool loader::open_pe ( const uint8_t* data, uint64_t size, pe_view& out ) {

	out = pe_view ( );

	if ( !data || size < 0x40 || data [ 0 ] != 'M' || data [ 1 ] != 'Z' )
		return false;

	uint32_t pe = static_cast < uint32_t > ( data [ 0x3C ] | ( data [ 0x3D ] << 8 ) | ( data [ 0x3E ] << 16 ) | ( data [ 0x3F ] << 24 ) );

	if ( static_cast < uint64_t > ( pe ) + 24 > size || data [ pe ] != 'P' || data [ pe + 1 ] != 'E' || data [ pe + 2 ] || data [ pe + 3 ] )
		return false;

	auto u16 = [ & ] ( uint64_t at ) {

		return at + 2 <= size ? static_cast < uint32_t > ( data [ at ] | ( data [ at + 1 ] << 8 ) ) : 0u;

	};

	auto u32 = [ & ] ( uint64_t at ) {

		return at + 4 <= size ? static_cast < uint32_t > ( data [ at ] | ( data [ at + 1 ] << 8 ) | ( data [ at + 2 ] << 16 ) | ( data [ at + 3 ] << 24 ) ) : 0u;

	};

	uint32_t optional = pe + 24;
	uint32_t magic = u16 ( optional );

	if ( magic != 0x10B && magic != 0x20B )
		return false;

	out.data = data;
	out.size = size;
	out.machine = static_cast < uint16_t > ( u16 ( pe + 4 ) );
	out.sections = static_cast < int32_t > ( u16 ( pe + 6 ) );
	out.wide = magic == 0x20B;
	out.sections_at = optional + u16 ( pe + 20 );

	uint32_t count_at = optional + ( out.wide ? 108 : 92 );
	uint32_t directories = optional + ( out.wide ? 112 : 96 );

	if ( u32 ( count_at ) > 2 ) {

		out.resource_rva = u32 ( directories + 16 );
		out.resource_size = u32 ( directories + 20 );

	}

	return true;

}

bool loader::rva_offset ( const pe_view& view, uint32_t rva, uint64_t& offset ) {

	for ( int32_t i = 0; i < view.sections && i < 96; i++ ) {

		uint64_t at = view.sections_at + static_cast < uint64_t > ( i ) * 40;

		if ( at + 40 > view.size )
			return false;

		const uint8_t* s = view.data + at;
		uint32_t virtual_size = static_cast < uint32_t > ( s [ 8 ] | ( s [ 9 ] << 8 ) | ( s [ 10 ] << 16 ) | ( s [ 11 ] << 24 ) );
		uint32_t address = static_cast < uint32_t > ( s [ 12 ] | ( s [ 13 ] << 8 ) | ( s [ 14 ] << 16 ) | ( s [ 15 ] << 24 ) );
		uint32_t raw_size = static_cast < uint32_t > ( s [ 16 ] | ( s [ 17 ] << 8 ) | ( s [ 18 ] << 16 ) | ( s [ 19 ] << 24 ) );
		uint32_t raw_at = static_cast < uint32_t > ( s [ 20 ] | ( s [ 21 ] << 8 ) | ( s [ 22 ] << 16 ) | ( s [ 23 ] << 24 ) );
		uint32_t span = virtual_size > raw_size ? virtual_size : raw_size;

		if ( rva >= address && rva - address < span && rva - address < raw_size ) {

			offset = static_cast < uint64_t > ( raw_at ) + ( rva - address );

			return offset < view.size;

		}

	}

	return false;

}

int32_t loader::list_resources ( const pe_view& view, base::list < resource_entry >& out ) {

	out.clear ( );

	uint64_t root = 0;

	if ( !view.resource_rva || !rva_offset ( view, view.resource_rva, root ) )
		return 0;

	auto u16 = [ & ] ( uint64_t at ) {

		return at + 2 <= view.size ? static_cast < uint32_t > ( view.data [ at ] | ( view.data [ at + 1 ] << 8 ) ) : 0u;

	};

	auto u32 = [ & ] ( uint64_t at ) {

		return at + 4 <= view.size ? static_cast < uint32_t > ( view.data [ at ] | ( view.data [ at + 1 ] << 8 ) | ( view.data [ at + 2 ] << 16 ) | ( view.data [ at + 3 ] << 24 ) ) : 0u;

	};

	auto read_name = [ & ] ( uint32_t raw, uint32_t& id, base::text& name ) {

		id = 0;
		name.set ( L"" );

		if ( !( raw & 0x80000000u ) ) {

			id = raw & 0xFFFF;

			return;

		}

		uint64_t at = root + ( raw & 0x7FFFFFFFu );
		uint32_t length = u16 ( at );
		wchar_t text [ 128 ];
		uint32_t k = 0;

		for ( ; k < length && k < 127; k++ )
			text [ k ] = static_cast < wchar_t > ( u16 ( at + 2 + k * 2 ) );

		text [ k ] = 0;
		name.set ( text );

	};

	auto entries_of = [ & ] ( uint64_t directory, int32_t& count ) {

		count = static_cast < int32_t > ( u16 ( directory + 12 ) + u16 ( directory + 14 ) );

		if ( count > 4096 )
			count = 4096;

		return directory + 16;

	};

	int32_t types = 0;
	uint64_t type_list = entries_of ( root, types );

	for ( int32_t t = 0; t < types; t++ ) {

		uint64_t type_entry = type_list + static_cast < uint64_t > ( t ) * 8;
		uint32_t type_raw = u32 ( type_entry );
		uint32_t type_child = u32 ( type_entry + 4 );

		if ( !( type_child & 0x80000000u ) )
			continue;

		uint32_t type_id = 0;
		base::text type_name;

		read_name ( type_raw, type_id, type_name );

		int32_t names = 0;
		uint64_t name_list = entries_of ( root + ( type_child & 0x7FFFFFFFu ), names );

		for ( int32_t n = 0; n < names; n++ ) {

			uint64_t name_entry = name_list + static_cast < uint64_t > ( n ) * 8;
			uint32_t name_child = u32 ( name_entry + 4 );

			if ( !( name_child & 0x80000000u ) )
				continue;

			uint32_t id = 0;
			base::text name;

			read_name ( u32 ( name_entry ), id, name );

			int32_t languages = 0;
			uint64_t language_list = entries_of ( root + ( name_child & 0x7FFFFFFFu ), languages );

			for ( int32_t l = 0; l < languages && out.count ( ) < 65536; l++ ) {

				uint64_t language_entry = language_list + static_cast < uint64_t > ( l ) * 8;
				uint32_t leaf = u32 ( language_entry + 4 );

				if ( leaf & 0x80000000u )
					continue;

				resource_entry& made = out.emplace ( );
				uint64_t data_entry = root + leaf;

				made.type = type_id;
				made.type_name.set ( type_name.get ( ) );
				made.id = id;
				made.name.set ( name.get ( ) );
				made.language = u32 ( language_entry ) & 0xFFFF;
				made.rva = u32 ( data_entry );
				made.size = u32 ( data_entry + 4 );
				made.mapped = rva_offset ( view, made.rva, made.offset ) && made.offset + made.size <= view.size;

			}

		}

	}

	return out.count ( );

}

void loader::resource_label ( const resource_entry& entry, base::text& out ) {

	base::writer line;

	if ( !entry.type_name.empty ( ) )
		line.add ( entry.type_name.get ( ) );
	else if ( entry.type < 25 && resource_type_names [ entry.type ] [ 0 ] )
		line.add ( resource_type_names [ entry.type ] );
	else
		line.add ( L"Type " ).number ( entry.type );

	line.add ( L" " );

	if ( !entry.name.empty ( ) )
		line.add ( entry.name.get ( ) );
	else
		line.add ( L"#" ).number ( entry.id );

	out.set ( line.text ( ) );

}

const loader::resource_entry* loader::find_resource ( const base::list < resource_entry >& entries, uint32_t type, uint32_t id ) {

	for ( const resource_entry& item : entries ) {

		if ( item.type == type && item.type_name.empty ( ) && ( !id || ( item.name.empty ( ) && item.id == id ) ) && item.mapped )
			return &item;

	}

	return nullptr;

}

bool loader::best_icon ( const pe_view& view, const base::list < resource_entry >& entries, int32_t want, picture& out ) {

	const resource_entry* group = find_resource ( entries, 14, 0 );

	if ( !group || group->size < 6 )
		return false;

	const uint8_t* at = view.data + group->offset;
	uint32_t count = static_cast < uint32_t > ( at [ 4 ] | ( at [ 5 ] << 8 ) );
	int32_t best = -1;
	int32_t best_size = 0;
	int32_t best_bits = 0;

	for ( uint32_t i = 0; i < count && 6 + ( i + 1 ) * 14 <= group->size; i++ ) {

		const uint8_t* entry = at + 6 + i * 14;
		int32_t edge = entry [ 0 ] ? entry [ 0 ] : 256;
		int32_t bits = entry [ 6 ] | ( entry [ 7 ] << 8 );
		bool better = false;

		if ( best < 0 )
			better = true;
		else if ( ( edge >= want ) != ( best_size >= want ) )
			better = edge >= want;
		else if ( edge != best_size )
			better = edge >= want ? edge < best_size : edge > best_size;
		else
			better = bits > best_bits;

		if ( better ) {

			best = static_cast < int32_t > ( entry [ 12 ] | ( entry [ 13 ] << 8 ) );
			best_size = edge;
			best_bits = bits;

		}

	}

	const resource_entry* image = best >= 0 ? find_resource ( entries, 3, static_cast < uint32_t > ( best ) ) : nullptr;

	return image && decode_icon_image ( view.data + image->offset, image->size, out );

}

bool loader::read_version ( const pe_view& view, const base::list < resource_entry >& entries, version_data& out ) {

	out = version_data ( );

	const resource_entry* item = find_resource ( entries, 16, 0 );

	if ( !item || item->size < 6 )
		return false;

	const uint8_t* base_at = view.data + item->offset;
	uint32_t total = item->size;

	auto u16 = [ & ] ( uint32_t at ) {

		return at + 2 <= total ? static_cast < uint32_t > ( base_at [ at ] | ( base_at [ at + 1 ] << 8 ) ) : 0u;

	};

	auto u32 = [ & ] ( uint32_t at ) {

		return at + 4 <= total ? static_cast < uint32_t > ( u16 ( at ) | ( u16 ( at + 2 ) << 16 ) ) : 0u;

	};

	auto key_at = [ & ] ( uint32_t at, wchar_t* key, int32_t room, uint32_t& after ) {

		int32_t k = 0;
		uint32_t p = at;

		while ( p + 2 <= total && u16 ( p ) ) {

			if ( k < room - 1 )
				key [ k++ ] = static_cast < wchar_t > ( u16 ( p ) );

			p += 2;

		}

		key [ k ] = 0;
		after = ( p + 2 + 3 ) & ~3u;

	};

	auto walk = [ & ] ( auto& self, uint32_t at, uint32_t end, int32_t depth, bool strings ) -> void {

		while ( at + 6 <= end && depth < 6 ) {

			uint32_t length = u16 ( at );
			uint32_t value_length = u16 ( at + 2 );
			uint32_t type = u16 ( at + 4 );

			if ( length < 6 || at + length > end )
				return;

			wchar_t key [ 96 ];
			uint32_t value_at = 0;

			key_at ( at + 6, key, 96, value_at );

			uint32_t value_bytes = type == 1 ? value_length * 2 : value_length;
			uint32_t children = ( value_at + value_bytes + 3 ) & ~3u;

			if ( depth == 0 && value_length >= 52 && u32 ( value_at ) == 0xFEEF04BDu ) {

				out.fixed = true;
				out.file [ 0 ] = static_cast < uint16_t > ( u16 ( value_at + 10 ) );
				out.file [ 1 ] = static_cast < uint16_t > ( u16 ( value_at + 8 ) );
				out.file [ 2 ] = static_cast < uint16_t > ( u16 ( value_at + 14 ) );
				out.file [ 3 ] = static_cast < uint16_t > ( u16 ( value_at + 12 ) );
				out.product [ 0 ] = static_cast < uint16_t > ( u16 ( value_at + 18 ) );
				out.product [ 1 ] = static_cast < uint16_t > ( u16 ( value_at + 16 ) );
				out.product [ 2 ] = static_cast < uint16_t > ( u16 ( value_at + 22 ) );
				out.product [ 3 ] = static_cast < uint16_t > ( u16 ( value_at + 20 ) );

			}

			if ( strings && depth == 3 ) {

				wchar_t value [ 512 ];
				uint32_t k = 0;

				for ( ; k < value_length && k < 511 && value_at + k * 2 + 2 <= at + length; k++ ) {

					wchar_t c = static_cast < wchar_t > ( u16 ( value_at + k * 2 ) );

					if ( !c )
						break;

					value [ k ] = c;

				}

				value [ k ] = 0;
				out.keys.emplace ( ).set ( key );
				out.values.emplace ( ).set ( value );

			} else if ( depth < 3 )
				self ( self, children, at + length, depth + 1, strings || base::same_text ( key, L"StringFileInfo" ) );

			at = ( at + length + 3 ) & ~3u;

		}

	};

	walk ( walk, 0, total, 0, false );

	return out.fixed || !out.keys.empty ( );

}

bool loader::read_manifest ( const pe_view& view, const base::list < resource_entry >& entries, base::list < char >& out ) {

	out.clear ( );

	const resource_entry* item = find_resource ( entries, 24, 0 );

	if ( !item )
		return false;

	for ( uint32_t i = 0; i < item->size; i++ )
		out.push ( static_cast < char > ( view.data [ item->offset + i ] ) );

	return true;

}

void loader::version_text ( const uint16_t* parts, base::text& out ) {

	base::writer line;

	line.number ( parts [ 0 ] ).add ( L"." ).number ( parts [ 1 ] ).add ( L"." ).number ( parts [ 2 ] ).add ( L"." ).number ( parts [ 3 ] );
	out.set ( line.text ( ) );

}

bool loader::version_value ( const version_data& data, const wchar_t* key, base::text& out ) {

	for ( int32_t i = 0; i < data.keys.count ( ); i++ ) {

		if ( base::same_text ( data.keys [ static_cast < size_t > ( i ) ].get ( ), key ) ) {

			out.set ( data.values [ static_cast < size_t > ( i ) ].get ( ) );

			return true;

		}

	}

	return false;

}
