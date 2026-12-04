#include "gauge/watch/watch.h"
#include "base/strings/strings.h"

int32_t gauge::watch_size ( const watch_entry& entry ) {

	int32_t size = is_sequence ( entry.type ) ? entry.length : fixed_size ( entry.type );

	return size < 1 ? 1 : ( size > watch_room ? watch_room : size );

}

bool gauge::watch_address ( const watch_entry& entry, const source& from, const base::list < module_span >& modules, uint64_t& address ) {

	if ( !entry.pointer ) {

		address = entry.address;

		return true;

	}

	pointer_path path = entry.path;

	path.module = module_named ( modules, entry.module.get ( ) );

	return resolve_path ( from, modules, path, address );

}

bool gauge::watch_read ( const watch_entry& entry, const source& from, const base::list < module_span >& modules, uint8_t* out, int32_t room, int32_t& length ) {

	length = 0;

	uint64_t address = 0;
	int32_t size = watch_size ( entry );

	if ( size > room || !from.read || !watch_address ( entry, from, modules, address ) )
		return false;

	if ( !from.read ( from.context, address, out, static_cast < size_t > ( size ) ) )
		return false;

	length = size;

	return true;

}

bool gauge::watch_write ( watch_entry& entry, const source& from, const base::list < module_span >& modules, const wchar_t* text, base::writer& problem ) {

	problem.clear ( );

	uint8_t bytes [ watch_room ] = { };
	int32_t length = 0;
	uint64_t address = 0;

	if ( !encode_value ( entry.type, text, entry.hex, bytes, watch_room, length ) ) {

		problem.add ( is_sequence ( entry.type ) ? L"That text or byte list does not fit this entry." : L"Type a value of this entry's type." );

		return false;

	}

	if ( is_sequence ( entry.type ) )
		entry.length = length;

	if ( !from.write || !watch_address ( entry, from, modules, address ) ) {

		problem.add ( L"The address does not resolve right now." );

		return false;

	}

	if ( !from.write ( from.context, address, bytes, static_cast < size_t > ( length ) ) ) {

		problem.add ( L"The process refused the write." );

		return false;

	}

	if ( entry.frozen ) {

		__builtin_memcpy ( entry.frozen_bytes, bytes, static_cast < size_t > ( length ) );
		entry.frozen_length = length;

	}

	return true;

}

bool gauge::watch_freeze ( watch_entry& entry, const source& from, const base::list < module_span >& modules, bool on ) {

	if ( !on ) {

		entry.frozen = false;

		return true;

	}

	int32_t length = 0;

	if ( !watch_read ( entry, from, modules, entry.frozen_bytes, watch_room, length ) )
		return false;

	entry.frozen_length = length;
	entry.frozen = true;

	return true;

}

int32_t gauge::freeze_tick ( const base::list < watch_entry >& entries, const source& from, const base::list < module_span >& modules ) {

	int32_t writes = 0;

	if ( !from.write )
		return 0;

	for ( const watch_entry& entry : entries ) {

		uint64_t address = 0;
		uint8_t now [ watch_room ];

		if ( !entry.frozen || entry.frozen_length <= 0 || !watch_address ( entry, from, modules, address ) )
			continue;

		if ( from.read && from.read ( from.context, address, now, static_cast < size_t > ( entry.frozen_length ) ) && !__builtin_memcmp ( now, entry.frozen_bytes, static_cast < size_t > ( entry.frozen_length ) ) )
			continue;

		if ( from.write ( from.context, address, entry.frozen_bytes, static_cast < size_t > ( entry.frozen_length ) ) )
			writes++;

	}

	return writes;

}

void gauge::watch_text ( const watch_entry& entry, const source& from, const base::list < module_span >& modules, base::writer& out ) {

	uint8_t bytes [ watch_room ];
	int32_t length = 0;

	if ( !watch_read ( entry, from, modules, bytes, watch_room, length ) ) {

		out.add ( L"??" );

		return;

	}

	format_value ( entry.type, bytes, length, entry.hex, out );

}

void gauge::watch_where ( const watch_entry& entry, const base::list < module_span >& modules, base::writer& out ) {

	if ( !entry.pointer ) {

		int32_t owner = module_index ( modules, entry.address );

		if ( owner >= 0 )
			out.add ( modules [ static_cast < size_t > ( owner ) ].name.get ( ) ).add ( L"+" ).hex ( entry.address - modules [ static_cast < size_t > ( owner ) ].base );
		else
			out.hex ( entry.address );

		return;

	}

	pointer_path path = entry.path;
	base::list < module_span > named;
	module_span& only = named.emplace ( );

	only.name.set ( entry.module.get ( ) );
	path.module = 0;
	describe_path ( named, path, out );

}

void gauge::escape_word ( const wchar_t* text, base::writer& out ) {

	if ( !text || !*text ) {

		out.add ( L"-" );

		return;

	}

	for ( ; *text; text++ ) {

		if ( *text == L' ' )
			out.add ( L"%20" );
		else if ( *text == L'%' )
			out.add ( L"%25" );
		else
			out.add ( *text );

	}

}

void gauge::unescape_word ( const wchar_t* text, int32_t length, base::writer& out ) {

	if ( length == 1 && text [ 0 ] == L'-' )
		return;

	for ( int32_t i = 0; i < length; i++ ) {

		if ( text [ i ] == L'%' && i + 2 < length && text [ i + 1 ] == L'2' && ( text [ i + 2 ] == L'0' || text [ i + 2 ] == L'5' ) ) {

			out.add ( text [ i + 2 ] == L'0' ? L' ' : L'%' );
			i += 2;

			continue;

		}

		out.add ( text [ i ] );

	}

}

