#pragma once

#include "host/headless/capture.h"

namespace host {

	uint32_t key_code ( const wchar_t* name, bool& control, bool& shift, bool& alt );

	bool capture_mode ( );

}
