#pragma once

#include "typelib/preprocess/preprocess.h"

namespace typelib {

	bool is_punct ( const token& item, mark value );

	void append_spelling ( const pool& names, const token& item, base::list < char >& out );

}
