#pragma once

#include "base/types/types.h"
#include "dalvik/instruction/instruction.h"

namespace dalvik {

	typedef bool ( *resolver ) ( const void* context, kind type, uint32_t index, wchar_t* out, int32_t room );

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

	extern const char hex_lower [ 17 ];

	extern const char hex_upper [ 17 ];

	void put_decimal ( text_line& out, uint64_t value );

	void put_hex ( text_line& out, uint64_t value, int32_t digits );

	void put_signed_hex ( text_line& out, int64_t value );

	void put_register ( text_line& out, uint32_t reg );

	const char* reference_prefix ( kind type );

	void put_operand ( text_line& out, const instruction& ins, const operand& item, resolver name, const void* context );

	void format_text ( const instruction& ins, wchar_t* out, int32_t room, resolver name = nullptr, const void* context = nullptr );

}
