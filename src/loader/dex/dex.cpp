#include "loader/dex/dex.h"
#include "loader/jvm/archive/archive.h"
#include "base/inflate/inflate.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"

const wchar_t loader::dex_hex_digits [ 17 ] = L"0123456789abcdef";

const wchar_t* const loader::dex_handle_kinds [ 9 ] = { L"static-put", L"static-get", L"instance-put", L"instance-get", L"invoke-static", L"invoke-instance", L"invoke-constructor", L"invoke-direct", L"invoke-interface" };

uint64_t loader::dex_text_hash ( const base::writer& text ) {

	uint64_t hash = 0xCBF29CE484222325ull;

	for ( int32_t i = 0; i < text.size ( ); i++ )
		hash = ( hash ^ static_cast < uint64_t > ( text.text ( ) [ i ] ) ) * 0x100000001B3ull;

	return hash;

}

void loader::dex_set_name ( section& item, const wchar_t* prefix, const wchar_t* text ) {

	int32_t at = 0;

	for ( int32_t i = 0; prefix && prefix [ i ] && at < 31; i++ )
		item.name [ at++ ] = prefix [ i ];

	for ( int32_t i = 0; text [ i ] && at < 31; i++ )
		item.name [ at++ ] = text [ i ];

	item.name [ at ] = 0;

}

void loader::dex_put_escaped ( base::writer& out, wchar_t value ) {

	switch ( value ) {

		case L'\n':
			out.add ( L"\\n" );
			return;

		case L'\r':
			out.add ( L"\\r" );
			return;

		case L'\t':
			out.add ( L"\\t" );
			return;

		case L'"':
			out.add ( L"\\\"" );
			return;

		case L'\\':
			out.add ( L"\\\\" );
			return;

		default:
			break;

	}

	if ( value < 0x20 || value == 0x7F || ( value >= 0xD800 && value < 0xE000 ) ) {

		out.add ( L"\\u" );

		for ( int32_t i = 3; i >= 0; i-- )
			out.add ( dex_hex_digits [ ( value >> ( i * 4 ) ) & 15 ] );

		return;

	}

	out.add ( value );

}

uint64_t loader::dex_region_end ( const base::list < dex_region >& regions, int32_t index, uint64_t size ) {

	uint32_t start = regions [ static_cast < size_t > ( index ) ].offset;

	for ( int32_t k = index + 1; k < regions.count ( ); k++ ) {

		if ( regions [ static_cast < size_t > ( k ) ].offset > start )
			return regions [ static_cast < size_t > ( k ) ].offset;

	}

	return size;

}

bool loader::dex_classes_name ( const uint8_t* data, const jvm::zip_entry& item, uint32_t& order ) {

	const char* name = reinterpret_cast < const char* > ( data + item.name );
	uint32_t length = item.name_length;

	if ( length < 11 || name [ 0 ] != 'c' || name [ 1 ] != 'l' || name [ 2 ] != 'a' || name [ 3 ] != 's' || name [ 4 ] != 's' || name [ 5 ] != 'e' || name [ 6 ] != 's' )
		return false;

	if ( name [ length - 4 ] != '.' || name [ length - 3 ] != 'd' || name [ length - 2 ] != 'e' || name [ length - 1 ] != 'x' )
		return false;

	order = 1;

	if ( length == 11 )
		return true;

	uint32_t value = 0;

	for ( uint32_t i = 7; i < length - 4; i++ ) {

		if ( name [ i ] < '0' || name [ i ] > '9' || value > 100000 )
			return false;

		value = value * 10 + static_cast < uint32_t > ( name [ i ] - '0' );

	}

	order = value;

	return value >= 2;

}

void loader::dex_add_label ( binary& file, uint64_t address, const base::writer& text ) {

	symbol& made = file.labels.emplace ( );

	made.name.set ( text.text ( ) );
	made.address = address;
	made.type = symbol_kind::DEBUG;

}

