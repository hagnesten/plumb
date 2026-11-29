#pragma once

#include "base/types/types.h"
#include "wasm/instruction/instruction.h"

namespace wasm {

	typedef bool ( *resolver ) ( const void* context, kind type, uint32_t index, uint64_t scope, wchar_t* out, int32_t room );

	struct text_line {

		wchar_t* out;
		int32_t room;
		int32_t length;

		void put ( wchar_t value ) {

			if ( length < room - 1 )
				out [ length++ ] = value;

			out [ length ] = 0;

		}

		void put ( const char* text ) {

			while ( text && *text )
				put ( static_cast < wchar_t > ( *text++ ) );

		}

		void put ( const wchar_t* text ) {

			while ( text && *text )
				put ( *text++ );

		}

	};

	extern const char hex_digits [ 17 ];

	extern const char* const catch_names [ 4 ];

	const char* heap_text ( int64_t code );

	void put_named ( text_line& out, kind type, uint32_t index, uint64_t scope, resolver name, const void* context );

	void put_quoted ( text_line& out, const wchar_t* text );

	void put_trimmed ( text_line& out, double value );

	void put_decimal ( text_line& out, uint64_t value );

	void put_signed ( text_line& out, int64_t value );

	void put_hex ( text_line& out, uint64_t value, int32_t digits );

	void put_float ( text_line& out, uint64_t bits, bool wide );

	void put_value_type ( text_line& out, int64_t code, int64_t heap, resolver name = nullptr, const void* context = nullptr );

	void put_heap ( text_line& out, int64_t code, resolver name = nullptr, const void* context = nullptr );

	bool block_label ( const instruction& ins, resolver name, const void* context );

	void put_operand ( text_line& out, const instruction& ins, const operand& item, resolver name, const void* context );

	int32_t visible_operands ( const instruction& ins, int32_t* out, resolver name = nullptr, const void* context = nullptr );

	void format_text ( const instruction& ins, wchar_t* out, int32_t room, resolver name = nullptr, const void* context = nullptr );

}
