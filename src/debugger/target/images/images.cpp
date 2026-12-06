#include "debugger/target/images/images.h"

#if defined ( _WIN32 )

#include "debugger/core/state/state.h"
#include <windows.h>

int32_t debugger::read_image ( base::list < wire::memory_block >& out ) {

	out.clear ( );

	if ( !process )
		return 0;

	uint64_t at = 0x10000;
	int64_t total = 0;
	MEMORY_BASIC_INFORMATION info = { };

	while ( at < 0x7FFFFFFE0000ull && VirtualQueryEx ( process, reinterpret_cast < void* > ( at ), &info, sizeof ( info ) ) == sizeof ( info ) ) {

		uint64_t start = reinterpret_cast < uint64_t > ( info.BaseAddress );
		uint64_t size = info.RegionSize;
		DWORD protect = info.Protect & 0xFF;
		bool writable = protect == PAGE_READWRITE || protect == PAGE_WRITECOPY || protect == PAGE_EXECUTE_READWRITE || protect == PAGE_EXECUTE_WRITECOPY;

		if ( info.State == MEM_COMMIT && writable && !( info.Protect & PAGE_GUARD ) && size <= static_cast < uint64_t > ( image_limit ) && total + static_cast < int64_t > ( size ) <= image_limit ) {

			wire::memory_block& block = out.emplace ( );
			base::list < uint8_t > bytes;
			SIZE_T got = 0;

			bytes.resize_raw ( static_cast < size_t > ( size ) );

			if ( ReadProcessMemory ( process, reinterpret_cast < void* > ( start ), bytes.data ( ), static_cast < SIZE_T > ( size ), &got ) || got > 0 ) {

				block.address = start;
				block.bytes = base::move ( bytes );
				block.bytes.resize_raw ( static_cast < size_t > ( got ) );
				total += static_cast < int64_t > ( got );

			} else
				out.remove_at ( static_cast < size_t > ( out.count ( ) - 1 ) );

		}

		if ( start + size <= at )
			break;

		at = start + size;

	}

	return out.count ( );

}

#else

int32_t debugger::read_image ( base::list < wire::memory_block >& out ) {

	out.clear ( );

	return 0;

}

#endif