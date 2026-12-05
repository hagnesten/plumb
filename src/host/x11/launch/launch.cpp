#include "host/x11/launch/launch.h"

#if defined ( __linux__ )

#include "host/headless/capture.h"
#include "platform/process/process.h"
#include "platform/files/files.h"
#include "platform/desktop/desktop.h"
#include "platform/keys/keys.h"
#include "render/raster/raster.h"
#include "base/strings/strings.h"
#include "base/utf8/utf8.h"
#include "base/clock/clock.h"

ui::app* host::program = nullptr;

render::gpu* host::device = nullptr;

bool host::software_only = true;

host::x11::display* host::screen = nullptr;

bool host::running = true;

base::list < uint8_t > host::frame_bytes;

void host::report ( const wchar_t* message ) {

	char text [ 2048 ];
	int32_t length = base::utf8_from_wide ( message, -1, text, sizeof ( text ) - 1 );

	if ( length > 0 ) {

		text [ length - 1 ] = '\n';
		platform::write ( 2, text, static_cast < uint64_t > ( length ) );

	}

}

void host::begin ( ) {

}

void host::claim_clipboard_text ( const wchar_t* text, int32_t length ) {

	if ( screen )
		x11::claim_clipboard ( *screen, text, length );

}

bool host::fetch_clipboard_text ( base::list < wchar_t >& out ) {

	return screen && x11::fetch_clipboard ( *screen, out );

}

bool host::run_debug_modes ( ) {

	return debug_main ( );

}

host::launch_options host::read_options ( ) {

	launch_options options;
	int32_t count = platform::arguments ( options.arguments );

	for ( int32_t i = 1; options.arguments && i < count; i++ ) {

		const wchar_t* item = options.arguments [ i ];

		if ( base::same_text ( item, L"--mcp" ) )
			options.serve = true;
		else if ( base::same_text ( item, L"--no-jit" ) )
			options.no_jit = true;
		else if ( item [ 0 ] != L'-' )
			options.open_path = item;

	}

	return options;

}

void host::release_options ( launch_options& options ) {

	options.arguments = nullptr;
	options.open_path = nullptr;

}

int32_t host::serve_mcp ( launch_options& options ) {

	ui::app* server = new ui::app ( );

	server->setup ( nullptr, nullptr );
	server->script_no_jit = options.no_jit;

	if ( options.open_path )
		server->open_file ( options.open_path );

	release_options ( options );

	return server->serve_mcp ( );

}

bool host::start_renderer ( ) {

	device = new render::gpu ( );

	if ( device->setup ( true ) )
		return true;

	fail ( L"Plumb could not find a TrueType font. Install fonts-ubuntu, fonts-dejavu or fonts-noto." );

	return false;

}

bool host::start_window ( launch_options& options ) {

	screen = new x11::display ( );

	if ( !x11::connect ( *screen ) ) {

		fail ( L"Plumb could not connect to an X server. Run it inside an X11 or XWayland session (DISPLAY must be set)." );

		return false;

	}

	if ( !start_renderer ( ) )
		return false;

	create_program ( );

	if ( !program->setup ( device, screen ) ) {

		fail ( L"Plumb could not set up its interface." );

		return false;

	}

	int32_t width = base::min ( 1440, screen->screen_width > 100 ? screen->screen_width - 80 : 1440 );
	int32_t height = base::min ( 900, screen->screen_height > 100 ? screen->screen_height - 80 : 900 );

	if ( !x11::create_window ( *screen, width, height, L"Plumb" ) ) {

		fail ( L"Plumb could not create its window." );

		return false;

	}

	program->resize ( width, height, 1.0f );
	platform::clipboard_link.claim = &claim_clipboard_text;
	platform::clipboard_link.fetch = &fetch_clipboard_text;
	program->script_no_jit = options.no_jit;

	if ( options.open_path )
		program->open_file ( options.open_path );

	release_options ( options );
	render_frame ( );

	return true;

}

void host::register_window_class ( ) {

}

void host::create_program ( ) {

	program = new ui::app ( );
	program->load_settings ( );

}

bool host::create_main_window ( ) {

	return screen && screen->window;

}

void host::style_main_window ( ) {

}

void host::restore_placement ( ) {

}

bool host::attach_surface ( ) {

	return true;

}

void host::start_frame_timer ( ) {

}

void host::show_main_window ( ) {

	render_frame ( );

}

void host::fail ( const wchar_t* message ) {

	report ( message );

}

int32_t host::end ( int32_t code ) {

	if ( program )
		program->shutdown ( );

	return code;

}

