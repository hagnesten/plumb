#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "loader/idb/model/model.h"

namespace host {

	bool idb_mode ( );

	void idb_apply ( const wchar_t* source, const loader::idb::database* data, base::list < wchar_t >& text );

}
