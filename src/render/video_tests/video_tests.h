#pragma once

#ifdef PLUMB_HARNESS

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/writer/writer.h"
#include "render/video/video.h"
#include "render/h264_decode/h264_decode.h"

namespace render {

	struct video_trial {

		int32_t width = 0;
		int32_t height = 0;
		int32_t frames = 0;
		int32_t qp = h264_default_qp;
		bool lossless = false;
		bool noise = false;
		int32_t dump_frames = 0;
		const wchar_t* name = L"";

	};

	struct video_outcome {

		bool exact = true;
		bool decoded = true;
		bool sync_right = true;
		int32_t keys = 0;
		int32_t first_bad = -1;
		double luma_sum = 0.0;
		double luma_low = 1000.0;
		double chroma_low = 1000.0;
		uint64_t key_bytes = 0;
		uint64_t other_bytes = 0;
		uint64_t file_bytes = 0;
		int32_t token_uses [ 5 ] [ 68 ] = { };
		const wchar_t* problem = nullptr;

	};

	void video_test_picture ( int32_t width, int32_t height, int32_t frame, bool noise, base::list < uint8_t >& bgra );

	double video_test_psnr ( const uint8_t* a, const uint8_t* b, int32_t width, int32_t height, int32_t stride );

	bool video_test_tables ( const h264_decoder& decoder, base::writer& notes );

	bool video_test_blocks ( h264_decoder& decoder, base::writer& notes );

	void video_test_trial ( const video_trial& trial, const wchar_t* dump_folder, base::writer& sizes, video_outcome& outcome );

	int32_t video_self_test ( wchar_t* report, int32_t room, const wchar_t* dump_folder );

}

#endif