#pragma once

#include "base/types/types.h"
#include "jvm/instruction/instruction.h"

namespace jvm {

	struct resolver {

		virtual bool label ( uint64_t address, wchar_t* out, int32_t room ) {

			return false;

		}

	};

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

	void put_decimal ( text_line& out, int64_t value );

	void put_label ( text_line& out, const instruction& ins, uint64_t target, resolver* names );

	void put_operand ( text_line& out, const instruction& ins, resolver* names );

	void format_text ( const instruction& ins, wchar_t* out, int32_t room, resolver* names = nullptr );

}
