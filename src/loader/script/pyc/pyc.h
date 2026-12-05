#pragma once

#include "loader/script/model/model.h"

namespace loader {

	struct marshal_value {

		uint8_t type = 0;
		base::text text;
		base::text raw;
		base::list < base::text > items;
		base::list < base::text > raw_items;
		uint64_t offset = 0;
		uint64_t length = 0;

	};

	struct marshal_reader {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		uint64_t at = 0;
		int32_t minor = 0;
		int32_t depth = 0;
		bool broken = false;
		base::list < marshal_value > refs;
		script_image* image = nullptr;

		uint8_t u8 ( );

		uint32_t u32 ( );

		bool value ( marshal_value& out );

		bool code ( marshal_value& out );

	};

	void marshal_quote ( const uint8_t* bytes, uint64_t length, bool binary, base::writer& out );

	bool pyc_read ( const uint8_t* data, uint64_t size, script_image& out );

	bool pyc_parse ( binary& file );

}