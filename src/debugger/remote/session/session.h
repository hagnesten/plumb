#pragma once

#include "debugger/control/session/session.h"
#include "debugger/target/modules/modules.h"
#include "debugger/target/regions/regions.h"
#include "debugger/traps/conditions/conditions.h"
#include "debugger/traps/hardware/hardware.h"
#include "debugger/remote/packets/packets.h"
#include "platform/threads/threads.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace debugger::remote {

	struct cached_page {

		uint64_t address = 0;
		uint32_t serial = 0;
		bool valid = false;
		uint8_t bytes [ 4096 ] = { };

	};

	struct placed_point {

		uint64_t address = 0;
		int32_t type = 0;
		int32_t length = 1;

	};

	struct remote_register {

		char name [ 32 ] = { };
		int32_t number = 0;
		int32_t bits = 0;
		int32_t offset = 0;
		int32_t slot = -1;

	};

	struct remote_state {

		platform::lock guard;
		platform::lock wire;
		volatile int32_t wanting = 0;
		connection link;
		snapshot published;
		volatile int32_t pending = 0;
		volatile int32_t wanted_serial = 0;
		int32_t synced_serial = -1;
		volatile int32_t hardware_serial = 0;
		int32_t hardware_synced = -1;
		base::list < uint64_t > wanted;
		base::list < condition_entry > conditions;
		hardware_point hardware_wanted [ 4 ];
		base::list < placed_point > placed;
		base::list < base::text > messages;
		base::list < module_info > loaded;
		base::list < memory_region > mapped;
		cached_page pages [ 64 ];
		uint64_t run_target = 0;
		char host [ 256 ] = { };
		uint16_t port = 0;
		wchar_t module [ 260 ] = { };
		char executable [ 300 ] = { };
		uint64_t entry_rva = 0;
		bool wide = true;
		bool big = false;
		register_set set = register_set::X86;
		base::list < remote_register > layout;
		bool engaged = false;
		bool paused = false;
		bool alive = false;
		uint32_t process_id = 0;
		uint32_t thread_id = 0;
		uint32_t stop_serial = 1;
		uint64_t image_base = 0;
		void* worker = nullptr;

	};

	extern remote_state state;

	bool connect ( const wchar_t* address, const wchar_t* module, uint64_t entry_rva, bool wide, bool big = false );

	bool split_address ( const wchar_t* text, char* host, int32_t room, uint16_t& port );

	bool engaged ( );

	void release ( );

	void send ( order value );

	void run_to ( uint64_t rva );

	snapshot read ( );

	bool active ( );

	void set_breakpoints ( const uint64_t* rvas, int32_t count );

	void set_hardware ( const hardware_point* points, int32_t count );

	void set_condition ( uint64_t rva, const wchar_t* text );

	bool read_memory ( uint64_t address, void* out, size_t size );

	bool write_memory ( uint64_t address, const void* data, size_t size );

	int32_t regions ( base::list < memory_region >& out );

	int32_t modules ( base::list < module_info >& out );

	bool take_log ( wchar_t* out, int32_t room );

	void log_line ( const wchar_t* text );

	void describe_connection ( );

	uint32_t worker_main ( void* argument );

}