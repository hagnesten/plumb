#pragma once

#include "base/types/types.h"

namespace debugger::trace {

	constexpr uint8_t trap_byte = 0xCC;

	void sync_traps ( );

	void remove_temporaries ( );

	bool armed_at ( uint64_t address );

	void disarm_at ( uint64_t address );

	void rearm_at ( uint64_t address );

	void strip_traps ( int32_t child );

	bool hardware_changed ( );

	void apply_hardware ( int32_t thread, bool enabled );

	int32_t hardware_hit ( int32_t thread );

	bool executes_hardware_at ( uint64_t address );

	bool condition_passes ( uint64_t address, int32_t thread );

}
