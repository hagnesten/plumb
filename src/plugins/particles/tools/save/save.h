#pragma once

#include "plugins/particles/core/core.h"

namespace particles {

	constexpr int32_t editor_change_limit = 200;

	constexpr int32_t game_root_count = 6;

	extern const wchar_t* const game_roots [ game_root_count ];

	const wchar_t* game_path_start ( const wchar_t* path );

	void native_path ( const wchar_t* path, base::writer& out );

	bool make_folders ( const wchar_t* path );

	bool write_bytes ( const wchar_t* path, const base::list < uint8_t >& bytes );

	bool read_bytes_from_disk ( const wchar_t* path, base::list < uint8_t >& out );

}