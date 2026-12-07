#pragma once

#include "assets/model/model.h"

namespace assets {

	struct sample_file {

		const char* path = nullptr;
		base::list < uint8_t > bytes;
		bool compress = false;

	};

	void put_u16 ( base::list < uint8_t >& out, uint32_t value );

	void put_u32 ( base::list < uint8_t >& out, uint32_t value );

	void put_u64 ( base::list < uint8_t >& out, uint64_t value );

	void put_u32_be ( base::list < uint8_t >& out, uint32_t value );

	void put_u64_be ( base::list < uint8_t >& out, uint64_t value );

	void put_text ( base::list < uint8_t >& out, const char* text, bool terminate );

	void put_bytes ( base::list < uint8_t >& out, const base::list < uint8_t >& bytes );

	void zlib_stored ( const base::list < uint8_t >& in, base::list < uint8_t >& out );

	void lz4_literals ( const base::list < uint8_t >& in, base::list < uint8_t >& out );

	void build_vpk ( const base::list < sample_file >& files, base::list < uint8_t >& out );

	void build_pak ( const base::list < sample_file >& files, base::list < uint8_t >& out );

	void build_unity_bundle ( const base::list < uint8_t >& text, const base::list < uint8_t >& texture, base::list < uint8_t >& out );

	void build_iostore ( const base::list < sample_file >& files, base::list < uint8_t >& table, base::list < uint8_t >& store );

	void sample_wav ( int32_t frames, base::list < uint8_t >& out );

	void sample_tga ( int32_t width, int32_t height, base::list < uint8_t >& out );

	void sample_dds ( base::list < uint8_t >& out );

	void sample_vtex ( int32_t format, base::list < uint8_t >& out );

	void sample_obj ( base::list < uint8_t >& out );

}