#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "wire/crypt/recover/recover.h"

namespace debugger {

	constexpr int64_t image_limit = 160ll << 20;

	int32_t read_image ( base::list < wire::memory_block >& out );

}