#pragma once

#include "plugins/particles/core/core.h"

namespace particles {

	constexpr int32_t import_index_rate = 8;

	constexpr int32_t import_fork_depth = 6;

	constexpr uint8_t import_loads = 1;

	constexpr uint8_t import_missing = 2;

	constexpr int64_t import_index_room = 64ll * 1024 * 1024;

	void game_path_of ( const wchar_t* entry_path, base::writer& out );

	void merge_conflicts ( const assets::kv3_tree& ours, const assets::kv3_tree& theirs, base::text& out );

	uint64_t import_index_key ( const base::list < const wchar_t* >& paths );

	void import_index_write ( uint64_t key, const base::list < base::text >& words, const base::list < uint8_t >& ready, base::list < uint8_t >& out );

	bool import_index_read ( const char* text, int64_t length, uint64_t key, base::list < base::text >& words, base::list < uint8_t >& ready );

	const wchar_t* path_leaf ( const wchar_t* path );

}