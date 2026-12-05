#pragma once

#include "bytecode/instruction/instruction.h"
#include "loader/script/model/model.h"

namespace bytecode {

	struct lua_fields {

		uint32_t code = 0;
		int64_t a = 0;
		int64_t b = 0;
		int64_t c = 0;
		int64_t bx = 0;
		int64_t sbx = 0;
		int64_t ax = 0;
		int64_t sj = 0;
		bool k = false;

	};

	const lua_op* lua_table ( loader::script_kind kind, int32_t minor, int32_t& count );

	uint32_t lua_word ( const loader::script_image& image, const uint8_t* at );

	void lua_split ( const loader::script_image& image, uint32_t word, lua_fields& out );

	const lua_op* lua_find ( const loader::script_image& image, uint32_t word, lua_fields& fields );

	bool lua_stored_name ( const loader::script_image& image, const loader::script_function& item, uint32_t word, int64_t value, base::text& out );

	void lua_name_functions ( loader::script_image& image, const uint8_t* data, uint64_t size );

	void lua_closure ( instruction& out, const loader::script_image& image, const loader::script_function& item, int64_t slot );

	void lua_append ( instruction& out, const wchar_t* text );

	void lua_value ( instruction& out, int64_t value );

	void lua_constant ( instruction& out, const base::list < base::text >& list, int64_t index );

	bool lua_decode ( const loader::script_image& image, const uint8_t* data, uint64_t size, int32_t function, uint64_t address, instruction& out );

}