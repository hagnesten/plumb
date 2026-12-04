#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace gauge {

	struct region {

		uint64_t base = 0;
		uint64_t size = 0;
		bool writable = false;
		bool executable = false;
		bool image = false;

	};

	struct module_span {

		base::text name;
		uint64_t base = 0;
		uint64_t size = 0;

	};

	struct source {

		void* context = nullptr;
		int32_t ( *regions ) ( void* context, base::list < region >& out ) = nullptr;
		bool ( *read ) ( void* context, uint64_t address, void* out, size_t size ) = nullptr;
		bool ( *write ) ( void* context, uint64_t address, const void* data, size_t size ) = nullptr;
		int32_t ( *modules ) ( void* context, base::list < module_span >& out ) = nullptr;
		bool threaded = false;
		int32_t pointer_size = 8;

	};

	bool source_ready ( const source& from );

	bool read_pointer ( const source& from, uint64_t address, uint64_t& value );

	int32_t module_index ( const base::list < module_span >& modules, uint64_t address );

	int32_t module_named ( const base::list < module_span >& modules, const wchar_t* name );

}
