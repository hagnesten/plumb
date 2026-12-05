#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct mz_header {

		uint16_t last_page = 0;
		uint16_t pages = 0;
		uint16_t relocations = 0;
		uint16_t header_paragraphs = 0;
		uint16_t min_alloc = 0;
		uint16_t max_alloc = 0;
		uint16_t ss = 0;
		uint16_t sp = 0;
		uint16_t checksum = 0;
		uint16_t ip = 0;
		uint16_t cs = 0;
		uint16_t table = 0;
		uint16_t overlay = 0;
		uint64_t header_bytes = 0;
		uint64_t image_end = 0;
		uint64_t declared_end = 0;

	};

	constexpr uint32_t mz_load_segment = 0x1000;

	bool mz_read ( const binary& file, mz_header& out );

	int32_t mz_relocate ( binary& file, const mz_header& header, uint32_t load );

	bool mz_data_paragraph ( const binary& file, const mz_header& header, uint32_t load, uint32_t paragraph );

	void mz_sections ( binary& file, const mz_header& header, uint32_t load );

	void mz_notes ( binary& file, const mz_header& header, uint32_t load, int32_t applied );

	bool mz_parse ( binary& file );

}
