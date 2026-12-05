#pragma once

#include "loader/uefi/image/image.h"

namespace loader {

	struct fv_found {

		int32_t blob = -1;
		uint64_t offset = 0;
		uint64_t length = 0;
		bool te = false;
		base::text name;

	};

	struct fv_walk {

		const uint8_t* file = nullptr;
		uint64_t file_size = 0;
		base::list < base::list < uint8_t > > blobs;
		base::list < fv_found > images;
		int32_t volumes = 0;
		int32_t files = 0;
		int32_t unpacked = 0;
		int32_t skipped = 0;
		uint64_t budget = 0x10000000ull;

		const uint8_t* bytes ( int32_t blob ) const;

		uint64_t size ( int32_t blob ) const;

	};

	bool fv_valid ( const uint8_t* data, uint64_t size, uint64_t at, uint64_t& length, uint32_t& header );

	bool fv_same_guid ( const uint8_t* at, const uint8_t* guid );

	void fv_sections ( fv_walk& walk, int32_t blob, uint64_t at, uint64_t end, int32_t depth, base::text& name );

	void fv_volume ( fv_walk& walk, int32_t blob, uint64_t at, uint64_t length, uint32_t header, int32_t depth );

	bool fv_scan ( const uint8_t* data, uint64_t size, fv_walk& walk );

	bool uefi_volume_parse ( binary& file );

	bool uefi_te_parse ( binary& file );

}