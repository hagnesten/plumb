#pragma once

#include "isa/instruction/instruction.h"
#include "isa/operands/operands.h"

namespace isa {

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

	void put_signed ( text_line& out, int64_t value, bool sign, bool hex );

	void put_placeholder ( text_line& out, const instruction& ins, const placeholder& item );

	void put_template ( text_line& out, const instruction& ins, const char* text, int32_t start, int32_t end );

	void format_text ( const instruction& ins, wchar_t* out, int32_t room );

	int32_t operand_text ( const instruction& ins, int32_t index, wchar_t* out, int32_t room, bool& label, uint64_t& target );

}
