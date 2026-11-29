#pragma once

#include "loader/crash/unwind/state/state.h"

namespace loader {

	enum class cfi_rule : uint8_t {

		SAME,
		UNDEFINED,
		OFFSET,
		VALUE,
		REGISTER,

	};

	struct cfi_column {

		cfi_rule rule = cfi_rule::SAME;
		int64_t offset = 0;
		int32_t reg = 0;

	};

	struct cfi_row {

		int32_t cfa_reg = -1;
		int64_t cfa_offset = 0;
		bool cfa_expression = false;
		cfi_column columns [ crash_slots ];

	};

	struct cfi_cie {

		uint64_t code_align = 1;
		int64_t data_align = 1;
		int32_t return_reg = 0;
		uint8_t fde_encoding = 0;
		bool augmented = false;
		bool signal = false;
		uint64_t instructions = 0;
		uint64_t end = 0;

	};

	struct cfi_frame {

		uint64_t begin = 0;
		uint64_t range = 0;
		uint64_t instructions = 0;
		uint64_t end = 0;
		cfi_cie cie;

	};

	void crash_cfi_cursor ( const crash_view& view, const uint8_t* buffer, uint64_t size, uint64_t address, crash_cursor& out );

	bool crash_cfi_cie ( crash_cursor c, uint64_t at, bool debug, bool wide, cfi_cie& out );

	bool crash_cfi_fde ( crash_cursor c, uint64_t at, bool debug, bool wide, uint64_t bias, cfi_frame& out );

	bool crash_cfi_run ( crash_cursor c, uint64_t from, uint64_t to, const cfi_cie& cie, uint64_t location, uint64_t target, bool wide, const cfi_row& initial, cfi_row& row );

	bool crash_cfi_apply ( const crash_view& view, machine arch, const cfi_row& row, int32_t return_reg, crash_regs& regs );

	bool crash_cfi_header_lookup ( const crash_view& view, uint64_t header, uint64_t pc, bool wide, uint64_t& fde );

	bool crash_cfi_debug_lookup ( const crash_view& view, const crash_module& module, uint64_t pc, bool wide, cfi_frame& out );

	bool crash_cfi_evaluate ( crash_cursor c, const cfi_frame& frame, bool debug, bool wide, uint64_t target, cfi_row& row );

	int32_t crash_unwind_cfi ( const crash_view& view, const crash_module& module, machine arch, uint64_t header, uint64_t lookup, crash_regs& regs );

}
