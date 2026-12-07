#pragma once

#include "assets/source2/source2.h"

namespace assets {

	constexpr int32_t vtex_i8 = 3;

	constexpr int32_t vtex_r16 = 5;

	constexpr int32_t vtex_rg1616 = 6;

	constexpr int32_t vtex_rgba16161616 = 7;

	constexpr int32_t vtex_r16f = 8;

	constexpr int32_t vtex_rg1616f = 9;

	constexpr int32_t vtex_rgba16161616f = 10;

	constexpr int32_t vtex_r32f = 11;

	constexpr int32_t vtex_rg3232f = 12;

	constexpr int32_t vtex_rgb323232f = 13;

	constexpr int32_t vtex_rgba32323232f = 14;

	constexpr int32_t vtex_jpeg_rgba8888 = 15;

	constexpr int32_t vtex_png_rgba8888 = 16;

	constexpr int32_t vtex_jpeg_dxt5 = 17;

	constexpr int32_t vtex_png_dxt5 = 18;

	constexpr int32_t vtex_bc6h = 19;

	constexpr int32_t vtex_ati2n = 21;

	constexpr int32_t vtex_ia88 = 22;

	constexpr int32_t vtex_etc2 = 23;

	constexpr int32_t vtex_etc2_eac = 24;

	constexpr int32_t vtex_r11_eac = 25;

	constexpr int32_t vtex_rg11_eac = 26;

	constexpr int32_t vtex_ati1n = 27;

	constexpr int32_t vtex_r8 = 33;

	constexpr uint32_t vtex_flag_cube = 0x10;

	constexpr uint32_t vtex_flag_volume = 0x20;

	constexpr uint32_t vtex_flag_array = 0x40;

	constexpr uint32_t vtex_extra_sheet = 2;

	constexpr uint32_t vtex_extra_fill = 3;

	constexpr uint32_t channel_red = 1;

	constexpr uint32_t channel_green = 2;

	constexpr uint32_t channel_blue = 4;

	constexpr uint32_t channel_alpha = 8;

	struct texture_image {

		int32_t width = 0;
		int32_t height = 0;
		bool hdr = false;
		base::list < uint8_t > rgba;
		base::list < float > rgbaf;

	};

	struct sheet_frame {

		float time = 0.0f;
		float uv [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };

	};

	struct sheet_sequence {

		uint32_t id = 0;
		bool clamp = false;
		float total = 0.0f;
		base::list < sheet_frame > frames;

	};

	struct texture_sheet {

		base::list < sheet_sequence > sequences;

	};

	struct vtex_layout {

		vtex_info info;
		uint64_t sheet_at = 0;
		uint64_t sheet_size = 0;
		uint32_t flags = 0;
		int32_t depth = 1;
		int32_t faces = 1;
		int32_t crop_width = 0;
		int32_t crop_height = 0;
		bool ycocg = false;
		bool hemi_normal = false;
		bool image_file = false;
		uint64_t data_end = 0;

	};

	const wchar_t* texture_format_name ( int32_t format );

	bool texture_block_bytes ( int32_t format, int32_t& block_bytes );

	int32_t texture_pixel_bytes ( int32_t format );

	uint64_t texture_level_bytes ( int32_t format, int32_t width, int32_t height );

	bool read_vtex_layout ( const uint8_t* data, uint64_t size, vtex_layout& out );

	bool read_vtex_sheet ( const uint8_t* data, uint64_t size, const vtex_layout& layout, texture_sheet& out );

	const sheet_frame* sheet_frame_at ( const texture_sheet& sheet, int32_t sequence, float time, bool fit, float fraction );

	int32_t vtex_level_width ( const vtex_layout& layout, int32_t mip );

	int32_t vtex_level_height ( const vtex_layout& layout, int32_t mip );

	int32_t vtex_level_depth ( const vtex_layout& layout, int32_t mip );

	uint64_t vtex_mip_total ( const vtex_layout& layout, int32_t mip );

	bool vtex_mip_bytes_at ( const uint8_t* data, uint64_t size, const vtex_layout& layout, int32_t mip, base::list < uint8_t >& out, base::text& problem );

	float half_bits_to_float ( uint32_t bits );

	bool decode_texture_surface ( int32_t format, const uint8_t* data, uint64_t size, int32_t width, int32_t height, texture_image& out, base::text& problem );

	bool decode_vtex_image ( const uint8_t* data, uint64_t size, const vtex_layout& layout, int32_t mip, int32_t surface, texture_image& out, base::text& problem );

	void apply_texture_hints ( const vtex_layout& layout, texture_image& image );

	void texture_display ( const texture_image& image, uint32_t channels, float exposure, base::list < uint8_t >& bgra );

}