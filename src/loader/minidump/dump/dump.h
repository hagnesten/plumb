#pragma once

#include "loader/minidump/reader/reader.h"
#include "loader/crash/image/image.h"

namespace loader {

	bool minidump_parse ( binary& file );

	void minidump_notes ( binary& file, const crash_image& image, const base::writer& handles );

}
