#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct oat_header_info {

		uint32_t version = 0;
		uint32_t isa = 0;
		uint32_t dex_count = 0;
		uint32_t dex_files = 0;
		uint32_t executable = 0;

	};

	struct oat_dex_record {

		base::text location;
		uint32_t checksum = 0;
		uint32_t dex_offset = 0;
		uint32_t class_offsets = 0;
		uint64_t fixed_end = 0;

	};

	struct oat_named {

		uint64_t address = 0;
		base::text name;
		bool thumb = false;

	};

	bool oat_header ( const uint8_t* data, uint64_t size, uint64_t oat, oat_header_info& out );

	bool oat_record ( const uint8_t* data, uint64_t size, uint64_t at, oat_dex_record& out );

	bool oat_records ( const uint8_t* data, uint64_t size, uint64_t oat, const oat_header_info& head, base::list < oat_dex_record >& out );

	bool oat_class_layout ( const uint8_t* data, uint64_t size, uint64_t klass, uint32_t methods, bool counted, uint64_t limit, base::list < uint32_t >& out );

	bool oat_class_code ( const uint8_t* data, uint64_t size, uint64_t klass, uint32_t methods, uint32_t version, uint64_t limit, base::list < uint32_t >& out );

	int32_t oat_collect ( const uint8_t* data, uint64_t size, uint64_t oat, uint64_t limit, const uint8_t* vdex, uint64_t vdex_size, base::list < oat_named >& out, oat_header_info& head, int32_t& dex_used );

	void oat_companion ( const wchar_t* path, base::writer& out );

	int32_t oat_name_methods ( binary& file );

}