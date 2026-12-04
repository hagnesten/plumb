#include "gauge/live/live.h"
#include "debugger/control/session/session.h"
#include "debugger/target/memory/memory.h"
#include "debugger/target/regions/regions.h"
#include "debugger/target/modules/modules.h"
#include "debugger/remote/session/session.h"

gauge::source gauge::live_source ( int32_t pointer_size ) {

	source made;

	if ( !debugger::active ( ) )
		return made;

	made.regions = live_regions;
	made.read = live_read;
	made.write = live_write;
	made.modules = live_modules;
	made.pointer_size = pointer_size == 4 ? 4 : 8;

#if defined ( _WIN32 )

	made.threaded = !debugger::remote::engaged ( );

#endif

	return made;

}

int32_t gauge::live_regions ( void* context, base::list < region >& out ) {

	base::list < debugger::memory_region > areas;

	out.clear ( );
	debugger::regions ( areas );

	for ( const debugger::memory_region& area : areas ) {

		region& item = out.emplace ( );

		item.base = area.base;
		item.size = area.size;
		item.writable = area.writable;
		item.executable = area.executable;
		item.image = area.image;

	}

	return out.count ( );

}

bool gauge::live_read ( void* context, uint64_t address, void* out, size_t size ) {

	return debugger::read_memory ( address, out, size );

}

bool gauge::live_write ( void* context, uint64_t address, const void* data, size_t size ) {

	return debugger::write_memory ( address, data, size );

}

int32_t gauge::live_modules ( void* context, base::list < module_span >& out ) {

	base::list < debugger::module_info > found;

	out.clear ( );
	debugger::modules ( found );

	for ( const debugger::module_info& item : found ) {

		module_span& span = out.emplace ( );

		const wchar_t* leaf = item.path;

		for ( const wchar_t* at = item.path; *at; at++ ) {

			if ( *at == L'\\' || *at == L'/' )
				leaf = at + 1;

		}

		span.name.set ( leaf );
		span.base = item.base;
		span.size = item.size;

	}

	return out.count ( );

}
