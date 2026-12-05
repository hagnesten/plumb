#pragma once

#include "decompiler/builder/builder.h"
#include "decompiler/emit/flags/flags.h"
#include "base/list/list.h"

namespace decompiler {

	struct pointer_access {

		int32_t var;
		int64_t offset;
		uint8_t form;
		bool indexed;

	};

	uint8_t pointer_width ( const builder& b );

	void flow_pointers ( builder& b, base::list < uint8_t >& element );

	void flavor_elements ( builder& b, base::list < uint8_t >& element );

	void typed_pointers ( builder& b, base::list < uint8_t >& element );

	void void_compare_params ( builder& b, base::list < uint8_t >& element );

	void callee_typed_params ( builder& b, base::list < uint8_t >& element );

}