#pragma once

#include "loader/elf/elf.h"
#include "loader/crash/vectors/vectors.h"

namespace loader {

	constexpr uint32_t core_fpregset = 2;

	constexpr uint32_t core_prxfpreg = 0x46E62B7Fu;

	constexpr uint32_t core_x86_xstate = 0x202;

	constexpr uint32_t core_arm_vfp = 0x400;

	bool core_vector_note ( uint32_t type );

	void core_read_vectors ( const elf_reader& r, uint64_t at, uint64_t size, uint32_t type, uint16_t machine_code, crash_image& image );

}
