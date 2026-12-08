#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "render/h264/h264.h"
#include "render/h264_encode/h264_encode.h"

namespace render {

	struct video_writer {

		int32_t width = 0;
		int32_t height = 0;
		int32_t padded_width = 0;
		int32_t padded_height = 0;
		int32_t fps = 30;
		int32_t qp = h264_default_qp;
		int32_t key_interval = h264_key_interval;
		bool lossless = false;
		base::list < uint8_t > sps;
		base::list < uint8_t > pps;
		base::list < uint8_t > media;
		base::list < uint32_t > sizes;
		base::list < uint32_t > sync;
		base::list < uint8_t > luma;
		base::list < uint8_t > blue;
		base::list < uint8_t > red;
		h264_encoder encoder;

	};

	constexpr uint32_t video_timescale = 30000;

	constexpr uint32_t video_pcm_type = 25;

	bool video_begin ( video_writer& video, int32_t width, int32_t height, int32_t fps, int32_t qp = h264_default_qp );

	void video_convert ( video_writer& video, const uint8_t* bgra );

	void video_pcm_frame ( video_writer& video, base::list < uint8_t >& nal );

	void video_frame ( video_writer& video, const uint8_t* bgra );

	void video_finish ( const video_writer& video, base::list < uint8_t >& out );

	void box_u32 ( base::list < uint8_t >& out, uint32_t value );

	void box_u16 ( base::list < uint8_t >& out, uint32_t value );

	void box_tag ( base::list < uint8_t >& out, const char* tag );

	size_t box_open ( base::list < uint8_t >& out, const char* tag );

	void box_close ( base::list < uint8_t >& out, size_t start );

	void box_matrix ( base::list < uint8_t >& out );

}