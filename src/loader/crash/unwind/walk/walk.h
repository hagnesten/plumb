#pragma once

#include "loader/crash/unwind/state/state.h"

namespace loader {

	constexpr int32_t crash_frame_limit = 256;

	constexpr int32_t crash_scan_limit = 64;

	bool crash_return_site ( const crash_view& view, machine arch, uint64_t address );

	bool crash_frame_chain ( const crash_view& view, machine arch, bool thumb, crash_regs& regs );

	uint64_t crash_eh_header ( const binary& file, crash_module& module );

	int32_t crash_unwind_step ( const binary& file, crash_image& image, const crash_view& view, bool first, crash_regs& regs, frame_source& how );

	void crash_scan_stack ( const binary& file, crash_image& image, const crash_view& view, crash_thread& thread );

	void crash_walk_thread ( const binary& file, crash_image& image, int32_t index );

	const symbol* crash_nearest_symbol ( const binary& file, const crash_image& image, uint64_t address );

	bool crash_symbol_fits ( const binary& file, const crash_image& image, const symbol& named, uint64_t lookup );

	void crash_frame_text ( const binary& file, const crash_image& image, const crash_frame& frame, base::writer& out );

	void crash_stack_notes ( binary& file, crash_image& image );

	void crash_walk_all ( binary& file );

	const wchar_t* crash_source_name ( frame_source how );

}
