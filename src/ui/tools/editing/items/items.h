#pragma once

#include "base/types/types.h"
#include "base/writer/writer.h"

namespace ui {

	enum class item_kind : uint8_t {

		BYTE,
		WORD,
		DWORD,
		QWORD,
		FLOAT,
		DOUBLE,
		ASCII,
		UTF16,
		FUNC,

	};

	struct item_shape {

		item_kind kind = item_kind::BYTE;
		uint32_t count = 1;

	};

	bool parse_item ( const wchar_t* text, item_shape& out );

	void write_item ( const item_shape& shape, base::writer& out );

	uint32_t item_stride ( item_kind kind );

	const wchar_t* item_directive ( item_kind kind );

	void item_value ( item_kind kind, const uint8_t* bytes, int32_t available, base::writer& out );

	uint64_t text_item_size ( const uint8_t* bytes, uint64_t available, bool wide );

}
