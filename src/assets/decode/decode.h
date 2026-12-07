#pragma once

#include "assets/model/model.h"
#include "loader/images/images.h"

namespace assets {

	constexpr int32_t preview_peaks = 120;

	constexpr int32_t preview_lines = 4000;

	struct sound_info {

		int32_t channels = 0;
		int32_t rate = 0;
		int32_t bits = 0;
		int32_t frames = 0;
		int32_t peaks [ preview_peaks ] = { };

	};

	struct line_segment {

		float ax = 0.0f;
		float ay = 0.0f;
		float az = 0.0f;
		float bx = 0.0f;
		float by = 0.0f;
		float bz = 0.0f;

	};

	void unpack_565 ( uint32_t value, uint8_t* bgr );

	void decode_dxt_block ( const uint8_t* block, int32_t format, uint8_t* pixels );

	bool decode_dxt_image ( const uint8_t* data, uint64_t size, int32_t width, int32_t height, int32_t format, loader::picture& out );

	bool decode_dds ( const uint8_t* data, uint64_t size, loader::picture& out );

	bool decode_tga ( const uint8_t* data, uint64_t size, loader::picture& out );

	bool decode_vtf ( const uint8_t* data, uint64_t size, loader::picture& out );

	bool decode_asset_image ( const uint8_t* data, uint64_t size, loader::picture& out );

	bool read_wav ( const uint8_t* data, uint64_t size, sound_info& out );

	bool mesh_wireframe ( const uint8_t* data, uint64_t size, base::list < line_segment >& out, int32_t& vertices, int32_t& faces );

}