#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "typelib/store/store.h"

namespace typelib {

	void append_text ( base::list < char >& out, const char* text );

	void append_number ( base::list < char >& out, int64_t value );

	void base_text ( const store& db, int32_t type, base::list < char >& out );

	void type_text ( const store& db, int32_t type, const char* name, base::list < char >& out, int32_t depth = 0 );

	void function_text ( const store& db, int32_t function, base::list < char >& out );

	void record_text ( const store& db, int32_t type, base::list < char >& out );

}
