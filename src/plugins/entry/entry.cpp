#include "plugins/entry/entry.h"

#if defined ( _WIN32 ) && defined ( PLUMB_PLUGIN_DLL )

#include "runtime/startup/startup.h"
#include "platform/embedded/embedded.h"
#include "platform/process/process.h"

extern "C" int _fltused = 0;

runtime_callback runtime::exit_callbacks [ 64 ];

int runtime::exit_callback_count = 0;

extern "C" int atexit ( runtime_callback callback ) {

	if ( runtime::exit_callback_count >= 64 )
		return 1;

	runtime::exit_callbacks [ runtime::exit_callback_count++ ] = callback;

	return 0;

}

extern "C" int _purecall ( ) {

	platform::quit ( 3 );

	return 0;

}

#pragma section ( ".CRT$XCA", long, read )
#pragma section ( ".CRT$XCZ", long, read )

extern "C" __declspec ( allocate ( ".CRT$XCA" ) ) runtime_callback plugin_initializers_begin [ ] = { nullptr };
extern "C" __declspec ( allocate ( ".CRT$XCZ" ) ) runtime_callback plugin_initializers_end [ ] = { nullptr };

extern "C" int __stdcall plugin_entry ( void* module, unsigned long reason, void* ) {

	if ( reason != plugin::attach_process )
		return 1;

	platform::resource_module = module;

	for ( runtime_callback* entry = plugin_initializers_begin + 1; entry < plugin_initializers_end; entry++ ) {

		if ( *entry )
			( *entry ) ( );

	}

	return 1;

}

#endif