uint64_t loader::dex_method_tail ( const binary& file, const dex_part& part, uint64_t code, uint32_t units, uint32_t tries, uint64_t end ) {

	dex_cursor walk;

	walk.data = file.data + part.offset;
	walk.size = part.size;
	walk.at = code + 16 + units * 2ull + ( ( units & 1 ) ? 2 : 0 ) + tries * 8ull;

	uint32_t lists = walk.uleb ( );

	for ( uint32_t h = 0; h < lists && h < 0x10000 && !walk.failed; h++ ) {

		int32_t count = walk.sleb ( );
		int32_t typed = count < 0 ? -count : count;

		for ( int32_t k = 0; k < typed && !walk.failed; k++ ) {

			walk.uleb ( );
			walk.uleb ( );

		}

		if ( count <= 0 )
			walk.uleb ( );

	}

	return !walk.failed && walk.at <= part.size ? part.offset + walk.at : end;

}

void loader::dex_read_regions ( binary& file, dex_part& part, bool prefixed ) {

	base::list < dex_region > regions;
	uint64_t size = part.size;
	uint32_t map_count = part.map && part.map + 4 <= size ? dex_u32 ( part, part.map ) : 0;

	if ( map_count > 64 || static_cast < uint64_t > ( part.map ) + 4 + map_count * 12ull > size )
		map_count = 0;

	for ( uint32_t i = 0; i < map_count; i++ ) {

		uint64_t at = part.map + 4 + i * 12ull;
		dex_region& item = regions.emplace ( );

		item.type = dex_u16 ( part, at );
		item.count = dex_u32 ( part, at + 4 );
		item.offset = dex_u32 ( part, at + 8 );

		if ( item.type == 0x0007 ) {

			part.call_site_count = item.count;
			part.call_site_ids = item.offset;

		} else if ( item.type == 0x0008 ) {

			part.handle_count = item.count;
			part.handles = item.offset;

		}

	}

	if ( regions.empty ( ) ) {

		dex_region& head = regions.emplace ( );

		head.type = 0;
		head.count = 1;

	}

	base::sort ( regions.data ( ), regions.count ( ), [ ] ( const dex_region& a, const dex_region& b ) { return a.offset < b.offset; } );

	wchar_t prefix [ 16 ];
	base::writer lead;

	if ( prefixed )
		lead.add ( L"dex" ).number ( part.index + 1 ).add ( L"." );

	base::copy_text ( lead.text ( ), prefix, 16 );

	for ( int32_t i = 0; i < regions.count ( ); i++ ) {

		const dex_region& item = regions [ static_cast < size_t > ( i ) ];
		uint64_t end = dex_region_end ( regions, i, size );

		if ( item.offset >= size || end <= item.offset )
			continue;

		section& made = file.sections.emplace ( );

		dex_set_name ( made, prefix, dex_region_name ( item.type ) );
		made.address = part.offset + item.offset;
		made.offset = part.offset + item.offset;
		made.size = end - item.offset;
		made.raw = made.size;
		made.read = true;
		made.type = item.type == 0 ? kind::HEADER : ( item.type == 0x2001 ? kind::CODE : ( item.type == 0x2002 ? kind::CONSTANT : kind::DATA ) );
		made.execute = item.type == 0x2001;

		if ( file.sections.count ( ) == 1 && made.type != kind::HEADER )
			made.type = kind::HEADER;

	}

}

void loader::dex_read_names ( binary& file, const dex_part& part ) {

	for ( uint32_t i = 0; i < part.string_count; i++ ) {

		uint32_t length = 0;
		uint64_t at = dex_string_address ( part, i, &length );

		if ( !at )
			continue;

		found_string& item = file.strings.emplace ( );

		item.offset = at;
		item.length = length;

	}

	for ( uint32_t i = 0; i < part.type_count; i++ ) {

		base::writer text;

		dex_type ( part, i, text );
		dex_add_label ( file, part.offset + part.type_ids + i * 4ull, text );

	}

	for ( uint32_t i = 0; i < part.proto_count; i++ ) {

		base::writer text;

		dex_proto ( part, i, text );
		dex_add_label ( file, part.offset + part.proto_ids + i * 12ull, text );

	}

	for ( uint32_t i = 0; i < part.field_count; i++ ) {

		base::writer text;

		dex_field ( part, i, text );
		dex_add_label ( file, part.offset + part.field_ids + i * 8ull, text );

	}

	for ( uint32_t i = 0; i < part.method_count; i++ ) {

		base::writer text;

		dex_method_text ( part, i, text );
		dex_add_label ( file, part.offset + part.method_ids + i * 8ull, text );

	}

}

