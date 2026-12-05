#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace loader {

	struct il2cpp_section {

		uint32_t offset = 0;
		uint32_t size = 0;

	};

	struct il2cpp_metadata {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		int32_t version = 0;
		il2cpp_section strings;
		il2cpp_section methods;
		il2cpp_section parameters;
		il2cpp_section fields;
		il2cpp_section types;
		il2cpp_section images;
		uint32_t type_size = 0;
		uint32_t method_size = 0;
		uint32_t field_size = 0;

	};

	struct il2cpp_type_view {

		int32_t name = -1;
		int32_t space = -1;
		int32_t byval = -1;
		int32_t declaring = -1;
		int32_t parent = -1;
		int32_t element = -1;
		int32_t generic = -1;
		int32_t field_start = -1;
		int32_t method_start = -1;
		uint32_t flags = 0;
		uint32_t bits = 0;
		uint32_t token = 0;
		uint16_t method_count = 0;
		uint16_t field_count = 0;

	};

	struct il2cpp_method_view {

		int32_t name = -1;
		int32_t declaring = -1;
		int32_t returns = -1;
		int32_t parameter_start = -1;
		uint32_t token = 0;
		uint16_t flags = 0;
		uint16_t parameter_count = 0;

	};

	struct il2cpp_parameter_view {

		int32_t name = -1;
		int32_t type = -1;
		uint32_t token = 0;

	};

	struct il2cpp_field_view {

		int32_t name = -1;
		int32_t type = -1;
		uint32_t token = 0;

	};

	struct il2cpp_image_view {

		int32_t name = -1;
		int32_t type_start = 0;
		int32_t type_count = 0;

	};

	uint32_t il2cpp_u32 ( const il2cpp_metadata& m, uint64_t at );

	uint16_t il2cpp_u16 ( const il2cpp_metadata& m, uint64_t at );

	bool il2cpp_open ( const uint8_t* data, uint64_t size, il2cpp_metadata& out );

	const char* il2cpp_string ( const il2cpp_metadata& m, int32_t index );

	int32_t il2cpp_type_count ( const il2cpp_metadata& m );

	int32_t il2cpp_method_count ( const il2cpp_metadata& m );

	int32_t il2cpp_image_count ( const il2cpp_metadata& m );

	int32_t il2cpp_field_count ( const il2cpp_metadata& m );

	bool il2cpp_type ( const il2cpp_metadata& m, int32_t index, il2cpp_type_view& out );

	bool il2cpp_method ( const il2cpp_metadata& m, int32_t index, il2cpp_method_view& out );

	bool il2cpp_image ( const il2cpp_metadata& m, int32_t index, il2cpp_image_view& out );

	int32_t il2cpp_field_name ( const il2cpp_metadata& m, int32_t index );

	int32_t il2cpp_parameter_count ( const il2cpp_metadata& m );

	bool il2cpp_parameter ( const il2cpp_metadata& m, int32_t index, il2cpp_parameter_view& out );

	bool il2cpp_field ( const il2cpp_metadata& m, int32_t index, il2cpp_field_view& out );

}