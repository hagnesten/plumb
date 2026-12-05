#pragma once

#include "loader/binary/binary.h"

namespace loader {

	enum class script_kind : uint8_t {

		python,
		lua51,
		lua52,
		lua53,
		lua54,
		luajit

	};

	struct script_function {

		uint64_t address = 0;
		uint64_t size = 0;
		base::text name;
		base::list < base::text > constants;
		base::list < base::text > names;
		base::list < base::text > locals;
		base::list < base::text > cells;
		base::list < int32_t > children;
		uint32_t line = 0;
		int32_t parent = -1;

	};

	struct script_image {

		script_kind kind = script_kind::python;
		int32_t minor = 0;
		uint32_t magic = 0;
		bool big = false;
		base::list < script_function > functions;

		int32_t function_at ( uint64_t address ) const;

	};

	void script_release ( binary& file );

	void script_layout ( binary& file, uint64_t header );

}