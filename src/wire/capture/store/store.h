#pragma once

#include "wire/capture/model/model.h"

namespace wire {

	constexpr uint32_t capture_magic = 0x45524957;

	constexpr uint32_t capture_version = 1;

	void put_u32 ( base::list < char >& out, uint32_t value );

	void put_u64 ( base::list < char >& out, uint64_t value );

	void put_text ( base::list < char >& out, const wchar_t* text );

	void serialize_capture ( const capture& source, base::list < char >& out );

	bool parse_capture ( const char* data, int32_t size, capture& out );

	bool save_capture ( const capture& source, const wchar_t* path );

	bool load_capture ( const wchar_t* path, capture& out );

	void describe_packet ( const packet& item, base::list < char >& out );

	void export_text ( const capture& source, base::list < char >& out );

	void export_json ( const capture& source, base::list < char >& out );

}