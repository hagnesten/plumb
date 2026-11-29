#pragma once

#include "idc/engine/engine.h"

namespace idc {

	constexpr int64_t bad_address = -1;

	bool same_chars ( const value& item, const wchar_t* word );

	int32_t list_count ( const value& item );

	value list_item ( const value& item, int32_t index );

}
