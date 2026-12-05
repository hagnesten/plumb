#pragma once

#include "analysis/database/database.h"

namespace analysis {

	struct relative_slot {

		uint64_t place = 0;
		uint64_t value = 0;

	};

	struct class_reader {

		const database* db = nullptr;
		const loader::binary* image = nullptr;
		uint32_t pointer = 8;
		base::list < relative_slot > relative;

		void load ( const database& owner );

		bool read_pointer ( uint64_t address, uint64_t& value ) const;

		bool read_u32 ( uint64_t address, uint32_t& value ) const;

		bool read_text ( uint64_t address, char* out, int32_t room ) const;

		bool code_pointer ( uint64_t address, uint64_t& value ) const;

		bool data_address ( uint64_t address ) const;

	};

}