void gauge::watch_line ( const watch_entry& entry, base::writer& out ) {

	uint32_t flags = ( entry.pointer ? 1u : 0u ) | ( entry.hex ? 2u : 0u ) | ( entry.frozen ? 4u : 0u );

	out.add ( type_keys [ static_cast < int32_t > ( entry.type ) ] ).add ( L" " ).hex ( static_cast < uint64_t > ( entry.length ) ).add ( L" " ).hex ( flags ).add ( L" " );

	if ( entry.frozen && entry.frozen_length > 0 ) {

		for ( int32_t i = 0; i < entry.frozen_length; i++ )
			out.hex ( entry.frozen_bytes [ i ], 2 );

	} else
		out.add ( L"-" );

	out.add ( L" " );
	escape_word ( entry.pointer ? entry.module.get ( ) : L"", out );
	out.add ( L" " );

	if ( entry.pointer ) {

		out.hex ( entry.path.offset );

		for ( int32_t d = 0; d < entry.path.depth; d++ ) {

			out.add ( L"," );

			if ( entry.path.offsets [ d ] < 0 )
				out.add ( L"-" ).hex ( static_cast < uint64_t > ( -static_cast < int64_t > ( entry.path.offsets [ d ] ) ) );
			else
				out.hex ( static_cast < uint64_t > ( entry.path.offsets [ d ] ) );

		}

	} else
		out.add ( L"-" );

	if ( !entry.description.empty ( ) )
		out.add ( L" " ).add ( entry.description.get ( ) );

}

bool gauge::watch_parse ( uint64_t address, const wchar_t* rest, watch_entry& entry ) {

	entry = watch_entry ( );
	entry.address = address;

	const wchar_t* at = rest;
	const wchar_t* words [ 6 ] = { };
	int32_t lengths [ 6 ] = { };

	for ( int32_t w = 0; w < 6; w++ ) {

		while ( *at == L' ' )
			at++;

		if ( !*at )
			return false;

		words [ w ] = at;

		while ( *at && *at != L' ' )
			at++;

		lengths [ w ] = static_cast < int32_t > ( at - words [ w ] );

	}

	if ( *at == L' ' )
		at++;

	auto hex_of = [ ] ( const wchar_t* text, int32_t length, uint64_t& value ) {

		value = 0;

		bool negative = length > 0 && text [ 0 ] == L'-';

		for ( int32_t i = negative ? 1 : 0; i < length; i++ ) {

			wchar_t c = text [ i ];
			int32_t digit = c >= L'0' && c <= L'9' ? c - L'0' : ( c >= L'a' && c <= L'f' ? c - L'a' + 10 : ( c >= L'A' && c <= L'F' ? c - L'A' + 10 : -1 ) );

			if ( digit < 0 )
				return false;

			value = ( value << 4 ) | static_cast < uint64_t > ( digit );

		}

		if ( negative )
			value = 0 - value;

		return length > 0;

	};

	wchar_t key [ 16 ];
	int32_t key_length = 0;

	for ( ; key_length < lengths [ 0 ] && key_length < 15; key_length++ )
		key [ key_length ] = words [ 0 ] [ key_length ];

	key [ key_length ] = 0;
	entry.type = type_from_key ( key );

	uint64_t value = 0;

	if ( !hex_of ( words [ 1 ], lengths [ 1 ], value ) )
		return false;

	entry.length = static_cast < int32_t > ( value > watch_room ? watch_room : value );

	if ( !hex_of ( words [ 2 ], lengths [ 2 ], value ) )
		return false;

	entry.pointer = ( value & 1 ) != 0;
	entry.hex = ( value & 2 ) != 0;
	entry.frozen = ( value & 4 ) != 0;

	if ( entry.frozen ) {

		for ( int32_t i = 0; i + 1 < lengths [ 3 ] && entry.frozen_length < watch_room; i += 2 ) {

			uint64_t byte = 0;

			if ( !hex_of ( words [ 3 ] + i, 2, byte ) )
				return false;

			entry.frozen_bytes [ entry.frozen_length++ ] = static_cast < uint8_t > ( byte );

		}

		if ( !entry.frozen_length )
			entry.frozen = false;

	}

	base::writer module;

	unescape_word ( words [ 4 ], lengths [ 4 ], module );
	entry.module.set ( module.text ( ) );

	if ( entry.pointer ) {

		const wchar_t* part = words [ 5 ];
		int32_t left = lengths [ 5 ];
		int32_t index = -1;

		while ( left > 0 ) {

			int32_t piece = 0;

			while ( piece < left && part [ piece ] != L',' )
				piece++;

			if ( !hex_of ( part, piece, value ) )
				return false;

			if ( index < 0 )
				entry.path.offset = value;
			else if ( index < pointer_depth_max )
				entry.path.offsets [ index ] = static_cast < int32_t > ( static_cast < int64_t > ( value ) );

			index++;
			part += piece;
			left -= piece;

			if ( left > 0 ) {

				part++;
				left--;

			}

		}

		entry.path.depth = index < 0 ? 0 : ( index > pointer_depth_max ? pointer_depth_max : index );

		if ( !entry.path.depth )
			return false;

	}

	entry.description.set ( at );

	return true;

}
