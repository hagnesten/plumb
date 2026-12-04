#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "gauge/source/source.h"
#include "fitting/model/model.h"

namespace fitting {

	struct guess_context {

		const gauge::source* from = nullptr;
		base::list < gauge::region > regions;
		int32_t pointer_size = 8;

	};

	void prepare_guess ( guess_context& context, const gauge::source& from );

	int32_t region_of ( const guess_context& context, uint64_t value );

	bool plausible_float ( uint32_t bits );

	bool plausible_double ( uint64_t bits );

	bool printable_run ( const uint8_t* bytes, int32_t size, int32_t& length );

	bool wide_run ( const uint8_t* bytes, int32_t size, int32_t& length );

	kind guess_pointer ( const guess_context& context, uint64_t value, bool first, int32_t& entries );

	int32_t guess_class ( model& m, int32_t index, const guess_context& context, uint64_t base );

}
