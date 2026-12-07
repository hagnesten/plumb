#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace assets {

	constexpr uint32_t resource_block_limit = 64;

	constexpr uint32_t resource_reference_limit = 100000;

	constexpr uint32_t kv3_magic_legacy = 0x03564B56;

	constexpr int32_t kv3_version_legacy = 99;

	struct resource_block {

		char name [ 5 ] = { };
		uint64_t offset = 0;
		uint64_t size = 0;

	};

	struct resource_reference {

		uint64_t id = 0;
		base::text name;

	};

	struct resource_info {

		uint32_t file_size = 0;
		uint32_t header_version = 0;
		uint32_t version = 0;
		base::list < resource_block > blocks;
		base::list < resource_reference > references;

	};

	bool read_resource ( const uint8_t* data, uint64_t size, resource_info& out );

	bool read_references ( const uint8_t* data, uint64_t size, const resource_block& block, base::list < resource_reference >& out );

	int32_t kv3_version ( const uint8_t* data, uint64_t size );

	bool block_is_kv3 ( const uint8_t* data, uint64_t size, const resource_block& block );

	const wchar_t* block_description ( const resource_block& block );

}