void loader::dex_read_classes ( binary& file, dex_image& image, const dex_part& part ) {

	uint64_t size = part.size;

	for ( uint32_t c = 0; c < part.class_count; c++ ) {

		uint64_t def = part.class_defs + c * 32ull;
		uint32_t class_index = dex_u32 ( part, def );
		uint32_t data_off = dex_u32 ( part, def + 24 );
		base::writer text;

		dex_type ( part, class_index, text );
		dex_add_label ( file, part.offset + def, text );
		image.classes++;

		if ( !data_off || data_off >= size )
			continue;

		dex_cursor r;

		r.data = file.data + part.offset;
		r.size = size;
		r.at = data_off;

		uint32_t statics = r.uleb ( );
		uint32_t instances = r.uleb ( );
		uint32_t directs = r.uleb ( );
		uint32_t virtuals = r.uleb ( );

		image.fields += statics + instances;

		for ( uint32_t f = 0; f < statics + instances && !r.failed; f++ ) {

			r.uleb ( );
			r.uleb ( );

		}

		uint32_t method = 0;

		for ( uint32_t m = 0; m < directs + virtuals && !r.failed; m++ ) {

			if ( m == directs )
				method = 0;

			method += r.uleb ( );

			uint32_t access = r.uleb ( );
			uint32_t code = r.uleb ( );

			if ( r.failed || !code || static_cast < uint64_t > ( code ) + 16 > size || method >= part.method_count )
				continue;

			uint32_t units = dex_u32 ( part, code + 12 );

			if ( static_cast < uint64_t > ( code ) + 16 + units * 2ull > size || !units )
				continue;

			dex_method& made = image.methods.emplace ( );

			made.code = part.offset + code + 16;
			made.end = made.code + units * 2ull;
			made.item = part.offset + code;
			made.part = part.index;
			made.method = method;
			made.access = access;
			made.registers = dex_u16 ( part, code );
			made.ins = dex_u16 ( part, code + 2 );
			made.outs = dex_u16 ( part, code + 4 );
			made.tries = dex_u16 ( part, code + 6 );
			made.tail = made.tries ? dex_method_tail ( file, part, code, units, made.tries, made.end ) : made.end;

		}

	}

}

bool loader::dex_read_part ( binary& file, dex_image& image, uint64_t offset, uint64_t size, const wchar_t* title, bool prefixed ) {

	dex_part& part = image.parts.emplace ( );

	part.owner = &image;
	part.index = static_cast < uint32_t > ( image.parts.count ( ) - 1 );
	part.data = file.data;
	part.offset = offset;
	part.size = size;
	part.name.set ( title );
	part.version = static_cast < uint32_t > ( ( file.data [ offset + 4 ] - '0' ) * 100 + ( file.data [ offset + 5 ] - '0' ) * 10 + ( file.data [ offset + 6 ] - '0' ) );
	part.string_count = dex_u32 ( part, 56 );
	part.string_ids = dex_u32 ( part, 60 );
	part.type_count = dex_u32 ( part, 64 );
	part.type_ids = dex_u32 ( part, 68 );
	part.proto_count = dex_u32 ( part, 72 );
	part.proto_ids = dex_u32 ( part, 76 );
	part.field_count = dex_u32 ( part, 80 );
	part.field_ids = dex_u32 ( part, 84 );
	part.method_count = dex_u32 ( part, 88 );
	part.method_ids = dex_u32 ( part, 92 );
	part.class_count = dex_u32 ( part, 96 );
	part.class_defs = dex_u32 ( part, 100 );
	part.map = dex_u32 ( part, 52 );

	auto fits = [ & ] ( uint64_t at, uint64_t count, uint64_t width ) {

		return at <= size && count <= ( size - at ) / width;

	};

	if ( !fits ( part.string_ids, part.string_count, 4 ) || !fits ( part.type_ids, part.type_count, 4 ) || !fits ( part.proto_ids, part.proto_count, 12 ) || !fits ( part.field_ids, part.field_count, 8 ) || !fits ( part.method_ids, part.method_count, 8 ) || !fits ( part.class_defs, part.class_count, 32 ) ) {

		image.parts.pop ( );

		return false;

	}

	part.checked = base::adler32 ( file.data + offset + 12, size - 12 ) == dex_u32 ( part, 8 );
	dex_read_regions ( file, part, prefixed );
	dex_read_names ( file, part );
	dex_read_classes ( file, image, part );

	return true;

}

