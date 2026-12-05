#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace inspect {

	enum class row_kind : int32_t {

		HEADING,
		FIELD,
		TEXT,

	};

	struct info_row {

		row_kind kind = row_kind::FIELD;
		base::text name;
		base::text value;
		base::text meaning;
		uint64_t offset = 0;
		uint32_t size = 0;
		bool located = false;

	};

	struct info_report {

		base::list < info_row > rows;

	};

	struct byte_view {

		const uint8_t* data = nullptr;
		uint64_t size = 0;

	};

	void add_heading ( info_report& out, const wchar_t* title );

	void add_text ( info_report& out, const wchar_t* text );

	info_row& add_field ( info_report& out, const wchar_t* name, const wchar_t* value, const wchar_t* meaning );

	info_row& add_number ( info_report& out, const wchar_t* name, uint64_t value, int32_t digits, const wchar_t* meaning );

	info_row& add_raw ( info_report& out, const byte_view& view, const wchar_t* name, uint64_t offset, uint32_t size, const wchar_t* meaning );

	bool in_range ( const byte_view& view, uint64_t offset, uint64_t size );

	uint8_t u8 ( const byte_view& view, uint64_t offset );

	uint16_t u16 ( const byte_view& view, uint64_t offset, bool big = false );

	uint32_t u32 ( const byte_view& view, uint64_t offset, bool big = false );

	uint64_t u64 ( const byte_view& view, uint64_t offset, bool big = false );

	void ascii_at ( const byte_view& view, uint64_t offset, uint64_t room, base::writer& out );

	void flag_names ( uint64_t value, const uint64_t* bits, const wchar_t* const* names, int32_t count, base::writer& out );

	void unix_time ( uint64_t seconds, base::writer& out );

}
