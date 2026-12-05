#pragma once

#include "inspect/report/report.h"

namespace inspect {

	struct pe_image {

		byte_view view;
		bool plus = false;
		uint32_t pe = 0;
		uint32_t optional = 0;
		uint16_t optional_size = 0;
		uint16_t machine = 0;
		uint32_t sections_at = 0;
		int32_t sections = 0;
		uint64_t image_base = 0;
		uint32_t directories_at = 0;
		uint32_t directory_count = 0;

	};

	struct rich_entry {

		uint16_t product = 0;
		uint16_t build = 0;
		uint32_t count = 0;

	};

	struct rich_header {

		uint32_t offset = 0;
		uint32_t end = 0;
		uint32_t key = 0;
		uint32_t computed = 0;
		base::list < rich_entry > entries;

	};

	bool open_image ( const byte_view& view, pe_image& out );

	bool image_offset ( const pe_image& image, uint32_t rva, uint64_t& offset );

	uint32_t directory_rva ( const pe_image& image, int32_t index, uint32_t* size = nullptr );

	bool read_rich ( const pe_image& image, rich_header& out );

	const wchar_t* rich_product ( uint16_t product );

	const wchar_t* rich_studio ( uint16_t product, uint16_t build );

	const wchar_t* machine_word ( uint16_t machine );

	void section_name ( const pe_image& image, int32_t index, base::writer& out );

	void pe_headers ( const pe_image& image, info_report& out );

	void pe_sections ( const pe_image& image, info_report& out );

	void pe_imports ( const pe_image& image, info_report& out );

	void pe_exports ( const pe_image& image, info_report& out );

	void pe_relocations ( const pe_image& image, info_report& out );

	void pe_debug ( const pe_image& image, info_report& out );

	void pe_certificates ( const pe_image& image, info_report& out );

	void pe_resource_rows ( const pe_image& image, info_report& out );

}
