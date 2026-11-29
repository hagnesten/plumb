#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace platform {

	struct folder_entry {

		base::text name;
		bool folder = false;

	};

	bool list_folder ( const wchar_t* path, base::list < folder_entry >& out );

	struct mapping {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		void* file = nullptr;
		void* section = nullptr;

	};

	constexpr int64_t no_file = -1;

	int64_t open_read ( const wchar_t* path );

	int64_t open_write ( const wchar_t* path );

	int64_t open_keep ( const wchar_t* path );

	int64_t file_size ( int64_t file );

	int64_t read ( int64_t file, void* into, uint64_t size );

	int64_t read_some ( int64_t file, void* into, uint32_t size );

	int64_t write ( int64_t file, const void* from, uint64_t size );

	bool flush ( int64_t file );

	void close ( int64_t file );

	bool map_file ( const wchar_t* path, bool private_copy, mapping& out );

	void unmap_file ( mapping& item );

	bool exists ( const wchar_t* path );

	bool is_folder ( const wchar_t* path );

	bool make_folder ( const wchar_t* path );

	bool remove_file ( const wchar_t* path );

	bool replace_file ( const wchar_t* from, const wchar_t* to );

	int32_t environment ( const wchar_t* name, wchar_t* out, int32_t room );

	int32_t settings_folder ( wchar_t* out, int32_t room );

	wchar_t path_separator ( );

}
