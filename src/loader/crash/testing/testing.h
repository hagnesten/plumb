#pragma once

#include "loader/crash/image/image.h"

namespace loader {

	struct crash_bytes {

		base::list < uint8_t > bytes;
		bool big = false;

		void u8 ( uint64_t value );

		void u16 ( uint64_t value );

		void u32 ( uint64_t value );

		void u64 ( uint64_t value );

		void zeros ( uint64_t count );

		void align ( uint64_t unit );

		void ascii ( const char* text, bool terminate );

		void utf16 ( const wchar_t* text );

		void put32 ( uint64_t at, uint32_t value );

		void put64 ( uint64_t at, uint64_t value );

		void raw ( const uint8_t* data, uint64_t count );

		uint32_t at ( ) const;

	};

	struct crash_report {

		wchar_t* out = nullptr;
		int32_t room = 0;
		int32_t length = 0;
		int32_t failures = 0;
		int32_t passed = 0;
		const wchar_t* suite = L"crash";

		void put ( const wchar_t* text );

		void check ( bool good, const wchar_t* what );

		void finish ( );

	};

	bool crash_note_has ( const binary& file, const wchar_t* needle );

	bool crash_has_function ( const binary& file, const wchar_t* name, uint64_t address );

	bool crash_has_label ( const binary& file, const wchar_t* name, uint64_t address );

	int32_t crash_section_named ( const binary& file, const wchar_t* name );

	const crash_register* crash_register_named ( const crash_image& image, int32_t thread, const wchar_t* name );

	void crash_damage ( const crash_bytes& source, const wchar_t* label, crash_report& report );

}
