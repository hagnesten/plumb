#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "typelib/store/store.h"

namespace typelib {

	bool spell_record ( const store& db, int32_t type, const base::list < uint32_t >& alias, base::list < char >& out );

	void emit_check_program ( const store& db, const char* prologue, base::list < char >& out );

	bool write_check_program ( const store& db, const char* prologue, const wchar_t* path );

	bool write_text_file ( const wchar_t* path, const base::list < char >& text );

	int32_t emit_case_programs ( const wchar_t* folder );

}
