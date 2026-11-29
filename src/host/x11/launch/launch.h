#pragma once

#include "host/launch/launch.h"
#include "host/loop/loop.h"
#include "host/x11/display/display.h"
#include "ui/core/app/app.h"

namespace host {

	extern ui::app* program;

	extern render::gpu* device;

	extern bool software_only;

	extern x11::display* screen;

	extern bool running;

	extern base::list < uint8_t > frame_bytes;

	void report ( const wchar_t* message );

	uint32_t virtual_key ( uint32_t keysym );

	wchar_t typed_character ( uint32_t keysym );

	void handle ( const x11::event& item );

	void render_frame ( );

	void claim_clipboard_text ( const wchar_t* text, int32_t length );

	bool fetch_clipboard_text ( base::list < wchar_t >& out );

}
