#pragma once

#include "base/types/types.h"
#include "ppc/forms/forms.h"

namespace ppc {

	extern const form prefixed_forms [ ];

	extern const int32_t prefixed_form_count;

	bool prefixed ( uint32_t prefix, uint32_t suffix, instruction& out );

}
