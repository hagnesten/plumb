#include "host/x11/launch/launch.h"

#if defined ( __linux__ )

#include "host/headless/capture.h"
#include "platform/process/process.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/utf8/utf8.h"

ui::app* host::program = nullptr;

render::gpu* host::device = nullptr;

bool host::software_only = true;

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

	if ( options.open_path )
		server->open_file ( options.open_path );

	release_options ( options );

	return server->serve_mcp ( );

}

bool host::start_renderer ( ) {

	device = new render::gpu ( );

	if ( device->setup ( true ) )
		return true;

	fail ( L"Plumb could not start its renderer." );

	return false;

}

bool host::start_window ( launch_options& options ) {

	( void ) options;

	fail ( L"Plumb's Linux window isn't ready yet. Use the command line: plumb --decompile <file> --out <file>, --analyze, --disasm, --psc, or --mcp." );

	return false;

}

void host::register_window_class ( ) {

}

void host::create_program ( ) {

	program = new ui::app ( );
	program->load_settings ( );

}

bool host::create_main_window ( ) {

	return false;

}

void host::style_main_window ( ) {

}

void host::restore_placement ( ) {

}

bool host::attach_surface ( ) {

	return false;

}

void host::start_frame_timer ( ) {

}

void host::show_main_window ( ) {

}

void host::fail ( const wchar_t* message ) {

	report ( message );

}

int32_t host::end ( int32_t code ) {

	if ( program )
		program->shutdown ( );

	return code;

}

void host::run_loop ( ) {

}

#endif
