#pragma once

#include "loader/binary/binary.h"

namespace loader {

	enum class vector_kind : uint8_t {

		CODE,
		LITTLE16,
		BIG32,

	};

	struct raw_vector {

		machine arch;
		uint64_t address;
		vector_kind kind;
		const wchar_t* name;
		bool reset;

	};

	extern const raw_vector raw_vector_table [ ];

	extern const int32_t raw_vector_count;

	bool raw_inside ( const binary& file, uint64_t address, uint64_t length );

	bool raw_add_function ( binary& file, const wchar_t* name, uint64_t address, bool entry );

	bool raw_pointer ( const binary& file, uint64_t address, vector_kind kind, uint64_t& value );

	int32_t raw_avr_vectors ( binary& file );

	int32_t raw_big_vectors ( binary& file, int32_t count, int32_t reset_slot );

	int32_t raw_vectors ( binary& file );

}
