#pragma once

#include "analysis/database/database.h"
#include "loader/binary/binary.h"

namespace analysis {

	struct dispatch_entry {

		int32_t major = 0;
		uint64_t function = 0;

	};

	struct ioctl_entry {

		uint32_t code = 0;
		uint64_t site = 0;
		uint64_t handler = 0;
		uint64_t owner = 0;

	};

	struct driver_report {

		bool driver = false;
		uint64_t entry = 0;
		uint64_t driver_entry = 0;
		uint64_t unload = 0;
		uint64_t start_io = 0;
		base::list < dispatch_entry > dispatch;
		base::list < ioctl_entry > ioctls;

	};

	struct register_values {

		uint64_t value [ 16 ] = { };
		bool known [ 16 ] = { };

	};

	bool is_driver ( const loader::binary& file );

	int32_t register_slot ( uint8_t reg );

	bool function_address ( const database& db, uint64_t value );

	void set_dispatch ( driver_report& out, int32_t major, uint64_t function );

	void scan_dispatch ( const database& db, uint64_t function, int32_t depth, driver_report& out, base::list < uint64_t >& seen );

	void add_ioctl ( driver_report& out, uint32_t code, uint64_t site, uint64_t handler, uint64_t owner );

	uint64_t equal_target ( const database& db, uint64_t after, uint64_t limit );
	bool extend_chunk ( const database& db, uint64_t& end );

	void scan_ioctls ( const database& db, uint64_t function, int32_t depth, driver_report& out, base::list < uint64_t >& seen );

	bool find_driver ( const database& db, driver_report& out );

}