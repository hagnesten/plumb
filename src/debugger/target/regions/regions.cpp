#include "debugger/target/regions/regions.h"

#if defined ( _WIN32 )

#include "debugger/core/state/state.h"
#include "debugger/remote/session/session.h"
#include <windows.h>

int32_t debugger::regions ( base::list < memory_region >& out ) {

	if ( remote::engaged ( ) )
		return remote::regions ( out );

	out.clear ( );

	if ( !process )
		return 0;

	uint64_t at = 0;

	for ( int32_t guard = 0; guard < 200000; guard++ ) {

		MEMORY_BASIC_INFORMATION info = { };

		if ( !VirtualQueryEx ( process, reinterpret_cast < void* > ( at ), &info, sizeof ( info ) ) )
			break;

		uint64_t base = reinterpret_cast < uint64_t > ( info.BaseAddress );
		uint64_t size = static_cast < uint64_t > ( info.RegionSize );
		DWORD protect = info.Protect & 0xFF;
		bool readable = info.State == MEM_COMMIT && !( info.Protect & PAGE_GUARD ) && protect != PAGE_NOACCESS && protect != 0;

		if ( readable ) {

			memory_region& item = out.emplace ( );

			item.base = base;
			item.size = size;
			item.writable = protect == PAGE_READWRITE || protect == PAGE_WRITECOPY || protect == PAGE_EXECUTE_READWRITE || protect == PAGE_EXECUTE_WRITECOPY;
			item.executable = protect == PAGE_EXECUTE || protect == PAGE_EXECUTE_READ || protect == PAGE_EXECUTE_READWRITE || protect == PAGE_EXECUTE_WRITECOPY;
			item.image = info.Type == MEM_IMAGE;

		}

		if ( base + size <= at || size == 0 )
			break;

		at = base + size;

	}

	return out.count ( );

}

#endif
