#pragma once

#include "loader/binary/binary.h"

namespace loader {

	bool dos_parse ( binary& file );

	bool dos_format ( format type );

}
