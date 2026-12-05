#include "wire/capture/store/store.h"
#include "base/files/files.h"
#include "base/writer/writer.h"
#include "base/json/json.h"

void wire::put_u32 ( base::list < char >& out, uint32_t value ) {

	for ( int32_t i = 0; i < 4; i++ )
		out.push ( static_cast < char > ( ( value >> ( i * 8 ) ) & 0xFF ) );

}

void wire::put_u64 ( base::list < char >& out, uint64_t value ) {

	put_u32 ( out, static_cast < uint32_t > ( value ) );
	put_u32 ( out, static_cast < uint32_t > ( value >> 32 ) );

}

void wire::put_text ( base::list < char >& out, const wchar_t* text ) {

	int32_t length = 0;

	while ( text && text [ length ] )
		length++;

	put_u32 ( out, static_cast < uint32_t > ( length ) );

	for ( int32_t i = 0; i < length; i++ ) {

		out.push ( static_cast < char > ( text [ i ] & 0xFF ) );
		out.push ( static_cast < char > ( ( text [ i ] >> 8 ) & 0xFF ) );

	}

}

void wire::serialize_capture ( const capture& source, base::list < char >& out ) {

	out.clear ( );
	put_u32 ( out, capture_magic );
	put_u32 ( out, capture_version );
	put_text ( out, source.name.get ( ) );
	put_u32 ( out, static_cast < uint32_t > ( source.packets.count ( ) ) );

	for ( const packet& item : source.packets ) {

		uint64_t time_bits = 0;

		__builtin_memcpy ( &time_bits, &item.time, 8 );
		put_u32 ( out, static_cast < uint32_t > ( item.serial ) );
		put_u32 ( out, static_cast < uint32_t > ( item.call ) | ( item.outgoing ? 0x100u : 0 ) | ( item.replayed ? 0x200u : 0 ) | ( item.truncated ? 0x400u : 0 ) );
		put_u64 ( out, item.socket );
		put_u64 ( out, time_bits );
		put_u32 ( out, item.thread );
		put_u64 ( out, item.buffer );
		put_u32 ( out, static_cast < uint32_t > ( item.depth ) );

		for ( int32_t i = 0; i < item.depth; i++ )
			put_u64 ( out, item.stack [ i ] );

		put_u32 ( out, static_cast < uint32_t > ( item.bytes.count ( ) ) );

		for ( uint8_t b : item.bytes )
			out.push ( static_cast < char > ( b ) );

		put_u32 ( out, static_cast < uint32_t > ( item.writers.count ( ) ) );

		for ( uint64_t writer : item.writers )
			put_u64 ( out, writer );

		put_u32 ( out, static_cast < uint32_t > ( item.places.count ( ) ) );

		for ( int32_t i = 0; i < item.places.count ( ); i++ ) {

			put_text ( out, item.places [ static_cast < size_t > ( i ) ].get ( ) );
			put_text ( out, i < item.sources.count ( ) ? item.sources [ static_cast < size_t > ( i ) ].get ( ) : L"" );

		}

	}

}

