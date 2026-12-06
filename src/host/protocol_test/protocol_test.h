#pragma once

#include "base/types/types.h"

namespace host {

	bool protocol_test_mode ( );

	void* start_server_process ( const wchar_t* program, const wchar_t* arguments );

}