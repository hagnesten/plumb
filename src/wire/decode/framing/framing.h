#pragma once

#include "wire/decode/guess/guess.h"

namespace wire {

	enum class prefix : uint8_t {

		U32_BIG,
		U32_LITTLE,
		U16_BIG,
		U16_LITTLE,
		VARINT,
		U32_BIG_WITH_HEADER,
		COUNT,

	};

	struct frame_span {

		int32_t start = 0;
		int32_t header = 0;
		int32_t length = 0;

	};

	const wchar_t* prefix_name ( prefix kind );

	bool split_frames ( const uint8_t* data, int32_t size, prefix kind, base::list < frame_span >& frames );

	bool decode_framed ( const uint8_t* data, int32_t size, const decode_options& options, decoded& out );

}