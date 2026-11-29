#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace host {

	bool idb_mode ( );

	void idb_apply ( const wchar_t* source, base::list < wchar_t >& text );

}
