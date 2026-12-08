#pragma once

#include "assets/texture/texture.h"
#include "assets/bc7_encode/bc7_encode.h"
#include "base/text/text.h"

namespace assets {

	constexpr uint32_t vtex_extra_fallback = 1;

	constexpr int32_t vtex_fallback_side = 32;

	constexpr int32_t vtex_write_largest = 16384;

	constexpr uint16_t vtex_write_resource_version = 1;

	constexpr uint32_t resource_red2_fourcc = 0x32444552u;

	constexpr double vtex_psnr_identical = 99.0;

	struct vtex_light_table {

		float to_linear [ 256 ] = { };
		float edges [ 255 ] = { };

	};

	struct vtex_box_axis {

		base::list < int32_t > start;
		base::list < int32_t > count;
		base::list < int32_t > offset;
		base::list < float > weight;

	};

	struct vtex_float_image {

		int32_t width = 0;
		int32_t height = 0;
		base::list < float > values;

	};

	struct vtex_write_options {

		int32_t format = vtex_rgba8888;
		bool srgb = true;
		bool mips = true;
		bool fallback = true;
		bool dependencies = true;
		const wchar_t* source = nullptr;
		bc7_encode_settings bc7;

	};

	bool vtex_write_format ( int32_t format );

	int32_t vtex_write_mip_count ( int32_t format, int32_t width, int32_t height );

	void vtex_light_build ( vtex_light_table& out );

	uint8_t vtex_light_encode ( const vtex_light_table& table, float value );

	void vtex_box_axis_build ( int32_t from, int32_t to, vtex_box_axis& out );

	void vtex_box_reduce ( const uint8_t* bytes, const vtex_float_image* floats, int32_t width, int32_t height, int32_t to_width, int32_t to_height, bool srgb, const vtex_light_table& table, vtex_float_image& out );

	void vtex_float_to_bytes ( const vtex_float_image& in, bool srgb, const vtex_light_table& table, texture_image& out );

	void vtex_build_mips ( const texture_image& top, int32_t count, bool srgb, base::list < texture_image >& out );

	void vtex_resample ( const texture_image& image, int32_t width, int32_t height, bool srgb, texture_image& out );

	void vtex_reflectivity ( const texture_image& image, bool srgb, float* out );

	bool vtex_encode_level ( const texture_image& image, int32_t format, const bc7_encode_settings& settings, base::list < uint8_t >& out );

	void vtex_dependencies ( const wchar_t* source, base::list < uint8_t >& out );

	bool write_vtex ( const texture_image& image, const vtex_write_options& options, base::list < uint8_t >& out, base::text& problem );

	double vtex_psnr ( const texture_image& a, const texture_image& b, double& squared );

	double vtex_psnr_of ( double squared, double samples );

}