uint32_t loader::dex_cursor::uleb ( ) {

	uint32_t value = 0;

	for ( int32_t shift = 0; shift < 35; shift += 7 ) {

		if ( at >= size ) {

			failed = true;

			return 0;

		}

		uint8_t piece = data [ at++ ];

		value |= static_cast < uint32_t > ( piece & 0x7F ) << shift;

		if ( !( piece & 0x80 ) )
			return value;

	}

	failed = true;

	return value;

}

int32_t loader::dex_cursor::sleb ( ) {

	uint32_t value = 0;
	int32_t shift = 0;

	for ( ; shift < 35; ) {

		if ( at >= size ) {

			failed = true;

			return 0;

		}

		uint8_t piece = data [ at++ ];

		value |= static_cast < uint32_t > ( piece & 0x7F ) << shift;
		shift += 7;

		if ( !( piece & 0x80 ) ) {

			if ( shift < 32 && ( piece & 0x40 ) )
				value |= ~0u << shift;

			return static_cast < int32_t > ( value );

		}

	}

	failed = true;

	return static_cast < int32_t > ( value );

}

uint16_t loader::dex_u16 ( const dex_part& part, uint64_t offset ) {

	if ( offset + 2 > part.size )
		return 0;

	const uint8_t* at = part.data + part.offset + offset;

	return static_cast < uint16_t > ( at [ 0 ] | ( at [ 1 ] << 8 ) );

}

