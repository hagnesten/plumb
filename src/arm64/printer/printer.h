#pragma once

#include "base/types/types.h"
#include "arm64/instruction/instruction.h"

namespace arm64 {

	typedef bool ( *namer ) ( void* context, uint64_t address, wchar_t* out, int32_t room );

	void format_text ( const instruction& ins, wchar_t* out, int32_t room, namer name = nullptr, void* context = nullptr );

	struct system_name {

		uint16_t code;
		const char* text;

	};

	extern const system_name system_names [ ];

	extern const int32_t system_name_count;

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

	const char* layout_name ( layout form );

	const char* shift_name ( shift modifier );

	wchar_t bank_letter ( bank size );

	const char* system_register_name ( uint32_t code );

	void put_decimal ( text_line& out, uint64_t value );

	void put_hex ( text_line& out, uint64_t value, bool prefix_small );

	void put_immediate ( text_line& out, int64_t value, bool plain );

	void put_float ( text_line& out, int64_t imm8 );

	void put_register ( text_line& out, bank size, uint32_t number, bool stack );

	void put_vector ( text_line& out, uint32_t number, layout form );

	void put_list ( text_line& out, const operand& item );

	void put_modifier ( text_line& out, const operand& item );

	void put_memory ( text_line& out, const operand& item );

	void put_operand ( text_line& out, const instruction& ins, const operand& item, namer name, void* context );

}
