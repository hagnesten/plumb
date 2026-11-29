#pragma once

#include "loader/binary/binary.h"

namespace loader {

	struct raw_options {

		machine arch = machine::UNKNOWN;
		uint64_t base = 0;
		uint64_t entry = 0;
		bool has_arch = false;
		bool has_base = false;
		bool has_entry = false;
		bool has_order = false;
		bool big = false;
		bool wide = false;
		bool thumb = false;
		uint8_t bits = 0;

	};

	struct raw_machine_name {

		const wchar_t* name;
		machine arch;
		bool wide;
		bool big;
		bool thumb;
		uint8_t bits;

	};

	extern const raw_machine_name raw_machine_names [ ];

	extern const int32_t raw_machine_count;

	const raw_machine_name* raw_machine_named ( const wchar_t* name );

	bool raw_apply_machine ( const wchar_t* name, raw_options& out );

	bool raw_options_parse ( const wchar_t* text, raw_options& out, base::writer& problem );

	void raw_machine_list ( base::writer& out );

	const wchar_t* raw_machine_label ( const raw_options& options );

	void raw_options_text ( const raw_options& options, base::writer& out );

	bool raw_arguments ( binary& file, const wchar_t* arch, const wchar_t* place, base::writer& problem );

}
