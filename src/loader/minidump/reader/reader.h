#pragma once

#include "loader/binary/binary.h"

namespace loader {

	constexpr uint32_t minidump_signature = 0x504D444Du;

	constexpr uint32_t minidump_thread_list = 3;

	constexpr uint32_t minidump_module_list = 4;

	constexpr uint32_t minidump_memory_list = 5;

	constexpr uint32_t minidump_exception = 6;

	constexpr uint32_t minidump_system_info = 7;

	constexpr uint32_t minidump_thread_ex_list = 8;

	constexpr uint32_t minidump_memory64_list = 9;

	constexpr uint32_t minidump_comment_a = 10;

	constexpr uint32_t minidump_comment_w = 11;

	constexpr uint32_t minidump_handle_data = 12;

	constexpr uint32_t minidump_unloaded_list = 14;

	constexpr uint32_t minidump_misc_info = 15;

	constexpr uint32_t minidump_memory_info_list = 16;

	struct minidump_stream {

		uint32_t type = 0;
		uint32_t size = 0;
		uint32_t at = 0;

	};

	struct minidump_reader {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		uint32_t stamp = 0;
		uint64_t flags = 0;
		base::list < minidump_stream > streams;

		bool fits ( uint64_t at, uint64_t length ) const;

		uint8_t u8 ( uint64_t at ) const;

		uint16_t u16 ( uint64_t at ) const;

		uint32_t u32 ( uint64_t at ) const;

		uint64_t u64 ( uint64_t at ) const;

		const minidump_stream* find ( uint32_t type ) const;

		bool text ( uint32_t at, base::text& out ) const;

	};

	bool minidump_read_directory ( const uint8_t* data, uint64_t size, minidump_reader& out );

}
