#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/writer/writer.h"
#include "typelib/store/store.h"

namespace typelib {

	constexpr uint32_t library_version = 1;

	struct library_reader {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		uint64_t at = 0;
		bool failed = false;

		uint64_t number ( );

		int64_t signed_number ( );

		uint8_t byte ( );

	};

	void put_unsigned ( base::list < uint8_t >& out, uint64_t value );

	void put_signed ( base::list < uint8_t >& out, int64_t value );

	void save_library ( const store& db, base::list < uint8_t >& out );

	bool load_library ( const uint8_t* data, uint64_t size, store& db, base::writer& problem );

	bool save_library_file ( const store& db, const wchar_t* path );

	bool load_library_file ( const wchar_t* path, store& db, base::writer& problem );

}
