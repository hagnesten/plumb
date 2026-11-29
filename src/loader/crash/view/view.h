#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct crash_view {

		const binary* file = nullptr;
		bool big = false;
		mutable int32_t last = -1;

		bool bytes ( uint64_t address, uint8_t* out, uint64_t count ) const;

		bool readable ( uint64_t address, uint64_t count ) const;

		uint8_t u8 ( uint64_t address ) const;

		uint16_t u16 ( uint64_t address ) const;

		uint32_t u32 ( uint64_t address ) const;

		uint64_t u64 ( uint64_t address ) const;

		uint64_t word ( uint64_t address, bool wide ) const;

		bool read_word ( uint64_t address, bool wide, uint64_t& value ) const;

		bool name ( uint64_t address, base::text& out, int32_t limit ) const;

	};

	void crash_open_view ( const binary& file, crash_view& out );

}
