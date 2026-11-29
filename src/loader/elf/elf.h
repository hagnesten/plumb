#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct elf_reader {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		bool big = false;
		bool wide = false;

		uint8_t u8 ( uint64_t at ) const;
		uint16_t u16 ( uint64_t at ) const;
		uint32_t u32 ( uint64_t at ) const;
		uint64_t u64 ( uint64_t at ) const;
		uint64_t word ( uint64_t at ) const;

	};

	struct elf_section_header {

		uint32_t name = 0;
		uint32_t type = 0;
		uint64_t flags = 0;
		uint64_t address = 0;
		uint64_t offset = 0;
		uint64_t size = 0;
		uint32_t link = 0;
		uint32_t info = 0;
		uint64_t alignment = 0;
		uint64_t entry_size = 0;

	};

	struct elf_symbol {

		uint32_t name = 0;
		uint8_t info = 0;
		uint16_t index = 0;
		uint64_t value = 0;
		uint64_t size = 0;

	};

	machine elf_machine_of ( uint16_t code );

	const wchar_t* elf_machine_name ( uint16_t code );

	bool elf_jump_slot ( uint16_t code, uint32_t type );

	bool elf_data_slot ( uint16_t code, uint32_t type );

}
