#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct fdt_info {

		uint32_t total = 0;
		uint32_t structure = 0;
		uint32_t strings = 0;
		uint32_t reserved = 0;
		uint32_t version = 0;
		uint32_t structure_size = 0;
		uint32_t strings_size = 0;

	};

	struct fdt_property {

		base::text path;
		base::text name;
		uint64_t value = 0;
		uint32_t length = 0;

	};

	struct fdt_tree {

		base::list < fdt_property > properties;
		base::list < base::text > nodes;
		base::list < uint64_t > node_offsets;

	};

	bool fdt_header ( const uint8_t* data, uint64_t size, fdt_info& out );

	bool fdt_walk ( const uint8_t* data, uint64_t size, const fdt_info& info, fdt_tree& out );

	const fdt_property* fdt_find ( const fdt_tree& tree, const wchar_t* path, const wchar_t* name );

	bool fdt_text ( const uint8_t* data, uint64_t size, const fdt_property* item, wchar_t* out, int32_t room );

	bool fdt_number ( const uint8_t* data, uint64_t size, const fdt_property* item, uint64_t& out );

	bool fdt_parse ( binary& file );

}