uint32_t host::virtual_key ( uint32_t keysym ) {

	if ( keysym >= 'a' && keysym <= 'z' )
		return keysym - 32;

	if ( ( keysym >= 'A' && keysym <= 'Z' ) || ( keysym >= '0' && keysym <= '9' ) )
		return keysym;

	switch ( keysym ) {

		case 0xFF08: return keys::BACK;
		case 0xFF09: case 0xFE20: return keys::TAB;
		case 0xFF0D: case 0xFF8D: return keys::RETURN;
		case 0xFF1B: return keys::ESCAPE;
		case 0x20: return keys::SPACE;
		case 0xFF55: return keys::PRIOR;
		case 0xFF56: return keys::NEXT;
		case 0xFF57: return keys::END;
		case 0xFF50: return keys::HOME;
		case 0xFF51: return keys::LEFT;
		case 0xFF52: return keys::UP;
		case 0xFF53: return keys::RIGHT;
		case 0xFF54: return keys::DOWN;
		case 0xFF63: return keys::INSERT;
		case 0xFFFF: return keys::DELETE_KEY;
		case 0xFFAB: return keys::ADD;
		case 0xFFAD: return keys::SUBTRACT;
		case 0xFFAA: return keys::MULTIPLY;
		case 0xFFAF: return keys::DIVIDE;
		case 0xFFE1: case 0xFFE2: return keys::SHIFT;
		case 0xFFE3: case 0xFFE4: return keys::CONTROL;
		case 0xFFE9: case 0xFFEA: return keys::MENU;
		case ';': case ':': return keys::OEM_1;
		case '=': case '+': return keys::OEM_PLUS;
		case ',': case '<': return keys::OEM_COMMA;
		case '-': case '_': return keys::OEM_MINUS;
		case '.': case '>': return keys::OEM_PERIOD;
		case '/': case '?': return keys::OEM_2;
		case '`': case '~': return keys::OEM_3;
		case '[': case '{': return keys::OEM_4;
		case '\\': case '|': return keys::OEM_5;
		case ']': case '}': return keys::OEM_6;
		case '\'': case '"': return keys::OEM_7;
		default: break;

	}

	if ( keysym >= 0xFFBE && keysym <= 0xFFC9 )
		return keys::F1 + ( keysym - 0xFFBE );

	if ( keysym >= 0xFFB0 && keysym <= 0xFFB9 )
		return keys::NUMPAD0 + ( keysym - 0xFFB0 );

	return 0;

}

wchar_t host::typed_character ( uint32_t keysym ) {

	if ( keysym >= 0x20 && keysym <= 0x7E )
		return static_cast < wchar_t > ( keysym );

	if ( keysym >= 0xA0 && keysym <= 0xFF )
		return static_cast < wchar_t > ( keysym );

	if ( ( keysym & 0xFF000000u ) == 0x01000000u && ( keysym & 0xFFFFFF ) < 0x10000 )
		return static_cast < wchar_t > ( keysym & 0xFFFF );

	if ( keysym >= 0xFFB0 && keysym <= 0xFFB9 )
		return static_cast < wchar_t > ( L'0' + ( keysym - 0xFFB0 ) );

	return 0;

}

