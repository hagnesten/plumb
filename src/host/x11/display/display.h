#pragma once

#include "base/list/list.h"

namespace host::x11 {

	enum class event_kind : int32_t {

		NONE,
		KEY_DOWN,
		KEY_UP,
		BUTTON_DOWN,
		BUTTON_UP,
		MOTION,
		ENTER,
		LEAVE,
		FOCUS_IN,
		FOCUS_OUT,
		EXPOSE,
		RESIZE,
		CLOSE,

	};

	struct event {

		event_kind kind = event_kind::NONE;
		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t root_x = 0;
		int32_t root_y = 0;
		uint32_t detail = 0;
		uint32_t state = 0;
		uint32_t keysym = 0;

	};

	struct display {

		int64_t socket = -1;
		uint32_t id_base = 0;
		uint32_t id_mask = 0;
		uint32_t next_id = 1;
		uint32_t root = 0;
		uint32_t root_visual = 0;
		uint8_t root_depth = 24;
		uint32_t window = 0;
		uint32_t gc = 0;
		uint32_t max_request = 65535;
		uint16_t sequence = 0;
		uint8_t min_keycode = 8;
		uint8_t max_keycode = 255;
		uint8_t syms_per_code = 0;
		base::list < uint32_t > keysyms;
		uint32_t wm_protocols = 0;
		uint32_t wm_delete = 0;
		uint32_t utf8 = 0;
		uint32_t cursor_font = 0;
		uint32_t cursors [ 8 ] = { };
		int32_t cursor_shape = -1;
		int32_t screen_width = 0;
		int32_t screen_height = 0;
		uint32_t clipboard = 0;
		uint32_t targets = 0;
		uint32_t paste_property = 0;
		bool owns_clipboard = false;
		base::list < char > clipboard_text;
		base::list < uint8_t > incoming;
		base::list < uint8_t > outgoing;

	};

	struct poll_watch {

		int32_t fd;
		int16_t events;
		int16_t returned;

	};

	struct unix_address {

		uint16_t family;
		char path [ 108 ];

	};

	bool connect ( display& target );

	void disconnect ( display& target );

	uint32_t make_id ( display& target );

	bool create_window ( display& target, int32_t width, int32_t height, const wchar_t* title );

	void set_title ( display& target, const wchar_t* title );

	uint32_t intern ( display& target, const char* name );

	void put_image ( display& target, const uint8_t* bgra, int32_t stride, int32_t x, int32_t y, int32_t width, int32_t height );

	bool flush ( display& target );

	bool wait ( display& target, int32_t milliseconds );

	bool next_event ( display& target, event& out );

	uint32_t keysym_of ( const display& target, uint8_t keycode, bool shifted );

	void begin_move ( display& target, int32_t root_x, int32_t root_y, int32_t direction, int32_t button );

	void toggle_maximize ( display& target );

	void minimize ( display& target );

	void set_cursor ( display& target, int32_t shape );

	void claim_clipboard ( display& target, const wchar_t* text, int32_t length );

	bool fetch_clipboard ( display& target, base::list < wchar_t >& out );

	void answer_selection ( display& target, const uint8_t* raw );

	void put8 ( base::list < uint8_t >& out, uint32_t value );

	void put16 ( base::list < uint8_t >& out, uint32_t value );

	void put32 ( base::list < uint8_t >& out, uint32_t value );

	void pad4 ( base::list < uint8_t >& out );

	uint16_t get16 ( const uint8_t* at );

	uint32_t get32 ( const uint8_t* at );

	bool send_all ( int64_t socket, const uint8_t* data, size_t size );

	bool readable ( int64_t socket, int32_t milliseconds );

	bool receive ( display& target );

	bool read_cookie ( const char* display_number, base::list < uint8_t >& name, base::list < uint8_t >& data );

	bool wait_reply ( display& target, base::list < uint8_t >& reply );

	void request ( display& target, const base::list < uint8_t >& body );

	void client_message ( display& target, uint32_t type, const uint32_t* data );

}
