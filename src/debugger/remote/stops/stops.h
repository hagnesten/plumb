#pragma once

#include "base/list/list.h"

namespace debugger::remote {

	struct stop_info {

		bool exited = false;
		bool stopped = false;
		int32_t signal = 0;
		uint32_t code = 0;
		uint32_t thread = 0;
		uint32_t process = 0;
		bool software_break = false;
		bool watch = false;
		uint64_t watch_address = 0;

	};

	uint64_t field_hex ( const base::list < char >& reply, int32_t& at );

	void parse_thread ( const base::list < char >& reply, int32_t& at, uint32_t& process, uint32_t& thread );

	bool stop_key ( const char* key, int32_t length, const char* text );

	stop_info parse_stop ( const base::list < char >& reply );

	bool condition_passes ( uint64_t address, const uint64_t* registers );

	void stop_note ( const stop_info& info, uint64_t pc, wchar_t* note, int32_t room );

	void print_console ( );

	bool wait_stop ( base::list < char >& reply );

	bool settle ( base::list < char >& reply, const wchar_t* forced );

}