void host::handle ( const x11::event& item ) {

	switch ( item.kind ) {

		case x11::event_kind::MOTION:
			program->mouse_move ( static_cast < float > ( item.x ), static_cast < float > ( item.y ) );
			break;

		case x11::event_kind::LEAVE:
			program->mouse_leave ( );
			break;

		case x11::event_kind::BUTTON_DOWN:
		case x11::event_kind::BUTTON_UP: {

			bool down = item.kind == x11::event_kind::BUTTON_DOWN;

			if ( item.detail >= 4 && item.detail <= 7 ) {

				if ( down )
					program->mouse_wheel ( item.detail == 4 || item.detail == 6 ? 1.0f : -1.0f, item.detail >= 6, ( item.state & 4 ) != 0 );

				break;

			}

			int32_t button = item.detail == 1 ? 0 : ( item.detail == 3 ? 1 : ( item.detail == 2 ? 2 : ( item.detail == 8 ? 3 : 4 ) ) );

			if ( down && button == 0 ) {

				const int32_t edge = 6;
				bool left = item.x < edge;
				bool right = item.x >= program->width - edge;
				bool top = item.y < edge;
				bool bottom = item.y >= program->height - edge;
				int32_t direction = top ? ( left ? 0 : ( right ? 2 : 1 ) ) : ( bottom ? ( left ? 6 : ( right ? 4 : 5 ) ) : ( left ? 7 : ( right ? 3 : -1 ) ) );

				if ( direction >= 0 && !program->maximized ) {

					x11::begin_move ( *screen, item.root_x, item.root_y, direction, 1 );

					break;

				}

				if ( program->hit_test ( static_cast < float > ( item.x ), static_cast < float > ( item.y ) ) == ui::hit::CAPTION ) {

					x11::begin_move ( *screen, item.root_x, item.root_y, 8, 1 );

					break;

				}

			}

			program->mouse_move ( static_cast < float > ( item.x ), static_cast < float > ( item.y ) );

			if ( down || button == 0 )
				program->mouse_button ( button, down );

			break;

		}

		case x11::event_kind::KEY_DOWN:
		case x11::event_kind::KEY_UP: {

			bool down = item.kind == x11::event_kind::KEY_DOWN;
			uint32_t code = virtual_key ( item.keysym );

			if ( code )
				platform::note_key ( code, down );

			if ( !down )
				break;

			bool control = ( item.state & 4 ) != 0;
			bool shift = ( item.state & 1 ) != 0;
			bool alt = ( item.state & 8 ) != 0;

			platform::note_key ( keys::CONTROL, control );
			platform::note_key ( keys::SHIFT, shift );
			platform::note_key ( keys::MENU, alt );

			if ( code && code != keys::SHIFT && code != keys::CONTROL && code != keys::MENU )
				program->key ( code, control, shift, alt );

			wchar_t typed = typed_character ( item.keysym );

			if ( typed && !control && !alt )
				program->character ( typed );
			else if ( code == keys::BACK && !control )
				program->character ( L'\b' );

			break;

		}

		case x11::event_kind::FOCUS_IN:
		case x11::event_kind::FOCUS_OUT:
			program->set_focus ( item.kind == x11::event_kind::FOCUS_IN );
			break;

		case x11::event_kind::RESIZE:

			if ( item.width > 0 && item.height > 0 && ( item.width != program->width || item.height != program->height ) )
				program->resize ( item.width, item.height, 1.0f );

			break;

		case x11::event_kind::CLOSE:

			if ( program->can_close ( ) )
				running = false;

			break;

		default:
			break;

	}

	program->pending = base::max ( program->pending, 1 );

}

void host::render_frame ( ) {

	program->frame ( base::seconds ( ) );

	int32_t width = program->width;
	int32_t height = program->height;

	if ( !device->chrome.pixels || width <= 0 || height <= 0 )
		return;

	render::pixel_target pixels;

	pixels.pixels = device->chrome.pixels;
	pixels.width = device->chrome.width;
	pixels.height = device->chrome.height;
	frame_bytes.resize ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) * 4 );
	render::raster_bgra ( pixels, frame_bytes.data ( ), width * 4, width, height, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), false );
	x11::put_image ( *screen, frame_bytes.data ( ), width * 4, 0, 0, width, height );

	ui::request asked = program->take_request ( );

	if ( asked == ui::request::CLOSE && program->can_close ( ) )
		running = false;
	else if ( asked == ui::request::MAXIMIZE ) {

		x11::toggle_maximize ( *screen );
		program->set_maximized ( !program->maximized );

	} else if ( asked == ui::request::MINIMIZE )
		x11::minimize ( *screen );
	else if ( asked == ui::request::OPEN || asked == ui::request::COMPARE || asked == ui::request::SCRIPT )
		program->open_path_prompt ( asked );

	x11::set_cursor ( *screen, static_cast < int32_t > ( program->cursor ( ) ) );

}

void host::run_loop ( ) {

	double last = 0.0;

	while ( running ) {

		bool busy = program->busy ( );
		double wake = program->wake_after ( );
		int32_t timeout = busy ? 8 : ( wake > 0.0 ? static_cast < int32_t > ( wake * 1000.0 ) + 1 : 250 );

		if ( x11::wait ( *screen, timeout ) ) {

			x11::event item;

			if ( !x11::next_event ( *screen, item ) )
				break;

			if ( item.kind != x11::event_kind::NONE )
				handle ( item );

			while ( screen->incoming.size ( ) >= 32 && x11::next_event ( *screen, item ) ) {

				if ( item.kind != x11::event_kind::NONE )
					handle ( item );

			}

		}

		if ( program->analysis_thread && __atomic_load_n ( &program->analysis_done, __ATOMIC_ACQUIRE ) && ( program->building || !program->analysis_applied ) )
			program->analysis_finished ( );

		double now = base::seconds ( );

		if ( ( program->busy ( ) || program->pending > 0 ) && now - last >= 1.0 / 60.0 ) {

			last = now;
			render_frame ( );

		}

	}

}

#endif