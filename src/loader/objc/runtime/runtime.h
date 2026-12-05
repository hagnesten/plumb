#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct objc_reader {

		const binary* file = nullptr;
		bool wide = true;
		bool arm64e = false;
		uint64_t low = 0;
		uint64_t high = 0;
		uint64_t base = 0;

		bool bytes ( uint64_t address, uint8_t* out, uint32_t count ) const;

		bool u32 ( uint64_t address, uint32_t& out ) const;

		bool pointer ( uint64_t address, uint64_t& out ) const;

		uint64_t decode ( uint64_t raw ) const;

		int32_t text ( uint64_t address, wchar_t* out, int32_t room ) const;

	};

	struct objc_method {

		base::text name;
		uint64_t imp = 0;

	};

	struct objc_counts {

		int32_t classes = 0;
		int32_t categories = 0;
		int32_t methods = 0;
		int32_t selectors = 0;
		int32_t references = 0;

	};

	bool objc_section ( const binary& file, const wchar_t* name, uint64_t& address, uint64_t& size );

	bool objc_methods ( const objc_reader& r, uint64_t list, base::list < objc_method >& out );

	bool objc_import_name ( const binary& file, uint64_t slot, wchar_t* out, int32_t room );

	bool objc_class_name ( const objc_reader& r, uint64_t klass, wchar_t* out, int32_t room, uint64_t& ro, bool& meta );

	void objc_name_imp ( binary& file, uint64_t imp, const wchar_t* text );

	void objc_add_label ( binary& file, uint64_t address, const wchar_t* text );

	int32_t objc_apply ( binary& file, objc_counts& counts );

}