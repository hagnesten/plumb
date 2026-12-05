#pragma once

#include "gauge/source/source.h"

namespace gauge {

	struct object_type {

		base::text name;
		base::list < base::text > bases;
		uint64_t vtable = 0;
		uint64_t locator = 0;
		int64_t offset = 0;
		bool itanium = false;

	};

	bool read_ascii ( const source& from, uint64_t address, char* out, int32_t room );

	bool msvc_object ( const source& from, uint64_t vtable, object_type& out );

	bool itanium_name ( const source& from, uint64_t typeinfo, wchar_t* out, int32_t room );

	bool itanium_object ( const source& from, uint64_t vtable, object_type& out );

	bool identify_object ( const source& from, uint64_t object, object_type& out );

}
