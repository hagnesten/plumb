#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/writer/writer.h"
#include "loader/idb/model/model.h"

namespace loader::idb {

	constexpr uint32_t library_zip = 0x0001;

	constexpr uint32_t library_extra_sizes = 0x0004;

	constexpr uint32_t library_ordinals = 0x0010;

	constexpr uint32_t library_long_double = 0x0100;

	struct library_reader {

		const uint8_t* at = nullptr;
		const uint8_t* end = nullptr;
		bool failed = false;

		uint32_t u32 ( );

		uint8_t u8 ( );

		const uint8_t* text ( uint32_t& length );

		void skip ( uint64_t count );

	};

	bool read_library ( const uint8_t* data, uint64_t size, database& out, base::writer& problem );

	bool read_bucket ( library_reader& in, uint32_t flags, bool keep, database& out, base::writer& problem );

	bool read_bucket_entries ( const uint8_t* data, uint64_t size, uint32_t count, bool keep, database& out );

}
