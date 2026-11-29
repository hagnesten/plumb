#pragma once

#include "base/types/types.h"
#include "base/writer/writer.h"
#include "loader/idb/model/model.h"

namespace loader::idb {

	struct type_cursor {

		const uint8_t* at = nullptr;
		const uint8_t* end = nullptr;
		bool failed = false;

		uint8_t peek ( ) const;

		uint8_t byte ( );

		uint32_t dt ( );

		uint32_t de ( );

		bool name ( base::writer& out );

		bool done ( ) const;

	};

	struct typedef_width {

		const wchar_t* name;
		uint8_t size;

	};

	extern const wchar_t* const byte_registers [ 8 ];

	extern const wchar_t* const word_registers [ 8 ];

	extern const wchar_t* const half_registers [ 8 ];

	extern const wchar_t* const segment_registers [ 6 ];

	extern const typedef_width standard_widths [ 61 ];

	bool register_text ( uint32_t reg, uint64_t size, bool wide, base::writer& out );

	bool location_text ( const database& data, type_cursor& in, uint64_t size, bool explicit_stack, base::writer& out );

	const local_type* local_type_at ( const database& data, uint32_t ordinal );

	uint64_t named_size ( const database& data, const wchar_t* name, int32_t depth );

	uint64_t type_size ( const database& data, type_cursor& in, int32_t depth );

	const wchar_t* simple_type ( uint8_t value, bool wide );

	const wchar_t* calling_name ( uint8_t convention );

	bool local_type_name ( const database& data, uint32_t ordinal, base::writer& out );

	bool named_type ( const database& data, type_cursor& in, base::writer& out );

	void join_declarator ( base::writer& out, const wchar_t* type, const wchar_t* declarator );

	void skip_attributes ( type_cursor& in );

	bool render_type ( const database& data, type_cursor& in, const wchar_t* declarator, type_cursor* fields, base::writer& out, int32_t depth );

	bool render_function ( const database& data, type_cursor& in, const wchar_t* declarator, type_cursor* fields, base::writer& out, int32_t depth );

	bool type_text ( const database& data, const uint8_t* type, uint32_t size, const uint8_t* fields, uint32_t fields_size, const wchar_t* name, base::writer& out );

	bool flag_type ( uint32_t flags, uint64_t size, base::writer& out );

	void describe_locals ( database& data );

}
