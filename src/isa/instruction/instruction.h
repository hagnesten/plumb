#pragma once

#include "isa/description/description.h"

namespace isa {

	constexpr int32_t name_room = 24;

	constexpr int32_t syntax_room = 80;

	constexpr int32_t unit_room = 6;

	struct instruction {

		uint64_t address = 0;
		uint64_t target = 0;
		uint64_t fallback = 0;
		const description* cpu = nullptr;
		int64_t values [ entry_fields ] = { };
		uint32_t units [ unit_room ] = { };
		char letters [ entry_fields ] = { };
		uint8_t widths [ entry_fields ] = { };
		char name [ name_room ] = { };
		char syntax [ syntax_room ] = { };
		int32_t row = -1;
		uint8_t length = 0;
		uint8_t count = 0;
		uint8_t fields = 0;
		uint8_t delay = 0;
		flow control = flow::NONE;
		bool direct = false;
		bool conditional = false;
		bool aimed = false;
		bool writes = false;
		bool forked = false;
		bool annulled = false;

		bool valid ( ) const {

			return name [ 0 ] != 0;

		}

		uint64_t next ( ) const {

			return address + length;

		}

	};

	bool field ( const instruction& ins, char letter, int64_t& value, int32_t& width );

	void set_field ( instruction& ins, char letter, int64_t value, int32_t width );

	int64_t sign_extend ( int64_t value, int32_t width );

	uint64_t wrap_target ( const instruction& ins, uint64_t value );

	void set_text ( char* out, int32_t room, const char* text );

	void add_text ( char* out, int32_t room, const char* text );

	void aim ( instruction& ins, uint64_t target );

}
