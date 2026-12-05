#pragma once

#include "bytecode/instruction/instruction.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace bytecode {

	struct python_code {

		int32_t minor = 0;
		const uint8_t* code = nullptr;
		uint64_t size = 0;
		const base::list < base::text >* constants = nullptr;
		const base::list < base::text >* names = nullptr;
		const base::list < base::text >* locals = nullptr;
		const base::list < base::text >* cells = nullptr;

	};

	int32_t python_minor ( uint32_t magic );

	const python_op* python_table ( int32_t minor, int32_t& count );

	const python_op* python_find ( int32_t minor, uint32_t code );

	void python_item ( const base::list < base::text >* list, int64_t index, instruction& out );

	bool python_decode ( const python_code& unit, uint64_t offset, uint64_t origin, instruction& out );

}