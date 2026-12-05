#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "loader/images/images.h"

namespace loader {

	struct pe_view {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		bool wide = false;
		uint32_t sections_at = 0;
		int32_t sections = 0;
		uint32_t resource_rva = 0;
		uint32_t resource_size = 0;
		uint16_t machine = 0;

	};

	struct resource_entry {

		uint32_t type = 0;
		base::text type_name;
		uint32_t id = 0;
		base::text name;
		uint32_t language = 0;
		uint32_t rva = 0;
		uint32_t size = 0;
		uint64_t offset = 0;
		bool mapped = false;

	};

	struct version_data {

		uint16_t file [ 4 ] = { };
		uint16_t product [ 4 ] = { };
		bool fixed = false;
		base::list < base::text > keys;
		base::list < base::text > values;

	};

	extern const wchar_t* const resource_type_names [ 25 ];

	bool open_pe ( const uint8_t* data, uint64_t size, pe_view& out );

	bool rva_offset ( const pe_view& view, uint32_t rva, uint64_t& offset );

	int32_t list_resources ( const pe_view& view, base::list < resource_entry >& out );

	void resource_label ( const resource_entry& entry, base::text& out );

	bool best_icon ( const pe_view& view, const base::list < resource_entry >& entries, int32_t want, picture& out );

	bool read_version ( const pe_view& view, const base::list < resource_entry >& entries, version_data& out );

	bool read_manifest ( const pe_view& view, const base::list < resource_entry >& entries, base::list < char >& out );

	const resource_entry* find_resource ( const base::list < resource_entry >& entries, uint32_t type, uint32_t id );

	void version_text ( const uint16_t* parts, base::text& out );

	bool version_value ( const version_data& data, const wchar_t* key, base::text& out );

}
