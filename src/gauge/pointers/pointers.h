#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/writer/writer.h"
#include "gauge/source/source.h"

namespace gauge {

	constexpr int32_t pointer_depth_max = 8;

	struct pointer_path {

		int32_t module = -1;
		uint64_t offset = 0;
		int32_t depth = 0;
		int32_t offsets [ pointer_depth_max ] = { };

	};

	struct pointer_link {

		uint64_t value = 0;
		uint64_t address = 0;

	};

	struct pointer_node {

		uint64_t address = 0;
		int32_t parent = -1;
		int32_t offset = 0;

	};

	struct pointer_options {

		int32_t max_depth = 4;
		int32_t max_offset = 0x800;
		int32_t max_results = 200000;
		int32_t level_limit = 400000;
		int32_t map_limit = 60000000;
		bool writable_only = true;

	};

	struct pointer_scan {

		base::list < module_span > modules;
		base::list < pointer_path > paths;
		uint64_t target = 0;
		int64_t links = 0;
		double elapsed = 0.0;
		bool truncated = false;

	};

	bool build_links ( const source& from, const pointer_options& options, base::list < region >& areas, base::list < pointer_link >& links );

	bool scan_pointers ( pointer_scan& out, const source& from, uint64_t target, const pointer_options& options, base::writer& problem );

	int32_t rescan_pointers ( pointer_scan& scan, const source& from, uint64_t target );

	bool resolve_path ( const source& from, const base::list < module_span >& modules, const pointer_path& path, uint64_t& address );

	void describe_path ( const base::list < module_span >& modules, const pointer_path& path, base::writer& out );

	bool parse_path ( const wchar_t* text, const base::list < module_span >& modules, pointer_path& path, base::text& module_name );

}
