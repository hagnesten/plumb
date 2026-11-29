#pragma once

#include "base/types/types.h"
#include "riscv/instruction/instruction.h"

namespace riscv {

	typedef bool ( *namer ) ( void* context, uint64_t address, wchar_t* out, int32_t room );

	void format_text ( const instruction& ins, wchar_t* out, int32_t room, namer name = nullptr, void* context = nullptr );

	struct csr_name {

		uint16_t number;
		const char* text;
		bool narrow;

	};

	struct csr_range {

		uint16_t first;
		uint16_t last;
		uint16_t start;
		const char* prefix;
		const char* suffix;
		bool narrow;
		bool odd_narrow;

	};

	extern const csr_name csr_names [ ];

	extern const int32_t csr_name_count;

	extern const csr_range csr_ranges [ ];

	extern const int32_t csr_range_count;

	extern const char* const integer_names [ 32 ];

	extern const char* const float_names [ 32 ];

	extern const char* const round_names [ 8 ];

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

	bool put_csr_name ( text_line& out, uint32_t number, uint32_t xlen );

	void put_csr ( text_line& out, uint32_t number, uint32_t xlen );

	void put_fence ( text_line& out, uint32_t set );

	void put_vtype ( text_line& out, uint32_t vtype );

	void put_operand ( text_line& out, const instruction& ins, const operand& item, namer name, void* context );

}
