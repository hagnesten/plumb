#pragma once

#include "base/types/types.h"
#include "arm32/instruction/instruction.h"

namespace arm32 {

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

	const char* shift_name ( shift modifier );

	const char* register_name ( uint32_t number );

	wchar_t bank_letter ( bank size );

	void put_decimal ( text_line& out, uint64_t value );

	void put_hex ( text_line& out, uint64_t value, bool prefix_small );

	void put_immediate ( text_line& out, int64_t value, bool plain );

	void put_float ( text_line& out, int64_t imm8 );

	void put_register ( text_line& out, bank size, uint32_t number );

	void put_modifier ( text_line& out, const operand& item );

	void put_list ( text_line& out, const operand& item );

	void put_vector_list ( text_line& out, const operand& item );

	void put_memory ( text_line& out, const operand& item );

	void put_operand ( text_line& out, const instruction& ins, const operand& item, namer name, void* context );

}
