#pragma once

#include "base/list/list.h"
#include "base/writer/writer.h"

namespace loader {

	struct dex_view {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		uint32_t strings = 0;
		uint32_t string_ids = 0;
		uint32_t types = 0;
		uint32_t type_ids = 0;
		uint32_t protos = 0;
		uint32_t proto_ids = 0;
		uint32_t methods = 0;
		uint32_t method_ids = 0;
		uint32_t classes = 0;
		uint32_t class_defs = 0;

	};

	bool dex_view_open ( const uint8_t* data, uint64_t size, dex_view& out );

	uint32_t dex_view_u32 ( const dex_view& dex, uint64_t at );

	uint32_t dex_view_u16 ( const dex_view& dex, uint64_t at );

	uint32_t dex_view_uleb ( const dex_view& dex, uint64_t& at );

	bool dex_view_string ( const dex_view& dex, uint32_t index, base::writer& out );

	bool dex_view_type ( const dex_view& dex, uint32_t index, base::writer& out );

	bool dex_view_method ( const dex_view& dex, uint32_t index, base::writer& out );

	bool dex_view_class_methods ( const dex_view& dex, uint32_t class_def, base::list < uint32_t >& out );

}