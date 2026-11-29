#pragma once

#include "loader/crash/view/view.h"
#include "loader/crash/image/image.h"

namespace loader {

	constexpr int32_t crash_slots = 34;

	struct crash_regs {

		uint64_t value [ crash_slots ] = { };
		bool known [ crash_slots ] = { };

	};

	struct crash_cursor {

		const crash_view* view = nullptr;
		const uint8_t* buffer = nullptr;
		uint64_t buffer_size = 0;
		uint64_t buffer_address = 0;
		uint64_t at = 0;
		bool big = false;
		bool ok = true;

		uint8_t u8 ( );

		uint16_t u16 ( );

		uint32_t u32 ( );

		uint64_t u64 ( );

		uint64_t uleb ( );

		int64_t sleb ( );

		uint64_t encoded ( uint8_t encoding, bool wide, uint64_t data_base );

	};

	extern const wchar_t* const crash_x64_slot_names [ 17 ];

	extern const wchar_t* const crash_x86_slot_names [ 9 ];

	int32_t crash_pc_slot ( machine arch );

	int32_t crash_sp_slot ( machine arch );

	int32_t crash_fp_slot ( machine arch );

	int32_t crash_ra_slot ( machine arch );

	bool crash_arch_wide ( machine arch );

	int32_t crash_slot_named ( machine arch, const wchar_t* name );

	void crash_regs_from_thread ( const crash_image& image, const crash_thread& thread, machine arch, crash_regs& out );

	void crash_set ( crash_regs& regs, int32_t slot, uint64_t value );

	bool crash_load ( const crash_view& view, machine arch, uint64_t address, uint64_t& value );

}
