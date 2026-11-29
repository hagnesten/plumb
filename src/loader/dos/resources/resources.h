#pragma once

#include "loader/dos/ne/ne.h"

namespace loader {

	struct ne_resource {

		uint16_t type = 0;
		uint16_t id = 0;
		base::text type_name;
		base::text id_name;
		uint64_t offset = 0;
		uint32_t length = 0;
		uint16_t flags = 0;
		uint64_t address = 0;
		uint64_t entry = 0;

	};

	extern const wchar_t* const ne_resource_types [ ];

	extern const int32_t ne_resource_type_count;

	const wchar_t* ne_resource_type_name ( uint16_t type );

	void ne_read_resources ( const binary& file, const ne_info& info, base::list < ne_resource >& out );

	void ne_resource_identifier ( const wchar_t* value, base::writer& out );

	void ne_resource_type_text ( const ne_resource& item, base::writer& out );

	void ne_resource_label ( const ne_resource& item, base::writer& out );

	uint32_t ne_map_resources ( binary& file, base::list < ne_resource >& items, uint32_t paragraph );

	void ne_resource_notes ( binary& file, const base::list < ne_resource >& items );

}
