#pragma once

#include "loader/crash/image/image.h"

namespace loader {

	struct minidump_view {

		const binary* file = nullptr;
		mutable int32_t last = -1;

		bool bytes ( uint64_t address, uint8_t* out, uint32_t count ) const;

		uint16_t u16 ( uint64_t address ) const;

		uint32_t u32 ( uint64_t address ) const;

		uint64_t u64 ( uint64_t address ) const;

		bool name ( uint64_t address, base::text& out ) const;

	};

	bool minidump_code_at ( const binary& file, uint64_t address );

	void minidump_name_pe_sections ( binary& file, const crash_module& module, const minidump_view& view, uint64_t table, uint16_t count );

	void minidump_read_exports ( binary& file, const minidump_view& view, uint64_t base, uint32_t rva, uint32_t length );

	void minidump_read_imports ( binary& file, const minidump_view& view, uint64_t base, uint32_t rva, bool plus );

	bool minidump_read_image ( binary& file, crash_image& image, int32_t index, bool main );

}
