#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace procinfo {

	struct process_row {

		uint32_t id = 0;
		uint32_t parent = 0;
		int32_t threads = 0;
		int32_t bits = 0;
		uint64_t memory = 0;
		base::text name;
		base::text path;

	};

	struct thread_row {

		uint32_t id = 0;
		int32_t priority = 0;
		uint64_t start = 0;
		uint64_t teb = 0;
		uint64_t stack_base = 0;
		uint64_t stack_limit = 0;
		uint64_t switches = 0;
		base::text state;

	};

	struct module_row {

		uint64_t base = 0;
		uint64_t size = 0;
		base::text name;
		base::text path;
		base::text version;
		base::text company;
		base::text description;

	};

	struct region_row {

		uint64_t base = 0;
		uint64_t size = 0;
		uint64_t allocation = 0;
		base::text state;
		base::text type;
		base::text protect;
		base::text owner;

	};

	struct handle_row {

		uint64_t value = 0;
		uint32_t access = 0;
		base::text type;
		base::text name;

	};

	struct heap_row {

		uint64_t base = 0;
		uint64_t size = 0;
		int32_t regions = 0;
		base::text flags;

	};

	struct environment_info {

		base::text image;
		base::text command;
		base::text folder;
		base::list < base::text > variables;

	};

	void protect_text ( uint32_t protect, base::writer& out );

	const wchar_t* thread_state_name ( uint32_t state, uint32_t reason );

	const wchar_t* leaf_name ( const wchar_t* path );

	void annotate_regions ( base::list < region_row >& regions, const base::list < thread_row >& threads, const base::list < heap_row >& heaps, const base::list < module_row >& modules );

	void heap_sizes ( base::list < heap_row >& heaps, const base::list < region_row >& regions );

}
