#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace wire {

	enum class format : uint8_t {

		RAW,
		TEXT,
		JSON,
		PROTOBUF,
		MSGPACK,
		CBOR,
		BSON,
		FRAMED,
		HTTP,
		WEBSOCKET,
		COUNT,

	};

	struct node {

		int32_t depth = 0;
		base::text label;
		base::text value;
		int32_t start = 0;
		int32_t length = 0;

	};

	struct decoded {

		format kind = format::RAW;
		int32_t score = 0;
		base::list < node > nodes;

	};

	constexpr int32_t decode_depth = 12;

	node& add_node ( decoded& out, int32_t depth, const wchar_t* label, const wchar_t* value, int32_t start, int32_t length );

	const wchar_t* format_name ( format kind );

	bool mostly_text ( const uint8_t* data, int32_t length );

	void quote_bytes ( const uint8_t* data, int32_t length, base::writer& out );

	void hex_bytes ( const uint8_t* data, int32_t length, base::writer& out );

}