#pragma once

#include "inspect/report/report.h"

namespace inspect {

	struct elf_image {

		byte_view view;
		bool wide = false;
		bool big = false;
		uint16_t type = 0;
		uint16_t machine = 0;
		uint64_t entry = 0;
		uint64_t program_at = 0;
		uint64_t sections_at = 0;
		uint16_t program_size = 0;
		uint16_t programs = 0;
		uint16_t section_size = 0;
		uint16_t sections = 0;
		uint16_t names_index = 0;

	};

	struct elf_section {

		uint32_t name = 0;
		uint32_t type = 0;
		uint64_t flags = 0;
		uint64_t address = 0;
		uint64_t offset = 0;
		uint64_t size = 0;
		uint32_t link = 0;
		uint32_t info = 0;
		uint64_t entry_size = 0;

	};

	bool open_elf ( const byte_view& view, elf_image& out );

	bool elf_section_at ( const elf_image& image, int32_t index, elf_section& out );

	void elf_section_name ( const elf_image& image, const elf_section& section, base::writer& out );

	int32_t elf_find_section ( const elf_image& image, const wchar_t* name, elf_section& out );

	const wchar_t* elf_machine_word ( uint16_t machine );

	void elf_headers ( const elf_image& image, info_report& out );

	void elf_sections ( const elf_image& image, info_report& out );

	void elf_imports ( const elf_image& image, info_report& out );

	void elf_exports ( const elf_image& image, info_report& out );

	void elf_relocations ( const elf_image& image, info_report& out );

	void elf_notes ( const elf_image& image, info_report& out );

}
