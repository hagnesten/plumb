#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace loader {

	void put32 ( base::list < uint8_t >& bytes, uint32_t value );

	void put_text ( base::list < uint8_t >& bytes, const char* text );

	int32_t lines_self_test ( wchar_t* report, int32_t room );

}
