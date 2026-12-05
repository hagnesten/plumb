#pragma once

#include "inspect/report/report.h"

namespace inspect {

	struct macho_image {

		byte_view file;
		byte_view view;
		uint64_t slice = 0;
		bool wide = false;
		bool fat = false;
		int32_t slices = 0;
		uint32_t cpu = 0;
		uint32_t file_type = 0;
		uint32_t commands = 0;
		uint32_t commands_size = 0;
		uint32_t flags = 0;
		uint64_t commands_at = 0;

	};

	bool open_macho ( const byte_view& view, macho_image& out );

	const wchar_t* macho_cpu_word ( uint32_t cpu );

	const wchar_t* macho_command_word ( uint32_t command );

	void macho_version ( uint32_t value, base::writer& out );

	void macho_headers ( const macho_image& image, info_report& out );

	void macho_sections ( const macho_image& image, info_report& out );

	void macho_imports ( const macho_image& image, info_report& out );

	void macho_signature ( const macho_image& image, info_report& out );

}