uint32_t loader::dex_u32 ( const dex_part& part, uint64_t offset ) {

	if ( offset + 4 > part.size )
		return 0;

	const uint8_t* at = part.data + part.offset + offset;

	return static_cast < uint32_t > ( at [ 0 ] ) | ( static_cast < uint32_t > ( at [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( at [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( at [ 3 ] ) << 24 );

}

const wchar_t* loader::dex_region_name ( uint32_t type ) {

	switch ( type ) {

		case 0x0000:
			return L"header";

		case 0x0001:
			return L"string_ids";

		case 0x0002:
			return L"type_ids";

		case 0x0003:
			return L"proto_ids";

		case 0x0004:
			return L"field_ids";

		case 0x0005:
			return L"method_ids";

		case 0x0006:
			return L"class_defs";

		case 0x0007:
			return L"call_site_ids";

		case 0x0008:
			return L"method_handles";

		case 0x1000:
			return L"map_list";

		case 0x1001:
			return L"type_lists";

		case 0x1002:
			return L"annotation_set_refs";

		case 0x1003:
			return L"annotation_sets";

		case 0x2000:
			return L"class_data";

		case 0x2001:
			return L"code";

		case 0x2002:
			return L"string_data";

		case 0x2003:
			return L"debug_info";

		case 0x2004:
			return L"annotations";

		case 0x2005:
			return L"encoded_arrays";

		case 0x2006:
			return L"annotations_dirs";

		case 0xF000:
			return L"hiddenapi";

		default:
			return L"data";

	}

}

uint64_t loader::dex_string_address ( const dex_part& part, uint32_t index, uint32_t* length ) {

	if ( index >= part.string_count )
		return 0;

	uint32_t data_off = dex_u32 ( part, part.string_ids + index * 4ull );
	dex_cursor r;

	r.data = part.data + part.offset;
	r.size = part.size;
	r.at = data_off;
	r.uleb ( );

	if ( r.failed || !data_off )
		return 0;

	if ( length ) {

		uint64_t end = r.at;

		while ( end < part.size && r.data [ end ] )
			end++;

		*length = static_cast < uint32_t > ( end - r.at );

	}

	return part.offset + r.at;

}

void loader::dex_string ( const dex_part& part, uint32_t index, base::writer& out, bool quoted ) {

	uint32_t length = 0;
	uint64_t at = dex_string_address ( part, index, &length );

	if ( !at ) {

		out.add ( L"string@" ).number ( index );

		return;

	}

	const uint8_t* bytes = part.data + at;
	uint32_t shown = 0;

	if ( quoted )
		out.add ( L'"' );

	for ( uint32_t i = 0; i < length; shown++ ) {

		uint32_t first = bytes [ i ];
		uint32_t value = first;

		if ( first < 0x80 )
			i++;
		else if ( ( first & 0xE0 ) == 0xC0 && i + 1 < length ) {

			value = ( ( first & 0x1F ) << 6 ) | ( bytes [ i + 1 ] & 0x3F );
			i += 2;

		} else if ( ( first & 0xF0 ) == 0xE0 && i + 2 < length ) {

			value = ( ( first & 0x0F ) << 12 ) | ( ( bytes [ i + 1 ] & 0x3F ) << 6 ) | ( bytes [ i + 2 ] & 0x3F );
			i += 3;

		} else {

			value = 0xFFFD;
			i++;

		}

		if ( quoted && shown >= 160 ) {

			out.add ( L"..." );

			break;

		}

		if ( quoted )
			dex_put_escaped ( out, static_cast < wchar_t > ( value ) );
		else
			out.add ( static_cast < wchar_t > ( value ) );

	}

	if ( quoted )
		out.add ( L'"' );

}

void loader::dex_type ( const dex_part& part, uint32_t index, base::writer& out ) {

	if ( index >= part.type_count ) {

		out.add ( L"type@" ).number ( index );

		return;

	}

	dex_string ( part, dex_u32 ( part, part.type_ids + index * 4ull ), out, false );

}

void loader::dex_proto ( const dex_part& part, uint32_t index, base::writer& out ) {

	if ( index >= part.proto_count ) {

		out.add ( L"proto@" ).number ( index );

		return;

	}

	uint64_t at = part.proto_ids + index * 12ull;
	uint32_t result = dex_u32 ( part, at + 4 );
	uint32_t params = dex_u32 ( part, at + 8 );

	out.add ( L"(" );

	if ( params && params + 4ull <= part.size ) {

		uint32_t count = dex_u32 ( part, params );

		for ( uint32_t i = 0; i < count && i < 255; i++ )
			dex_type ( part, dex_u16 ( part, params + 4 + i * 2ull ), out );

	}

	out.add ( L")" );
	dex_type ( part, result, out );

}

void loader::dex_field ( const dex_part& part, uint32_t index, base::writer& out ) {

	if ( index >= part.field_count ) {

		out.add ( L"field@" ).number ( index );

		return;

	}

	uint64_t at = part.field_ids + index * 8ull;

	dex_type ( part, dex_u16 ( part, at ), out );
	out.add ( L"->" );
	dex_string ( part, dex_u32 ( part, at + 4 ), out, false );
	out.add ( L":" );
	dex_type ( part, dex_u16 ( part, at + 2 ), out );

}

void loader::dex_method_text ( const dex_part& part, uint32_t index, base::writer& out ) {

	if ( index >= part.method_count ) {

		out.add ( L"method@" ).number ( index );

		return;

	}

	uint64_t at = part.method_ids + index * 8ull;

	dex_type ( part, dex_u16 ( part, at ), out );
	out.add ( L"->" );
	dex_string ( part, dex_u32 ( part, at + 4 ), out, false );
	dex_proto ( part, dex_u16 ( part, at + 2 ), out );

}

void loader::dex_handle ( const dex_part& part, uint32_t index, base::writer& out ) {


	if ( index >= part.handle_count ) {

		out.add ( L"method_handle@" ).number ( index );

		return;

	}

	uint64_t at = part.handles + index * 8ull;
	uint16_t type = dex_u16 ( part, at );
	uint16_t target = dex_u16 ( part, at + 4 );

	out.add ( type < 9 ? dex_handle_kinds [ type ] : L"handle" ).add ( L"@" );

	if ( type < 4 )
		dex_field ( part, target, out );
	else
		dex_method_text ( part, target, out );

}

void loader::dex_call_site ( const dex_part& part, uint32_t index, base::writer& out ) {

	out.add ( L"call_site_" ).number ( index );

	if ( index >= part.call_site_count )
		return;

	dex_cursor r;

	r.data = part.data + part.offset;
	r.size = part.size;
	r.at = dex_u32 ( part, part.call_site_ids + index * 4ull );

	uint32_t count = r.uleb ( );
	uint32_t values [ 3 ] = { };
	uint8_t types [ 3 ] = { };

	for ( uint32_t i = 0; i < count && i < 3 && !r.failed && r.at < r.size; i++ ) {

		uint8_t head = r.data [ r.at++ ];
		uint32_t width = ( head >> 5 ) + 1u;
		uint32_t value = 0;

		for ( uint32_t b = 0; b < width && b < 4 && r.at < r.size; b++ )
			value |= static_cast < uint32_t > ( r.data [ r.at++ ] ) << ( b * 8 );

		types [ i ] = head & 0x1F;
		values [ i ] = value;

	}

	if ( count < 3 || types [ 1 ] != 0x17 || types [ 2 ] != 0x15 )
		return;

	out.add ( L"(" );
	dex_string ( part, values [ 1 ], out, true );
	out.add ( L", " );
	dex_proto ( part, values [ 2 ], out );
	out.add ( L")" );

}

bool loader::dex_resolve ( const void* context, dalvik::kind type, uint32_t index, wchar_t* out, int32_t room ) {

	const dex_part* part = static_cast < const dex_part* > ( context );

	if ( !part )
		return false;

	base::writer text;

	switch ( type ) {

		case dalvik::kind::STRING:

			if ( index >= part->string_count )
				return false;

			dex_string ( *part, index, text, true );

			break;

		case dalvik::kind::TYPE:

			if ( index >= part->type_count )
				return false;

			dex_type ( *part, index, text );

			break;

		case dalvik::kind::FIELD:

			if ( index >= part->field_count )
				return false;

			dex_field ( *part, index, text );

			break;

		case dalvik::kind::METHOD:

			if ( index >= part->method_count )
				return false;

			dex_method_text ( *part, index, text );

			break;

		case dalvik::kind::PROTO:

			if ( index >= part->proto_count )
				return false;

			dex_proto ( *part, index, text );

			break;

		case dalvik::kind::CALL_SITE:
			dex_call_site ( *part, index, text );
			break;

		case dalvik::kind::METHOD_HANDLE:
			dex_handle ( *part, index, text );
			break;

		default:
			return false;

	}

	base::copy_text ( text.text ( ), out, room );

	return true;

}

int32_t loader::dex_part_at ( const dex_image& image, uint64_t address ) {

	for ( int32_t i = 0; i < image.parts.count ( ); i++ ) {

		const dex_part& part = image.parts [ static_cast < size_t > ( i ) ];

		if ( address >= part.offset && address < part.offset + part.size )
			return i;

	}

	return -1;

}

uint64_t loader::dex_reference_address ( const dex_image& image, uint32_t part_index, dalvik::kind type, uint32_t index ) {

	if ( part_index >= image.parts.size ( ) )
		return 0;

	const dex_part& part = image.parts [ part_index ];

	switch ( type ) {

		case dalvik::kind::STRING:
			return dex_string_address ( part, index, nullptr );

		case dalvik::kind::TYPE:
			return index < part.type_count ? part.offset + part.type_ids + index * 4ull : 0;

		case dalvik::kind::FIELD:
			return index < part.field_count ? part.offset + part.field_ids + index * 8ull : 0;

		case dalvik::kind::METHOD: {

			uint64_t code = dex_method_code ( image, part_index, index );

			if ( code )
				return code;

			return index < part.method_count ? part.offset + part.method_ids + index * 8ull : 0;

		}

		case dalvik::kind::PROTO:
			return index < part.proto_count ? part.offset + part.proto_ids + index * 12ull : 0;

		case dalvik::kind::METHOD_HANDLE:
			return index < part.handle_count ? part.offset + part.handles + index * 8ull : 0;

		case dalvik::kind::CALL_SITE:
			return index < part.call_site_count ? part.offset + part.call_site_ids + index * 4ull : 0;

		default:
			return 0;

	}

}

uint64_t loader::dex_method_code ( const dex_image& image, uint32_t part, uint32_t method ) {

	uint64_t key = ( static_cast < uint64_t > ( part ) << 32 ) | method;
	int32_t low = 0;
	int32_t high = image.keys.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint64_t value = image.keys [ static_cast < size_t > ( middle ) ].key;

		if ( value == key )
			return image.keys [ static_cast < size_t > ( middle ) ].code;

		if ( value < key )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return 0;

}

bool loader::dex_header ( const uint8_t* data, uint64_t size ) {

	if ( size < 0x70 || data [ 0 ] != 'd' || data [ 1 ] != 'e' || data [ 2 ] != 'x' || data [ 3 ] != '\n' || data [ 7 ] != 0 )
		return false;

	for ( int32_t i = 4; i < 7; i++ ) {

		if ( data [ i ] < '0' || data [ i ] > '9' )
			return false;

	}

	uint32_t endian = static_cast < uint32_t > ( data [ 40 ] ) | ( static_cast < uint32_t > ( data [ 41 ] ) << 8 ) | ( static_cast < uint32_t > ( data [ 42 ] ) << 16 ) | ( static_cast < uint32_t > ( data [ 43 ] ) << 24 );

	return endian == 0x12345678u;

}

void loader::dex_release ( binary& file ) {

	delete file.dex;
	file.dex = nullptr;

}

bool loader::dex_parse ( binary& file ) {

	bool zipped = file.size > 4 && file.data [ 0 ] == 'P' && file.data [ 1 ] == 'K' && file.data [ 2 ] == 3 && file.data [ 3 ] == 4;

	if ( !zipped && !dex_header ( file.data, file.size ) )
		return false;

	dex_image* image = new dex_image ( );
	base::list < uint64_t > starts;
	base::list < uint64_t > sizes;
	base::list < base::text > labels;

	if ( zipped ) {

		base::list < jvm::zip_entry > entries;
		base::list < uint32_t > orders;
		base::list < int32_t > picked;

		if ( !jvm::zip_entries ( file.data, file.size, entries ) ) {

			delete image;

			return false;

		}

		for ( int32_t i = 0; i < entries.count ( ); i++ ) {

			uint32_t order = 0;

			if ( !dex_classes_name ( file.data, entries [ static_cast < size_t > ( i ) ], order ) )
				continue;

			int32_t at = picked.count ( );

			picked.push ( i );
			orders.push ( order );

			while ( at > 0 && orders [ static_cast < size_t > ( at - 1 ) ] > order ) {

				picked [ static_cast < size_t > ( at ) ] = picked [ static_cast < size_t > ( at - 1 ) ];
				orders [ static_cast < size_t > ( at ) ] = orders [ static_cast < size_t > ( at - 1 ) ];
				at--;

			}

			picked [ static_cast < size_t > ( at ) ] = i;
			orders [ static_cast < size_t > ( at ) ] = order;

		}

		base::list < uint8_t > unpacked;

		for ( int32_t index : picked ) {

			const jvm::zip_entry& item = entries [ static_cast < size_t > ( index ) ];

			if ( !jvm::zip_extract ( file.data, file.size, item, unpacked ) || !dex_header ( unpacked.data ( ), unpacked.size ( ) ) )
				continue;

			uint64_t at = ( file.owned.size ( ) + 15 ) & ~15ull;

			file.owned.resize ( static_cast < size_t > ( at + unpacked.size ( ) ) );

			for ( size_t k = 0; k < unpacked.size ( ); k++ )
				file.owned [ static_cast < size_t > ( at ) + k ] = unpacked [ k ];

			wchar_t name [ 64 ];
			uint32_t length = base::min ( item.name_length, 63u );

			for ( uint32_t k = 0; k < length; k++ )
				name [ k ] = static_cast < wchar_t > ( file.data [ item.name + k ] );

			name [ length ] = 0;
			starts.push ( at );
			sizes.push ( unpacked.size ( ) );
			labels.push ( base::text ( name ) );

		}

		if ( starts.empty ( ) ) {

			file.owned.clear ( );
			delete image;

			return false;

		}

		file.data = file.owned.data ( );
		file.size = file.owned.size ( );
		image->archive = true;

	} else {

		uint32_t declared = static_cast < uint32_t > ( file.data [ 32 ] ) | ( static_cast < uint32_t > ( file.data [ 33 ] ) << 8 ) | ( static_cast < uint32_t > ( file.data [ 34 ] ) << 16 ) | ( static_cast < uint32_t > ( file.data [ 35 ] ) << 24 );

		starts.push ( 0 );
		sizes.push ( declared >= 0x70 && declared <= file.size ? declared : file.size );
		labels.push ( file.name );

	}

	file.type = format::DEX;
	file.arch = machine::DALVIK;
	file.base = 0;
	file.entry = 0;
	file.sections.clear ( );
	file.functions.clear ( );
	file.strings.clear ( );
	file.labels.clear ( );

	for ( int32_t i = 0; i < starts.count ( ); i++ )
		dex_read_part ( file, *image, starts [ static_cast < size_t > ( i ) ], sizes [ static_cast < size_t > ( i ) ], labels [ static_cast < size_t > ( i ) ].get ( ), starts.count ( ) > 1 );

	if ( image->parts.empty ( ) || file.sections.empty ( ) ) {

		file.sections.clear ( );
		file.strings.clear ( );
		file.labels.clear ( );
		delete image;

		return false;

	}

	base::sort ( image->methods.data ( ), image->methods.count ( ), [ ] ( const dex_method& a, const dex_method& b ) { return a.code < b.code; } );

	base::list < dex_method > unique;

	for ( const dex_method& item : image->methods ) {

		if ( unique.empty ( ) || unique.back ( ).code != item.code )
			unique.push ( item );

	}

	image->methods = base::move ( unique );

	for ( const dex_method& item : image->methods ) {

		dex_key& key = image->keys.emplace ( );

		key.key = ( static_cast < uint64_t > ( item.part ) << 32 ) | item.method;
		key.code = item.item;

		symbol& made = file.functions.emplace ( );
		base::writer text;

		dex_method_text ( image->parts [ item.part ], item.method, text );
		made.name.set ( text.text ( ) );
		made.address = item.item;
		made.type = symbol_kind::DEBUG;

	}

	if ( image->parts.count ( ) > 1 ) {

		base::list < dex_key > named;

		for ( const dex_method& item : image->methods ) {

			base::writer text;
			dex_key& entry = named.emplace ( );

			dex_method_text ( image->parts [ item.part ], item.method, text );
			entry.key = dex_text_hash ( text );
			entry.code = item.item;

		}

		base::sort ( named.data ( ), named.count ( ), [ ] ( const dex_key& a, const dex_key& b ) { return a.key < b.key; } );
		base::sort ( image->keys.data ( ), image->keys.count ( ), [ ] ( const dex_key& a, const dex_key& b ) { return a.key < b.key; } );

		int32_t own = image->keys.count ( );

		for ( uint32_t p = 0; p < image->parts.size ( ); p++ ) {

			for ( uint32_t m = 0; m < image->parts [ p ].method_count; m++ ) {

				if ( dex_method_code ( *image, p, m ) )
					continue;

				base::writer text;

				dex_method_text ( image->parts [ p ], m, text );

				uint64_t hash = dex_text_hash ( text );
				int32_t low = 0;
				int32_t high = named.count ( ) - 1;

				while ( low <= high ) {

					int32_t middle = ( low + high ) / 2;

					if ( named [ static_cast < size_t > ( middle ) ].key == hash ) {

						dex_key& extra = image->keys.emplace ( );

						extra.key = ( static_cast < uint64_t > ( p ) << 32 ) | m;
						extra.code = named [ static_cast < size_t > ( middle ) ].code;

						break;

					}

					if ( named [ static_cast < size_t > ( middle ) ].key < hash )
						low = middle + 1;
					else
						high = middle - 1;

				}

			}

			if ( p + 1 < image->parts.size ( ) && image->keys.count ( ) > own ) {

				base::sort ( image->keys.data ( ), image->keys.count ( ), [ ] ( const dex_key& a, const dex_key& b ) { return a.key < b.key; } );
				own = image->keys.count ( );

			}

		}

	}

	base::sort ( image->keys.data ( ), image->keys.count ( ), [ ] ( const dex_key& a, const dex_key& b ) { return a.key < b.key; } );
	base::sort ( file.strings.data ( ), file.strings.count ( ), [ ] ( const found_string& a, const found_string& b ) { return a.offset < b.offset; } );
	base::sort ( file.labels.data ( ), file.labels.count ( ), [ ] ( const symbol& a, const symbol& b ) { return a.address < b.address; } );

	file.dex = image;

	base::writer summary;
	uint32_t strings = 0;
	uint32_t methods = 0;
	bool unchecked = false;

	for ( const dex_part& part : image->parts ) {

		strings += part.string_count;
		methods += part.method_count;
		unchecked = unchecked || !part.checked;

	}

	summary.add ( image->archive ? L"Android package with " : L"Dalvik executable, " ).number ( image->parts.count ( ) ).add ( image->parts.count ( ) == 1 ? L" dex file, " : L" dex files, " ).grouped ( image->classes ).add ( L" classes, " ).grouped ( image->methods.count ( ) ).add ( L" methods with code, " ).grouped ( methods ).add ( L" method references, " ).grouped ( image->fields ).add ( L" fields, " ).grouped ( strings ).add ( L" strings." );
	file.notes.push ( base::text ( summary.text ( ) ) );

	if ( unchecked )
		file.notes.push ( base::text ( L"A dex checksum doesn't match its contents." ) );

	return true;

}
