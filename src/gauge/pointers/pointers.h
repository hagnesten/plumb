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
		int32_t threads = 0;
		bool writable_only = true;

	};

	struct link_task {

		uint64_t start = 0;
		uint64_t end = 0;
		base::list < pointer_link > found;

	};

	struct link_job {

		const source* from = nullptr;
		const base::list < uint64_t >* starts = nullptr;
		const base::list < uint64_t >* ends = nullptr;
		base::list < link_task >* tasks = nullptr;
		int32_t width = 8;
		int32_t next = 0;
		int64_t total = 0;
		int64_t limit = 0;
		bool full = false;

	};

	struct pointer_scan {

		base::list < module_span > modules;
		base::list < pointer_path > paths;
		uint64_t target = 0;
		int64_t links = 0;
		double elapsed = 0.0;
		bool truncated = false;

	};

	void map_task ( link_job& job, link_task& task, base::list < uint8_t >& buffer );

	uint32_t map_worker ( void* argument );

	bool build_links ( const source& from, const pointer_options& options, base::list < region >& areas, base::list < pointer_link >& links );

	bool scan_pointers ( pointer_scan& out, const source& from, uint64_t target, const pointer_options& options, base::writer& problem );

	int32_t rescan_pointers ( pointer_scan& scan, const source& from, uint64_t target );

	bool resolve_path ( const source& from, const base::list < module_span >& modules, const pointer_path& path, uint64_t& address );

	void describe_path ( const base::list < module_span >& modules, const pointer_path& path, base::writer& out );

	bool parse_path ( const wchar_t* text, const base::list < module_span >& modules, pointer_path& path, base::text& module_name );

}
