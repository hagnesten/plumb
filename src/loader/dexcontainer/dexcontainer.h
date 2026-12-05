#pragma once

#include "loader/dex/dex.h"

namespace loader {

	uint64_t dex_raw ( const uint8_t* data, uint64_t size, uint64_t at, uint32_t width );

	bool dex_span_add ( base::list < dex_span >& out, const uint8_t* data, uint64_t size, uint64_t at, uint64_t limit, const wchar_t* name );

	void dex_span_name ( base::writer& out, int32_t index );

	void dex_carve ( const uint8_t* data, uint64_t size, uint64_t from, uint64_t to, base::list < dex_span >& out );

	bool dex_vdex_spans ( const uint8_t* data, uint64_t size, base::list < dex_span >& out, base::writer& kind );

	bool dex_elf_symbol ( const uint8_t* data, uint64_t size, const char* name, uint64_t& offset );

	bool dex_oat_record ( const uint8_t* data, uint64_t size, uint64_t oat, uint64_t at, uint64_t& dex, uint32_t& length );

	bool dex_oat_spans ( const uint8_t* data, uint64_t size, base::list < dex_span >& out, base::writer& kind );

	bool dex_oat_file ( const uint8_t* data, uint64_t size );

	bool dex_container_spans ( const uint8_t* data, uint64_t size, base::list < dex_span >& out, base::writer& kind );

	bool dex_odex_spans ( const uint8_t* data, uint64_t size, base::list < dex_span >& out, base::writer& kind );

	extern const wchar_t* const dex_oat_isas [ 9 ];

}