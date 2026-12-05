#pragma once

#include "loader/binary/binary.h"
#include "typelib/targets/targets.h"

namespace analysis {

	bool android_binary ( const loader::binary& file );

	bool driver_binary ( const loader::binary& file );

	int32_t library_order ( const loader::binary& file, typelib::target_kind* out, int32_t room );

}