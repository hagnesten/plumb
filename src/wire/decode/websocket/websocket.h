#pragma once

#include "wire/decode/guess/guess.h"

namespace wire {

	struct ws_frame {

		int32_t start = 0;
		int32_t header = 0;
		int32_t length = 0;
		uint8_t opcode = 0;
		bool fin = false;
		bool masked = false;
		bool compressed = false;
		uint8_t key [ 4 ] = { };

	};

	bool ws_frame_at ( const uint8_t* data, int32_t size, int32_t at, ws_frame& frame );

	const wchar_t* ws_opcode_name ( uint8_t opcode );

	bool decode_websocket ( const uint8_t* data, int32_t size, const decode_options& options, decoded& out );

}