#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace procinfo {

#if defined ( _WIN32 )
	struct native_calls {

		bool ready = false;
		long ( __stdcall* query_process ) ( void* process, int32_t kind, void* out, uint32_t size, uint32_t* written ) = nullptr;
		long ( __stdcall* query_thread ) ( void* thread, int32_t kind, void* out, uint32_t size, uint32_t* written ) = nullptr;
		long ( __stdcall* query_system ) ( int32_t kind, void* out, uint32_t size, uint32_t* written ) = nullptr;
		long ( __stdcall* query_object ) ( void* handle, int32_t kind, void* out, uint32_t size, uint32_t* written ) = nullptr;

	};

	extern native_calls native;

	bool load_native ( );

	bool system_query ( int32_t kind, base::list < uint8_t >& out );

	void* open_target ( uint32_t id, bool duplicate );

	void close_target ( void* handle );

	bool read_target ( void* handle, uint64_t address, void* out, size_t size );

	bool read_unicode ( void* handle, uint64_t address, uint32_t length, base::text& out );

	void device_to_dos ( const wchar_t* device, base::text& out );
#elif defined ( __linux__ )
	int32_t list_directory ( const char* path, base::list < base::text >& names );

	bool read_link ( const char* path, base::text& out );

	void proc_path ( uint32_t id, const char* leaf, char* out, int32_t room );

	bool read_file ( const char* path, base::list < char >& out );
#endif

	bool process_path ( uint32_t id, base::text& out );

	int32_t process_bits ( uint32_t id );

	uint32_t current_process ( );

}
