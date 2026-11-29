#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "loader/idb/model/model.h"

namespace loader::idb {

	void dump_put ( base::list < wchar_t >& out, const wchar_t* text );

	void dump_escaped ( base::list < wchar_t >& out, const wchar_t* text );

	void dump_database ( const database& data, const wchar_t* path, base::list < wchar_t >& out );

}
