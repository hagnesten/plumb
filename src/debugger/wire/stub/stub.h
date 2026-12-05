#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "wire/capture/model/model.h"

namespace debugger {

	wire::api replay_api ( wire::api call );

	void put_bytes ( base::list < uint8_t >& out, uint64_t value, int32_t width );

	void build_send_stub ( bool wide, bool standard_call, int32_t arguments, uint64_t function, uint64_t socket, uint64_t buffer, uint64_t length, base::list < uint8_t >& out );

}