bool wire::parse_capture ( const char* data, int32_t size, capture& out ) {

	int32_t at = 0;
	bool ok = true;

	auto u32 = [ & ] ( ) {

		if ( at + 4 > size ) {

			ok = false;

			return 0u;

		}

		uint32_t value = 0;

		for ( int32_t i = 0; i < 4; i++ )
			value |= static_cast < uint32_t > ( static_cast < uint8_t > ( data [ at + i ] ) ) << ( i * 8 );

		at += 4;

		return value;

	};

	auto u64 = [ & ] ( ) {

		uint64_t low = u32 ( );
		uint64_t high = u32 ( );

		return low | ( high << 32 );

	};

	out = capture ( );

	if ( u32 ( ) != capture_magic || u32 ( ) != capture_version || !ok )
		return false;

	uint32_t name_length = u32 ( );

	if ( !ok || name_length > 4096 || at + static_cast < int32_t > ( name_length ) * 2 > size )
		return false;

	base::list < wchar_t > name;

	for ( uint32_t i = 0; i < name_length; i++ )
		name.push ( static_cast < wchar_t > ( static_cast < uint8_t > ( data [ at + i * 2 ] ) | ( static_cast < uint8_t > ( data [ at + i * 2 + 1 ] ) << 8 ) ) );

	name.push ( 0 );
	out.name.set ( name.data ( ) );
	at += static_cast < int32_t > ( name_length ) * 2;

	uint32_t count = u32 ( );

	if ( !ok || count > 10000000 )
		return false;

	for ( uint32_t p = 0; p < count && ok; p++ ) {

		packet& item = out.packets.emplace ( );
		uint32_t flags = 0;
		uint64_t time_bits = 0;

		item.serial = static_cast < int32_t > ( u32 ( ) );
		flags = u32 ( );
		item.call = static_cast < api > ( flags & 0xFF );
		item.outgoing = ( flags & 0x100 ) != 0;
		item.replayed = ( flags & 0x200 ) != 0;
		item.truncated = ( flags & 0x400 ) != 0;
		item.socket = u64 ( );
		time_bits = u64 ( );
		__builtin_memcpy ( &item.time, &time_bits, 8 );
		item.thread = u32 ( );
		item.buffer = u64 ( );
		item.depth = static_cast < int32_t > ( u32 ( ) );

		if ( item.depth < 0 || item.depth > packet_stack || static_cast < uint32_t > ( item.call ) >= static_cast < uint32_t > ( api::COUNT ) )
			return false;

		for ( int32_t i = 0; i < item.depth; i++ )
			item.stack [ i ] = u64 ( );

		uint32_t length = u32 ( );

		if ( !ok || length > static_cast < uint32_t > ( size - at ) )
			return false;

		item.bytes.resize ( length );

		for ( uint32_t i = 0; i < length; i++ )
			item.bytes [ i ] = static_cast < uint8_t > ( data [ at + static_cast < int32_t > ( i ) ] );

		at += static_cast < int32_t > ( length );

		uint32_t writers = u32 ( );

		if ( !ok || writers > static_cast < uint32_t > ( size - at ) / 8 )
			return false;

		for ( uint32_t i = 0; i < writers; i++ )
			item.writers.push ( u64 ( ) );

		uint32_t places = u32 ( );

		if ( !ok || places > wire::packet_stack )
			return false;

		for ( uint32_t i = 0; i < places * 2 && ok; i++ ) {

			uint32_t length = u32 ( );

			if ( !ok || length > 4096 || at + static_cast < int32_t > ( length ) * 2 > size )
				return false;

			base::list < wchar_t > chars;

			for ( uint32_t k = 0; k < length; k++ )
				chars.push ( static_cast < wchar_t > ( static_cast < uint8_t > ( data [ at + k * 2 ] ) | ( static_cast < uint8_t > ( data [ at + k * 2 + 1 ] ) << 8 ) ) );

			chars.push ( 0 );
			at += static_cast < int32_t > ( length ) * 2;
			( i & 1 ? item.sources.emplace ( ) : item.places.emplace ( ) ).set ( chars.data ( ) );

		}

	}

	return ok && at == size;

}

bool wire::save_capture ( const capture& source, const wchar_t* path ) {

	base::list < char > out;

	serialize_capture ( source, out );

	return files::write ( path, out.data ( ), out.count ( ) );

}

bool wire::load_capture ( const wchar_t* path, capture& out ) {

	base::list < char > data;

	return files::read ( path, data ) && !data.empty ( ) && parse_capture ( data.data ( ), data.count ( ) - 1, out );

}

