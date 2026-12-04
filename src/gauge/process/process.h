#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "gauge/source/source.h"

namespace gauge {

	struct process_entry {

		uint32_t id = 0;
		base::text name;

	};

	struct process_handle {

		void* handle = nullptr;
		uint32_t id = 0;
		bool wide = true;
		base::text name;

	};

	int32_t list_processes ( base::list < process_entry >& out );

	bool open_process ( process_handle& target, uint32_t id, const wchar_t* name );

	void close_process ( process_handle& target );

	bool process_open ( const process_handle& target );

	source process_source ( process_handle& target );

	int32_t process_regions ( void* context, base::list < region >& out );

	bool process_read ( void* context, uint64_t address, void* out, size_t size );

	bool process_write ( void* context, uint64_t address, const void* data, size_t size );

	int32_t process_modules ( void* context, base::list < module_span >& out );

	bool process_alive ( const process_handle& target );

#if defined ( __linux__ )
	bool read_proc_file ( uint32_t id, const char* leaf, base::list < char >& out );

	uint64_t parse_hex_field ( const char*& at );
#endif

}
