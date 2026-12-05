#pragma once

#include "wire/decode/tree/tree.h"
#include "wire/schema/model/model.h"

namespace wire {

	struct decode_options {

		const proto_schema* schema = nullptr;
		int32_t message = -1;
		format forced = format::COUNT;
		uint32_t exclude = 0;
		int32_t nesting = 0;

	};

	constexpr int32_t nesting_limit = 3;

	bool decode_as ( format kind, const uint8_t* data, int32_t size, const decode_options& options, decoded& out );

	void decode_any ( const uint8_t* data, int32_t size, const decode_options& options, decoded& out );

	void graft ( decoded& into, const decoded& inner, int32_t depth, int32_t offset );

	bool decode_text ( const uint8_t* data, int32_t size, decoded& out );

	void decode_raw ( const uint8_t* data, int32_t size, decoded& out );

}