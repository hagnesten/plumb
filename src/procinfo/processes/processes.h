#pragma once

#include "procinfo/model/model.h"

namespace procinfo {

	constexpr uint32_t system_process_size = 0x100;

	constexpr uint32_t system_thread_size = 0x50;

	int32_t list_processes ( base::list < process_row >& out, bool details );

	bool find_process ( const base::list < process_row >& rows, uint32_t id, process_row& out );

}
