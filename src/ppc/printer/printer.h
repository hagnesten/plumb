#pragma once

#include "base/types/types.h"
#include "ppc/instruction/instruction.h"

namespace ppc {

	typedef bool ( *namer ) ( void* context, uint64_t address, wchar_t* out, int32_t room );

	void format_text ( const instruction& ins, wchar_t* out, int32_t room, namer name = nullptr, void* context = nullptr );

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

	void put_decimal ( text_line& out, uint64_t value );

	void put_hex ( text_line& out, uint64_t value );

	void put_immediate ( text_line& out, int64_t value );

	void put_register ( text_line& out, const wchar_t* prefix, uint32_t number );

	void put_condition_bit ( text_line& out, uint32_t number );

	void put_operand ( text_line& out, const instruction& ins, const operand& item, namer name, void* context );

}
