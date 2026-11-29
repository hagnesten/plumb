#include "host/x11/display/display.h"

#if defined ( __linux__ )

#include "platform/syscalls/syscalls.h"
#include "platform/files/files.h"
#include "platform/process/process.h"
#include "base/utf8/utf8.h"
#include "base/strings/strings.h"

using namespace platform::kernel;

namespace {

	void put8 ( base::list < uint8_t >& out, uint32_t value ) {

		out.push ( static_cast < uint8_t > ( value ) );

	}

	void put16 ( base::list < uint8_t >& out, uint32_t value ) {

		out.push ( static_cast < uint8_t > ( value ) );
		out.push ( static_cast < uint8_t > ( value >> 8 ) );

	}

	void put32 ( base::list < uint8_t >& out, uint32_t value ) {

		for ( int32_t i = 0; i < 4; i++ )
			out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

	}

	void pad4 ( base::list < uint8_t >& out ) {

		while ( out.size ( ) & 3 )
			out.push ( 0 );

	}

	uint16_t get16 ( const uint8_t* at ) {

		return static_cast < uint16_t > ( at [ 0 ] | ( at [ 1 ] << 8 ) );

	}

	uint32_t get32 ( const uint8_t* at ) {

		return static_cast < uint32_t > ( at [ 0 ] ) | ( static_cast < uint32_t > ( at [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( at [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( at [ 3 ] ) << 24 );

	}

	bool send_all ( int64_t socket, const uint8_t* data, size_t size ) {

		size_t done = 0;

		while ( done < size ) {

			long wrote = call ( WRITE, socket, reinterpret_cast < long > ( data + done ), static_cast < long > ( size - done ) );

			if ( wrote == -4 || wrote == -11 )
				continue;

			if ( failed ( wrote ) || wrote == 0 )
				return false;

			done += static_cast < size_t > ( wrote );

		}

		return true;

	}

	bool readable ( int64_t socket, int32_t milliseconds ) {

		struct {

			int32_t fd;
			int16_t events;
			int16_t returned;

		} watch = { static_cast < int32_t > ( socket ), 1, 0 };

		return call ( POLL, reinterpret_cast < long > ( &watch ), 1, milliseconds ) > 0;

	}

	bool receive ( host::x11::display& target ) {

		uint8_t chunk [ 65536 ];
		long got = call ( READ, target.socket, reinterpret_cast < long > ( chunk ), sizeof ( chunk ) );

		if ( got <= 0 )
			return false;

		for ( long i = 0; i < got; i++ )
			target.incoming.push ( chunk [ i ] );

		return true;

	}

	bool read_cookie ( const char* display_number, base::list < uint8_t >& name, base::list < uint8_t >& data ) {

		wchar_t path [ 1024 ] = { };

		if ( !platform::environment ( L"XAUTHORITY", path, 1024 ) ) {

			if ( !platform::environment ( L"HOME", path, 1000 ) )
				return false;

			int32_t length = base::text_length ( path );
			const wchar_t* tail = L"/.Xauthority";

			for ( int32_t i = 0; tail [ i ]; i++ )
				path [ length++ ] = tail [ i ];

			path [ length ] = 0;

		}

		int64_t file = platform::open_read ( path );

		if ( file == platform::no_file )
			return false;

		int64_t size = platform::file_size ( file );
		base::list < uint8_t > bytes;

		bytes.resize ( static_cast < size_t > ( size > 0 ? size : 0 ) );
		platform::read ( file, bytes.data ( ), bytes.size ( ) );
		platform::close ( file );

		size_t at = 0;
		bool found = false;

		while ( at + 2 <= bytes.size ( ) ) {

			const uint8_t* fields [ 4 ] = { };
			uint16_t lengths [ 4 ] = { };

			at += 2;

			for ( int32_t f = 0; f < 4; f++ ) {

				if ( at + 2 > bytes.size ( ) )
					return found;

				lengths [ f ] = static_cast < uint16_t > ( ( bytes [ at ] << 8 ) | bytes [ at + 1 ] );
				at += 2;
				fields [ f ] = bytes.data ( ) + at;
				at += lengths [ f ];

				if ( at > bytes.size ( ) )
					return found;

			}

			bool number_ok = lengths [ 1 ] == 0;

			if ( !number_ok ) {

				int32_t n = 0;

				while ( display_number [ n ] && n < lengths [ 1 ] && display_number [ n ] == static_cast < char > ( fields [ 1 ] [ n ] ) )
					n++;

				number_ok = n == lengths [ 1 ] && !display_number [ n ];

			}

			bool cookie = lengths [ 2 ] == 18 && __builtin_memcmp ( fields [ 2 ], "MIT-MAGIC-COOKIE-1", 18 ) == 0;

			if ( cookie && ( number_ok || !found ) ) {

				name.clear ( );
				data.clear ( );

				for ( uint16_t i = 0; i < lengths [ 2 ]; i++ )
					name.push ( fields [ 2 ] [ i ] );

				for ( uint16_t i = 0; i < lengths [ 3 ]; i++ )
					data.push ( fields [ 3 ] [ i ] );

				found = true;

				if ( number_ok )
					return true;

			}

		}

		return found;

	}

	bool wait_reply ( host::x11::display& target, base::list < uint8_t >& reply ) {

		size_t at = 0;

		while ( true ) {

			while ( target.incoming.size ( ) >= at + 32 ) {

				const uint8_t* raw = target.incoming.data ( ) + at;
				uint8_t code = raw [ 0 ] & 0x7F;
				size_t total = code == 1 ? 32 + static_cast < size_t > ( get32 ( raw + 4 ) ) * 4 : 32;

				if ( target.incoming.size ( ) < at + total )
					break;

				if ( code == 1 ) {

					reply.clear ( );

					for ( size_t i = 0; i < total; i++ )
						reply.push ( raw [ i ] );

					target.incoming.remove_range ( at, total );

					return true;

				}

				if ( code == 0 ) {

					target.incoming.remove_range ( at, 32 );

					return false;

				}

				at += 32;

			}

			if ( !receive ( target ) )
				return false;

		}

	}

	void request ( host::x11::display& target, const base::list < uint8_t >& body ) {

		for ( uint8_t b : body )
			target.outgoing.push ( b );

		target.sequence++;

	}

}

uint32_t host::x11::make_id ( display& target ) {

	uint32_t id = target.id_base | ( target.next_id & target.id_mask );

	target.next_id++;

	return id;

}

bool host::x11::connect ( display& target ) {

	wchar_t name [ 128 ] = { };
	char number [ 16 ] = { '0', 0 };

	if ( platform::environment ( L"DISPLAY", name, 128 ) ) {

		int32_t colon = -1;

		for ( int32_t i = 0; name [ i ]; i++ ) {

			if ( name [ i ] == L':' )
				colon = i;

		}

		int32_t n = 0;

		for ( int32_t i = colon + 1; name [ i ] >= L'0' && name [ i ] <= L'9' && n < 15; i++ )
			number [ n++ ] = static_cast < char > ( name [ i ] );

		if ( n )
			number [ n ] = 0;

	}

	long socket = call ( SOCKET, 1, 1 | 0x80000, 0 );

	if ( failed ( socket ) )
		return false;

	struct {

		uint16_t family;
		char path [ 108 ];

	} address = { };

	const char* prefix = "/tmp/.X11-unix/X";
	int32_t length = 0;

	address.family = 1;

	for ( ; prefix [ length ]; length++ )
		address.path [ length ] = prefix [ length ];

	for ( int32_t i = 0; number [ i ]; i++ )
		address.path [ length++ ] = number [ i ];

	if ( failed ( call ( CONNECT, socket, reinterpret_cast < long > ( &address ), 2 + length + 1 ) ) ) {

		for ( int32_t i = length; i > 0; i-- )
			address.path [ i ] = address.path [ i - 1 ];

		address.path [ 0 ] = 0;

		if ( failed ( call ( CONNECT, socket, reinterpret_cast < long > ( &address ), 2 + length + 1 ) ) ) {

			call ( CLOSE, socket );

			return false;

		}

	}

	target.socket = socket;

	base::list < uint8_t > auth_name;
	base::list < uint8_t > auth_data;
	base::list < uint8_t > setup;

	read_cookie ( number, auth_name, auth_data );
	put8 ( setup, 'l' );
	put8 ( setup, 0 );
	put16 ( setup, 11 );
	put16 ( setup, 0 );
	put16 ( setup, static_cast < uint32_t > ( auth_name.size ( ) ) );
	put16 ( setup, static_cast < uint32_t > ( auth_data.size ( ) ) );
	put16 ( setup, 0 );

	for ( uint8_t b : auth_name )
		setup.push ( b );

	pad4 ( setup );

	for ( uint8_t b : auth_data )
		setup.push ( b );

	pad4 ( setup );

	if ( !send_all ( socket, setup.data ( ), setup.size ( ) ) )
		return false;

	while ( target.incoming.size ( ) < 8 ) {

		if ( !receive ( target ) )
			return false;

	}

	size_t total = 8 + static_cast < size_t > ( get16 ( target.incoming.data ( ) + 6 ) ) * 4;

	while ( target.incoming.size ( ) < total ) {

		if ( !receive ( target ) )
			return false;

	}

	const uint8_t* reply = target.incoming.data ( );

	if ( reply [ 0 ] != 1 ) {

		target.incoming.clear ( );

		return false;

	}

	target.id_base = get32 ( reply + 12 );
	target.id_mask = get32 ( reply + 16 );

	uint16_t vendor = get16 ( reply + 24 );

	target.max_request = get16 ( reply + 26 );

	uint8_t formats = reply [ 29 ];

	target.min_keycode = reply [ 34 ];
	target.max_keycode = reply [ 35 ];

	size_t screen = 40 + ( ( static_cast < size_t > ( vendor ) + 3 ) & ~size_t ( 3 ) ) + static_cast < size_t > ( formats ) * 8;

	target.root = get32 ( reply + screen );
	target.screen_width = get16 ( reply + screen + 20 );
	target.screen_height = get16 ( reply + screen + 22 );
	target.root_visual = get32 ( reply + screen + 32 );
	target.root_depth = reply [ screen + 38 ];
	target.incoming.remove_range ( 0, total );
	target.wm_protocols = intern ( target, "WM_PROTOCOLS" );
	target.wm_delete = intern ( target, "WM_DELETE_WINDOW" );
	target.utf8 = intern ( target, "UTF8_STRING" );
	target.clipboard = intern ( target, "CLIPBOARD" );
	target.targets = intern ( target, "TARGETS" );
	target.paste_property = intern ( target, "PLUMB_PASTE" );

	base::list < uint8_t > ask;
	uint32_t count = static_cast < uint32_t > ( target.max_keycode - target.min_keycode + 1 );

	put8 ( ask, 101 );
	put8 ( ask, 0 );
	put16 ( ask, 2 );
	put8 ( ask, target.min_keycode );
	put8 ( ask, count );
	put16 ( ask, 0 );
	request ( target, ask );
	flush ( target );

	base::list < uint8_t > answer;

	if ( wait_reply ( target, answer ) ) {

		target.syms_per_code = answer [ 1 ];

		uint32_t words = get32 ( answer.data ( ) + 4 );

		for ( uint32_t i = 0; i < words && 32 + i * 4 + 4 <= answer.size ( ); i++ )
			target.keysyms.push ( get32 ( answer.data ( ) + 32 + i * 4 ) );

	}

	return true;

}

void host::x11::disconnect ( display& target ) {

	if ( target.socket >= 0 )
		call ( CLOSE, target.socket );

	target.socket = -1;

}

uint32_t host::x11::intern ( display& target, const char* name ) {

	base::list < uint8_t > body;
	uint32_t length = static_cast < uint32_t > ( base::text_length ( name ) );

	put8 ( body, 16 );
	put8 ( body, 0 );
	put16 ( body, 2 + ( length + 3 ) / 4 );
	put16 ( body, length );
	put16 ( body, 0 );

	for ( uint32_t i = 0; i < length; i++ )
		body.push ( static_cast < uint8_t > ( name [ i ] ) );

	pad4 ( body );
	request ( target, body );
	flush ( target );

	base::list < uint8_t > answer;

	return wait_reply ( target, answer ) ? get32 ( answer.data ( ) + 8 ) : 0;

}

void host::x11::set_title ( display& target, const wchar_t* title ) {

	char text [ 1024 ];
	int32_t length = base::utf8_from_wide ( title, -1, text, sizeof ( text ) ) - 1;

	if ( length < 0 )
		length = 0;

	uint32_t properties [ 2 ] = { 39, intern ( target, "_NET_WM_NAME" ) };
	uint32_t types [ 2 ] = { 31, target.utf8 };

	for ( int32_t p = 0; p < 2; p++ ) {

		base::list < uint8_t > body;

		put8 ( body, 18 );
		put8 ( body, 0 );
		put16 ( body, 6 + ( static_cast < uint32_t > ( length ) + 3 ) / 4 );
		put32 ( body, target.window );
		put32 ( body, properties [ p ] );
		put32 ( body, types [ p ] );
		put8 ( body, 8 );
		put8 ( body, 0 );
		put16 ( body, 0 );
		put32 ( body, static_cast < uint32_t > ( length ) );

		for ( int32_t i = 0; i < length; i++ )
			body.push ( static_cast < uint8_t > ( text [ i ] ) );

		pad4 ( body );
		request ( target, body );

	}

	flush ( target );

}

bool host::x11::create_window ( display& target, int32_t width, int32_t height, const wchar_t* title ) {

	target.window = make_id ( target );

	base::list < uint8_t > body;
	uint32_t events = 0x1 | 0x2 | 0x4 | 0x8 | 0x10 | 0x20 | 0x40 | 0x8000 | 0x20000 | 0x200000;

	put8 ( body, 1 );
	put8 ( body, 0 );
	put16 ( body, 9 );
	put32 ( body, target.window );
	put32 ( body, target.root );
	put16 ( body, 0 );
	put16 ( body, 0 );
	put16 ( body, static_cast < uint32_t > ( width ) );
	put16 ( body, static_cast < uint32_t > ( height ) );
	put16 ( body, 0 );
	put16 ( body, 1 );
	put32 ( body, 0 );
	put32 ( body, 0x800 );
	put32 ( body, events );
	request ( target, body );

	body.clear ( );
	put8 ( body, 18 );
	put8 ( body, 0 );
	put16 ( body, 7 );
	put32 ( body, target.window );
	put32 ( body, target.wm_protocols );
	put32 ( body, 4 );
	put8 ( body, 32 );
	put8 ( body, 0 );
	put16 ( body, 0 );
	put32 ( body, 1 );
	put32 ( body, target.wm_delete );
	request ( target, body );

	const char klass [ 12 ] = { 'p', 'l', 'u', 'm', 'b', 0, 'P', 'l', 'u', 'm', 'b', 0 };

	body.clear ( );
	put8 ( body, 18 );
	put8 ( body, 0 );
	put16 ( body, 9 );
	put32 ( body, target.window );
	put32 ( body, 67 );
	put32 ( body, 31 );
	put8 ( body, 8 );
	put8 ( body, 0 );
	put16 ( body, 0 );
	put32 ( body, 12 );

	for ( char c : klass )
		body.push ( static_cast < uint8_t > ( c ) );

	request ( target, body );

	uint32_t motif = intern ( target, "_MOTIF_WM_HINTS" );

	body.clear ( );
	put8 ( body, 18 );
	put8 ( body, 0 );
	put16 ( body, 11 );
	put32 ( body, target.window );
	put32 ( body, motif );
	put32 ( body, motif );
	put8 ( body, 32 );
	put8 ( body, 0 );
	put16 ( body, 0 );
	put32 ( body, 5 );
	put32 ( body, 2 );
	put32 ( body, 0 );
	put32 ( body, 0 );
	put32 ( body, 0 );
	put32 ( body, 0 );
	request ( target, body );

	target.gc = make_id ( target );
	body.clear ( );
	put8 ( body, 55 );
	put8 ( body, 0 );
	put16 ( body, 4 );
	put32 ( body, target.gc );
	put32 ( body, target.window );
	put32 ( body, 0 );
	request ( target, body );

	body.clear ( );
	put8 ( body, 8 );
	put8 ( body, 0 );
	put16 ( body, 2 );
	put32 ( body, target.window );
	request ( target, body );

	set_title ( target, title );

	return flush ( target );

}

void host::x11::put_image ( display& target, const uint8_t* bgra, int32_t stride, int32_t x, int32_t y, int32_t width, int32_t height ) {

	if ( width <= 0 || height <= 0 )
		return;

	uint32_t room = target.max_request * 4 - 24;
	int32_t rows = static_cast < int32_t > ( room / ( static_cast < uint32_t > ( width ) * 4 ) );

	if ( rows < 1 )
		rows = 1;

	for ( int32_t top = 0; top < height; top += rows ) {

		int32_t count = height - top < rows ? height - top : rows;
		uint32_t bytes = static_cast < uint32_t > ( width ) * static_cast < uint32_t > ( count ) * 4;
		base::list < uint8_t > body;

		body.reserve ( 24 + bytes );
		put8 ( body, 72 );
		put8 ( body, 2 );
		put16 ( body, 6 + bytes / 4 );
		put32 ( body, target.window );
		put32 ( body, target.gc );
		put16 ( body, static_cast < uint32_t > ( width ) );
		put16 ( body, static_cast < uint32_t > ( count ) );
		put16 ( body, static_cast < uint32_t > ( x ) );
		put16 ( body, static_cast < uint32_t > ( y + top ) );
		put8 ( body, 0 );
		put8 ( body, target.root_depth );
		put16 ( body, 0 );

		for ( int32_t r = 0; r < count; r++ ) {

			const uint8_t* line = bgra + static_cast < size_t > ( top + r ) * static_cast < size_t > ( stride );

			for ( int32_t i = 0; i < width * 4; i++ )
				body.push ( line [ i ] );

		}

		request ( target, body );
		flush ( target );

	}

}

bool host::x11::flush ( display& target ) {

	if ( target.outgoing.empty ( ) )
		return true;

	bool ok = send_all ( target.socket, target.outgoing.data ( ), target.outgoing.size ( ) );

	target.outgoing.clear ( );

	return ok;

}

bool host::x11::wait ( display& target, int32_t milliseconds ) {

	if ( target.incoming.size ( ) >= 32 )
		return true;

	struct {

		int32_t fd;
		int16_t events;
		int16_t returned;

	} watch = { static_cast < int32_t > ( target.socket ), 1, 0 };

	long ready = call ( POLL, reinterpret_cast < long > ( &watch ), 1, milliseconds );

	return ready > 0;

}

uint32_t host::x11::keysym_of ( const display& target, uint8_t keycode, bool shifted ) {

	if ( !target.syms_per_code || keycode < target.min_keycode )
		return 0;

	size_t row = static_cast < size_t > ( keycode - target.min_keycode ) * target.syms_per_code;

	if ( row + 1 >= target.keysyms.size ( ) )
		return 0;

	uint32_t lower = target.keysyms [ row ];
	uint32_t upper = target.syms_per_code > 1 ? target.keysyms [ row + 1 ] : 0;

	if ( shifted && upper )
		return upper;

	return lower;

}

namespace {

	void client_message ( host::x11::display& target, uint32_t type, const uint32_t* data ) {

		base::list < uint8_t > body;

		put8 ( body, 25 );
		put8 ( body, 0 );
		put16 ( body, 11 );
		put32 ( body, target.root );
		put32 ( body, 0x100000 | 0x80000 );
		put8 ( body, 33 );
		put8 ( body, 32 );
		put16 ( body, 0 );
		put32 ( body, target.window );
		put32 ( body, type );

		for ( int32_t i = 0; i < 5; i++ )
			put32 ( body, data [ i ] );

		request ( target, body );
		host::x11::flush ( target );

	}

}

void host::x11::begin_move ( display& target, int32_t root_x, int32_t root_y, int32_t direction, int32_t button ) {

	base::list < uint8_t > body;

	put8 ( body, 27 );
	put8 ( body, 0 );
	put16 ( body, 2 );
	put32 ( body, 0 );
	request ( target, body );

	const uint32_t data [ 5 ] = { static_cast < uint32_t > ( root_x ), static_cast < uint32_t > ( root_y ), static_cast < uint32_t > ( direction ), static_cast < uint32_t > ( button ), 1 };

	client_message ( target, intern ( target, "_NET_WM_MOVERESIZE" ), data );

}

void host::x11::toggle_maximize ( display& target ) {

	const uint32_t data [ 5 ] = { 2, intern ( target, "_NET_WM_STATE_MAXIMIZED_VERT" ), intern ( target, "_NET_WM_STATE_MAXIMIZED_HORZ" ), 1, 0 };

	client_message ( target, intern ( target, "_NET_WM_STATE" ), data );

}

void host::x11::minimize ( display& target ) {

	const uint32_t data [ 5 ] = { 3, 0, 0, 0, 0 };

	client_message ( target, intern ( target, "WM_CHANGE_STATE" ), data );

}

void host::x11::set_cursor ( display& target, int32_t shape ) {

	if ( shape < 0 || shape >= 8 || shape == target.cursor_shape )
		return;

	base::list < uint8_t > body;

	if ( !target.cursor_font ) {

		const char* name = "cursor";

		target.cursor_font = make_id ( target );
		put8 ( body, 45 );
		put8 ( body, 0 );
		put16 ( body, 3 + 2 );
		put32 ( body, target.cursor_font );
		put16 ( body, 6 );
		put16 ( body, 0 );

		for ( int32_t i = 0; i < 6; i++ )
			body.push ( static_cast < uint8_t > ( name [ i ] ) );

		pad4 ( body );
		request ( target, body );

	}

	if ( !target.cursors [ shape ] ) {

		const uint16_t glyphs [ 8 ] = { 68, 152, 60, 108, 116, 68, 68, 68 };

		target.cursors [ shape ] = make_id ( target );
		body.clear ( );
		put8 ( body, 94 );
		put8 ( body, 0 );
		put16 ( body, 8 );
		put32 ( body, target.cursors [ shape ] );
		put32 ( body, target.cursor_font );
		put32 ( body, target.cursor_font );
		put16 ( body, glyphs [ shape ] );
		put16 ( body, glyphs [ shape ] + 1 );
		put16 ( body, 0 );
		put16 ( body, 0 );
		put16 ( body, 0 );
		put16 ( body, 0xFFFF );
		put16 ( body, 0xFFFF );
		put16 ( body, 0xFFFF );
		request ( target, body );

	}

	body.clear ( );
	put8 ( body, 2 );
	put8 ( body, 0 );
	put16 ( body, 4 );
	put32 ( body, target.window );
	put32 ( body, 0x4000 );
	put32 ( body, target.cursors [ shape ] );
	request ( target, body );
	flush ( target );
	target.cursor_shape = shape;

}

bool host::x11::next_event ( display& target, event& out ) {

	out = event ( );

	if ( target.incoming.size ( ) < 32 && !receive ( target ) )
		return false;

	while ( target.incoming.size ( ) >= 32 ) {

		const uint8_t* raw = target.incoming.data ( );
		uint8_t code = raw [ 0 ] & 0x7F;
		size_t total = code == 1 ? 32 + static_cast < size_t > ( get32 ( raw + 4 ) ) * 4 : 32;

		if ( target.incoming.size ( ) < total )
			break;

		bool done = true;

		switch ( code ) {

			case 2:
			case 3:
				out.kind = code == 2 ? event_kind::KEY_DOWN : event_kind::KEY_UP;
				out.detail = raw [ 1 ];
				out.state = get16 ( raw + 28 );
				out.keysym = keysym_of ( target, raw [ 1 ], ( out.state & 1 ) != 0 );
				break;

			case 4:
			case 5:
				out.kind = code == 4 ? event_kind::BUTTON_DOWN : event_kind::BUTTON_UP;
				out.detail = raw [ 1 ];
				out.root_x = static_cast < int16_t > ( get16 ( raw + 20 ) );
				out.root_y = static_cast < int16_t > ( get16 ( raw + 22 ) );
				out.x = static_cast < int16_t > ( get16 ( raw + 24 ) );
				out.y = static_cast < int16_t > ( get16 ( raw + 26 ) );
				out.state = get16 ( raw + 28 );
				break;

			case 6:
				out.kind = event_kind::MOTION;
				out.x = static_cast < int16_t > ( get16 ( raw + 24 ) );
				out.y = static_cast < int16_t > ( get16 ( raw + 26 ) );
				out.state = get16 ( raw + 28 );
				break;

			case 7:
			case 8:
				out.kind = code == 7 ? event_kind::ENTER : event_kind::LEAVE;
				out.x = static_cast < int16_t > ( get16 ( raw + 24 ) );
				out.y = static_cast < int16_t > ( get16 ( raw + 26 ) );
				break;

			case 9:
			case 10:
				out.kind = code == 9 ? event_kind::FOCUS_IN : event_kind::FOCUS_OUT;
				break;

			case 12:
				out.kind = event_kind::EXPOSE;
				break;

			case 22:
				out.kind = event_kind::RESIZE;
				out.width = get16 ( raw + 20 );
				out.height = get16 ( raw + 22 );
				break;

			case 29:
				if ( get32 ( raw + 12 ) == target.clipboard )
					target.owns_clipboard = false;
				done = false;
				break;

			case 30:
				answer_selection ( target, raw );
				done = false;
				break;

			case 33:
				if ( get32 ( raw + 8 ) == target.wm_protocols && get32 ( raw + 12 ) == target.wm_delete )
					out.kind = event_kind::CLOSE;
				else
					done = false;
				break;

			default:
				done = false;
				break;

		}

		target.incoming.remove_range ( 0, total );

		if ( done )
			return true;

	}

	return true;

}

void host::x11::claim_clipboard ( display& target, const wchar_t* text, int32_t length ) {

	int32_t room = length * 4 + 4;

	target.clipboard_text.resize ( static_cast < size_t > ( room ) );

	int32_t made = base::utf8_from_wide ( text, length, target.clipboard_text.data ( ), room );

	target.clipboard_text.resize ( static_cast < size_t > ( made > 0 ? made : 0 ) );

	base::list < uint8_t > body;

	put8 ( body, 22 );
	put8 ( body, 0 );
	put16 ( body, 4 );
	put32 ( body, target.window );
	put32 ( body, target.clipboard );
	put32 ( body, 0 );
	request ( target, body );
	flush ( target );
	target.owns_clipboard = true;

}

void host::x11::answer_selection ( display& target, const uint8_t* raw ) {

	uint32_t time = get32 ( raw + 4 );
	uint32_t requestor = get32 ( raw + 12 );
	uint32_t selection = get32 ( raw + 16 );
	uint32_t wanted = get32 ( raw + 20 );
	uint32_t property = get32 ( raw + 24 );
	base::list < uint8_t > body;

	if ( !property )
		property = wanted;

	bool served = false;

	if ( selection == target.clipboard && target.owns_clipboard ) {

		if ( wanted == target.targets ) {

			put8 ( body, 18 );
			put8 ( body, 0 );
			put16 ( body, 6 + 3 );
			put32 ( body, requestor );
			put32 ( body, property );
			put32 ( body, 4 );
			put8 ( body, 32 );
			put8 ( body, 0 );
			put16 ( body, 0 );
			put32 ( body, 3 );
			put32 ( body, target.targets );
			put32 ( body, target.utf8 );
			put32 ( body, 31 );
			request ( target, body );
			served = true;

		} else if ( wanted == target.utf8 || wanted == 31 ) {

			uint32_t length = static_cast < uint32_t > ( target.clipboard_text.size ( ) );

			put8 ( body, 18 );
			put8 ( body, 0 );
			put16 ( body, 6 + ( length + 3 ) / 4 );
			put32 ( body, requestor );
			put32 ( body, property );
			put32 ( body, wanted );
			put8 ( body, 8 );
			put8 ( body, 0 );
			put16 ( body, 0 );
			put32 ( body, length );

			for ( char c : target.clipboard_text )
				body.push ( static_cast < uint8_t > ( c ) );

			pad4 ( body );
			request ( target, body );
			served = true;

		}

	}

	body.clear ( );
	put8 ( body, 25 );
	put8 ( body, 0 );
	put16 ( body, 11 );
	put32 ( body, requestor );
	put32 ( body, 0 );
	put8 ( body, 31 );
	put8 ( body, 0 );
	put16 ( body, 0 );
	put32 ( body, time );
	put32 ( body, requestor );
	put32 ( body, selection );
	put32 ( body, wanted );
	put32 ( body, served ? property : 0 );
	put32 ( body, 0 );
	put32 ( body, 0 );
	put32 ( body, 0 );
	request ( target, body );
	flush ( target );

}

bool host::x11::fetch_clipboard ( display& target, base::list < wchar_t >& out ) {

	out.clear ( );

	if ( target.owns_clipboard ) {

		int32_t made = base::wide_from_utf8 ( target.clipboard_text.data ( ), static_cast < int32_t > ( target.clipboard_text.size ( ) ), nullptr, 0 );

		out.resize ( static_cast < size_t > ( made > 0 ? made : 0 ) );

		if ( made > 0 )
			base::wide_from_utf8 ( target.clipboard_text.data ( ), static_cast < int32_t > ( target.clipboard_text.size ( ) ), out.data ( ), made );

		return true;

	}

	base::list < uint8_t > body;

	put8 ( body, 24 );
	put8 ( body, 0 );
	put16 ( body, 6 );
	put32 ( body, target.window );
	put32 ( body, target.clipboard );
	put32 ( body, target.utf8 );
	put32 ( body, target.paste_property );
	put32 ( body, 0 );
	request ( target, body );
	flush ( target );

	bool notified = false;
	bool converted = false;

	for ( int32_t rounds = 0; rounds < 50 && !notified; rounds++ ) {

		size_t at = 0;

		while ( target.incoming.size ( ) >= at + 32 ) {

			const uint8_t* raw = target.incoming.data ( ) + at;
			uint8_t code = raw [ 0 ] & 0x7F;
			size_t total = code == 1 ? 32 + static_cast < size_t > ( get32 ( raw + 4 ) ) * 4 : 32;

			if ( target.incoming.size ( ) < at + total )
				break;

			if ( code == 31 && get32 ( raw + 8 ) == target.window && get32 ( raw + 12 ) == target.clipboard ) {

				converted = get32 ( raw + 20 ) != 0;
				notified = true;
				target.incoming.remove_range ( at, total );

				break;

			}

			at += total;

		}

		if ( notified )
			break;

		if ( readable ( target.socket, 10 ) )
			receive ( target );

	}

	if ( !converted )
		return false;

	body.clear ( );
	put8 ( body, 20 );
	put8 ( body, 1 );
	put16 ( body, 6 );
	put32 ( body, target.window );
	put32 ( body, target.paste_property );
	put32 ( body, 0 );
	put32 ( body, 0 );
	put32 ( body, 1 << 22 );
	request ( target, body );
	flush ( target );

	base::list < uint8_t > answer;

	if ( !wait_reply ( target, answer ) || answer.size ( ) < 32 || answer [ 1 ] != 8 )
		return false;

	uint32_t length = get32 ( answer.data ( ) + 16 );

	if ( 32 + static_cast < size_t > ( length ) > answer.size ( ) )
		return false;

	int32_t made = base::wide_from_utf8 ( reinterpret_cast < const char* > ( answer.data ( ) + 32 ), static_cast < int32_t > ( length ), nullptr, 0 );

	out.resize ( static_cast < size_t > ( made > 0 ? made : 0 ) );

	if ( made > 0 )
		base::wide_from_utf8 ( reinterpret_cast < const char* > ( answer.data ( ) + 32 ), static_cast < int32_t > ( length ), out.data ( ), made );

	return true;

}

#endif
