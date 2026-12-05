#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct unreal_name {

		uint32_t index = 0;
		base::text text;

	};

	struct unreal_object {

		uint64_t address = 0;
		uint32_t name = 0;
		uint32_t class_name = 0;

	};

	bool unreal_read ( const binary& file, uint64_t address, void* out, uint32_t count );

	uint64_t unreal_pointer ( const binary& file, uint64_t address );

	uint64_t unreal_find_pool ( const binary& file );

	int32_t unreal_walk_names ( const binary& file, uint64_t pool, int32_t limit, base::list < unreal_name >& out );

	const wchar_t* unreal_name_of ( const base::list < unreal_name >& names, uint32_t index );

	uint64_t unreal_find_objects ( const binary& file );

	int32_t unreal_walk_objects ( const binary& file, uint64_t array, int32_t limit, base::list < unreal_object >& out );

	bool unreal_dump_apply ( binary& file );

}