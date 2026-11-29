#pragma once

#include "loader/dwarf/context/context.h"

namespace loader::dwarf {

	struct input {

		const wchar_t* name = nullptr;
		const uint8_t* data = nullptr;
		uint64_t size = 0;
		bool compressed = false;

	};

	struct part_name {

		const wchar_t* suffix;
		part which;

	};

	extern const part_name part_names [ 13 ];

	const wchar_t* after_prefix ( const wchar_t* name, const wchar_t* prefix );

	bool unit_part ( part which );

	int32_t part_of ( const wchar_t* name, bool& zdebug );

	bool unpack_elf ( const uint8_t* data, uint64_t size, bool big, bool wide, base::list < uint8_t >& out );

	bool unpack_zdebug ( const uint8_t* data, uint64_t size, base::list < uint8_t >& out );

	void load_sections ( context& state, const input* list, int32_t count );

}