void wire::describe_packet ( const packet& item, base::list < char >& out ) {

	base::writer line;

	line.add ( L"#" ).number ( item.serial ).add ( L"  " ).fixed ( item.time, 6 ).add ( L"s  " ).add ( item.outgoing ? L"out " : L"in  " ).add ( api_name ( item.call ) ).add ( L"  socket 0x" ).hex ( item.socket ).add ( L"  thread " ).number ( item.thread ).add ( L"  " ).number ( item.bytes.count ( ) ).add ( L" bytes" ).add ( item.replayed ? L"  replayed" : L"" ).add ( L"\n" );

	for ( const wchar_t* c = line.text ( ); *c; c++ )
		out.push ( static_cast < char > ( *c < 128 ? *c : '?' ) );

	for ( int32_t i = 0; i < item.depth; i++ ) {

		line.clear ( );
		line.add ( L"    at 0x" ).hex ( item.stack [ i ] );

		if ( i < item.places.count ( ) && !item.places [ static_cast < size_t > ( i ) ].empty ( ) )
			line.add ( L"  " ).add ( item.places [ static_cast < size_t > ( i ) ].get ( ) );

		if ( i < item.sources.count ( ) && !item.sources [ static_cast < size_t > ( i ) ].empty ( ) )
			line.add ( L"  " ).add ( item.sources [ static_cast < size_t > ( i ) ].get ( ) );

		line.add ( L"\n" );

		for ( const wchar_t* c = line.text ( ); *c; c++ )
			out.push ( static_cast < char > ( *c < 128 ? *c : '?' ) );

	}

	for ( int32_t at = 0; at < item.bytes.count ( ); at += 16 ) {

		line.clear ( );
		line.add ( L"  " ).hex ( static_cast < uint64_t > ( at ), 6 ).add ( L"  " );

		for ( int32_t k = 0; k < 16; k++ ) {

			if ( at + k < item.bytes.count ( ) )
				line.hex ( item.bytes [ static_cast < size_t > ( at + k ) ], 2 ).add ( L" " );
			else
				line.add ( L"   " );

		}

		line.add ( L" " );

		for ( int32_t k = 0; k < 16 && at + k < item.bytes.count ( ); k++ ) {

			uint8_t b = item.bytes [ static_cast < size_t > ( at + k ) ];

			line.add ( static_cast < wchar_t > ( b >= 0x20 && b < 0x7F ? b : '.' ) );

		}

		line.add ( L"\n" );

		for ( const wchar_t* c = line.text ( ); *c; c++ )
			out.push ( static_cast < char > ( *c ) );

	}

	out.push ( '\n' );

}

void wire::export_text ( const capture& source, base::list < char >& out ) {

	out.clear ( );

	for ( const packet& item : source.packets )
		describe_packet ( item, out );

}

void wire::export_json ( const capture& source, base::list < char >& out ) {

	json::writer json_out;
	static const char digits [ 17 ] = "0123456789abcdef";

	json_out.open_array ( );

	for ( const packet& item : source.packets ) {

		base::list < char > hex;
		base::writer socket;
		base::writer time;

		for ( uint8_t b : item.bytes ) {

			hex.push ( digits [ b >> 4 ] );
			hex.push ( digits [ b & 15 ] );

		}

		hex.push ( 0 );
		socket.add ( L"0x" ).hex ( item.socket );
		time.fixed ( item.time, 6 );
		json_out.open_object ( );
		json_out.key ( "serial" ).number ( item.serial );
		json_out.key ( "time" ).string ( time.text ( ) );
		json_out.key ( "direction" ).string ( item.outgoing ? "out" : "in" );
		json_out.key ( "api" ).string ( api_name ( item.call ) );
		json_out.key ( "socket" ).string ( socket.text ( ) );
		json_out.key ( "thread" ).number ( item.thread );
		json_out.key ( "replayed" ).boolean ( item.replayed );
		json_out.key ( "stack" ).open_array ( );

		for ( int32_t i = 0; i < item.depth; i++ ) {

			base::writer frame;

			frame.add ( L"0x" ).hex ( item.stack [ i ] );
			json_out.string ( frame.text ( ) );

		}

		json_out.close_array ( );
		json_out.key ( "bytes" ).string ( hex.data ( ) );
		json_out.close_object ( );

	}

	json_out.close_array ( );

	const char* text = json_out.text ( );

	out.clear ( );

	for ( int32_t i = 0; text [ i ]; i++ )
		out.push ( text [ i ] );

}