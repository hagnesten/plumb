#pragma once

#include "base/types/types.h"
#include "base/writer/writer.h"

namespace decompiler::managed {

	struct known_member {

		const char* name;
		int64_t value;

	};

	struct known_enum {

		const char* space;
		const char* name;
		bool flags;
		const known_member* members;
		int32_t count;

	};

	extern const known_enum known_enums [ ];

	extern const int32_t known_enum_count;

	const known_enum* find_known_enum ( const char* space, const char* name );

	const known_enum* find_known_enum_serialized ( const uint8_t* text, uint32_t length );

	bool known_enum_text ( const known_enum& item, int64_t value, base::writer& out );

}