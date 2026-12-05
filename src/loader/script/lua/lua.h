#pragma once

#include "loader/script/model/model.h"

namespace loader {

	struct lua_reader {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		uint64_t at = 0;
		int32_t version = 0;
		bool big = false;
		uint32_t int_size = 4;
		uint32_t size_size = 8;
		uint32_t number_size = 8;
		uint32_t integer_size = 8;
		bool broken = false;
		int32_t depth = 0;
		script_image* image = nullptr;

		uint8_t u8 ( );

		uint64_t fixed ( uint32_t width );

		uint64_t varint ( );

		uint64_t uleb ( );

		bool string ( base::text& out, bool& present );

		void number ( base::writer& out, bool integer );

		bool function ( int32_t parent, const base::text& source );

		bool jit_function ( base::list < int32_t >& stack );

	};

	bool lua_read ( const uint8_t* data, uint64_t size, script_image& out );

	bool lua_parse ( binary& file );

}