#pragma once

#include "loader/elf/elf.h"
#include "loader/crash/image/image.h"

namespace loader {

	constexpr uint32_t core_prstatus = 1;

	constexpr uint32_t core_prpsinfo = 3;

	constexpr uint32_t core_auxv = 6;

	constexpr uint32_t core_siginfo = 0x53494749u;

	constexpr uint32_t core_file = 0x46494C45u;

	struct core_mapping {

		uint64_t start = 0;
		uint64_t end = 0;
		uint64_t offset = 0;
		base::text path;

	};

	struct core_signal {

		int32_t number;
		const wchar_t* name;
		const wchar_t* meaning;

	};

	extern const core_signal core_signals [ ];

	extern const int32_t core_signal_count;

	extern const crash_layout core_x64_layout [ ];

	extern const int32_t core_x64_count;

	extern const crash_layout core_arm64_layout [ ];

	extern const int32_t core_arm64_count;

	extern const crash_layout core_x86_layout [ ];

	extern const int32_t core_x86_count;

	extern const crash_layout core_arm_layout [ ];

	extern const int32_t core_arm_count;

	const core_signal* core_signal_of ( int32_t number );

	void core_copy_text ( const elf_reader& r, uint64_t at, uint64_t limit, base::text& out );

	void core_read_prstatus ( const elf_reader& r, uint64_t at, uint64_t size, uint16_t machine_code, crash_image& image );

	void core_read_prpsinfo ( const elf_reader& r, uint64_t at, uint64_t size, crash_image& image );

	void core_read_auxv ( const elf_reader& r, uint64_t at, uint64_t size, crash_image& image );

	void core_read_siginfo ( const elf_reader& r, uint64_t at, uint64_t size, crash_image& image );

	void core_read_files ( const elf_reader& r, uint64_t at, uint64_t size, base::list < core_mapping >& out );

	void core_walk_notes ( const elf_reader& r, uint64_t at, uint64_t size, uint16_t machine_code, crash_image& image, base::list < core_mapping >& files );

	void core_build_modules ( binary& file, crash_image& image, const base::list < core_mapping >& files );

	void core_describe_signal ( const crash_image& image, base::writer& out );

	void core_notes ( binary& file, const crash_image& image, int32_t segments );

	bool elf_core_parse ( binary& file, const elf_reader& r, uint64_t program_offset, uint16_t program_entry, uint16_t program_count, uint16_t machine_code );

}
