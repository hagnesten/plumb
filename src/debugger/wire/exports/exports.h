#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace debugger {

	struct export_entry {

		uint32_t rva = 0;
		base::text name;

	};

	struct export_table {

		uint64_t base = 0;
		base::list < export_entry > entries;

	};

	extern base::list < export_table > export_cache;

	bool export_directory ( uint64_t base, uint32_t* fields, uint32_t& table, uint32_t& table_size );

	uint64_t remote_export ( uint64_t base, const char* name );

	const export_table* exports_of ( uint64_t base );

	bool name_frame ( uint64_t address, base::writer& out );

}