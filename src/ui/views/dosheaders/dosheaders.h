#pragma once

#include "ui/views/headers/headers.h"

namespace ui {

	void dos_heading ( base::list < header_row >& rows, const wchar_t* title );

	void dos_field ( const loader::binary& file, base::list < header_row >& rows, const wchar_t* name, uint64_t at, uint32_t size, const wchar_t* meaning );

	void dos_text_row ( base::list < header_row >& rows, const wchar_t* name, uint64_t at, uint32_t size, const wchar_t* value, const wchar_t* meaning );

	void dos_stub_rows ( const loader::binary& file, base::list < header_row >& rows, bool stub );

	void mz_header_rows ( const loader::binary& file, base::list < header_row >& rows );

	void ne_header_rows ( const loader::binary& file, base::list < header_row >& rows );

	void le_header_rows ( const loader::binary& file, base::list < header_row >& rows );

	void boot_header_rows ( const loader::binary& file, base::list < header_row >& rows );

	bool dos_header_rows ( const loader::binary& file, base::list < header_row >& rows );

}
