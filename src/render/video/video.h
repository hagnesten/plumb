#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace render {

	struct bit_writer {

		base::list < uint8_t > bytes;
		uint32_t current = 0;
		int32_t used = 0;

	};

	struct video_writer {

		int32_t width = 0;
		int32_t height = 0;
		int32_t padded_width = 0;
		int32_t padded_height = 0;
		int32_t fps = 30;
		base::list < uint8_t > sps;
		base::list < uint8_t > pps;
		base::list < uint8_t > media;
		base::list < uint32_t > sizes;
		base::list < uint8_t > luma;
		base::list < uint8_t > blue;
		base::list < uint8_t > red;

	};

	constexpr uint32_t video_timescale = 30000;

	constexpr uint32_t video_pcm_type = 25;

	void bits_put ( bit_writer& out, uint32_t value, int32_t count );

	void bits_ue ( bit_writer& out, uint32_t value );

	void bits_se ( bit_writer& out, int32_t value );

	void bits_align ( bit_writer& out );

	void bits_trailing ( bit_writer& out );

	void nal_escape ( const base::list < uint8_t >& rbsp, uint8_t header, base::list < uint8_t >& out );

	bool video_begin ( video_writer& video, int32_t width, int32_t height, int32_t fps );

	void video_frame ( video_writer& video, const uint8_t* bgra );

	void video_finish ( const video_writer& video, base::list < uint8_t >& out );

	void box_u32 ( base::list < uint8_t >& out, uint32_t value );

	void box_u16 ( base::list < uint8_t >& out, uint32_t value );

	void box_tag ( base::list < uint8_t >& out, const char* tag );

	size_t box_open ( base::list < uint8_t >& out, const char* tag );

	void box_close ( base::list < uint8_t >& out, size_t start );

	void box_matrix ( base::list < uint8_t >& out );

}