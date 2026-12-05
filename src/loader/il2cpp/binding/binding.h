#pragma once

#include "loader/binary/binary.h"
#include "loader/il2cpp/metadata/metadata.h"

namespace loader {

	struct il2cpp_typing;

	struct il2cpp_module {

		base::text name;
		uint64_t address = 0;
		uint64_t pointers = 0;
		uint32_t count = 0;

	};

	struct il2cpp_string_hit {

		uint64_t address = 0;
		int32_t image = 0;

	};

	struct il2cpp_named {

		uint64_t address = 0;
		base::text name;
		int32_t definition = -1;
		int32_t method = -1;

	};

	bool il2cpp_metadata_path ( const wchar_t* binary_path, base::writer& out );

	bool il2cpp_read_pointer ( const binary& file, uint64_t address, uint32_t width, uint64_t& out );

	bool il2cpp_in_code ( const binary& file, uint64_t address );

	int32_t il2cpp_find_modules ( const binary& file, const il2cpp_metadata& m, base::list < il2cpp_module >& out );

	int32_t il2cpp_collect ( const il2cpp_typing& t, const base::list < il2cpp_module >& modules, base::list < il2cpp_named >& out );

	int32_t il2cpp_bind ( binary& file, const il2cpp_metadata& m, const wchar_t* label );

	bool il2cpp_apply ( binary& file );

}