#pragma once

#include "base/list/list.h"
#include "base/text/text.h"
#include "platform/threads/threads.h"

namespace files {

	extern platform::lock queue_lock;

	extern platform::lock disk_lock;

	extern void* writer;

	extern platform::signal writer_wake;

	uint32_t writer_loop ( void* );

	const wchar_t* folder ( );

	bool read ( const wchar_t* path, base::list < char >& result );

	bool read_limited ( const wchar_t* path, base::list < char >& result, int64_t limit );

	bool write ( const wchar_t* path, const char* data, int32_t size );

	void write_later ( const wchar_t* path, const char* data, int32_t size );

	void settle ( );

	extern base::text pending_path;

	extern base::list < char > pending_data;

	extern bool pending;

	void flush_pending ( );

}