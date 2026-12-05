#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace inspect {

	double shannon ( const uint8_t* data, uint64_t size );

	int32_t entropy_blocks ( const uint8_t* data, uint64_t size, int32_t count, base::list < float >& out );

	const wchar_t* entropy_word ( double value );

}
