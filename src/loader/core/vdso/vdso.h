#pragma once

#include "loader/crash/image/image.h"

namespace loader {

	void core_vdso_module ( binary& file, crash_image& image );

	void core_kernel_pages ( binary& file, const crash_image& image );

}