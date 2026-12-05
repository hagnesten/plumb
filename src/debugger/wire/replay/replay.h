#pragma once

#include "base/types/types.h"
#include "base/writer/writer.h"
#include "wire/capture/model/model.h"

namespace debugger {

	bool wire_replay ( uint64_t socket, wire::api call, const uint8_t* bytes, int32_t size, base::writer& problem );

}