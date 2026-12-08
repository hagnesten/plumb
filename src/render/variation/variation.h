#pragma once

#include "base/list/list.h"

namespace render {

	constexpr int32_t variation_axis_room = 16;

	constexpr uint32_t variation_weight_tag = 0x77676874u;

	struct variation_source {

		const uint8_t* bytes = nullptr;
		uint64_t size = 0;
		uint64_t gvar = 0;
		int32_t axis_count = 0;
		float coords [ variation_axis_room ] = { };

	};

	uint16_t variation_u16 ( const variation_source& source, uint64_t at );

	uint32_t variation_u32 ( const variation_source& source, uint64_t at );

	float variation_f2dot14 ( const variation_source& source, uint64_t at );

	bool variation_active ( const variation_source& source );

	bool variation_coords ( const uint8_t* bytes, uint64_t size, uint64_t fvar, uint64_t avar, uint32_t tag, float value, float* coords, int32_t& axis_count );

	float variation_scalar ( const variation_source& source, const float* peak, const float* start, const float* end );

	uint64_t variation_points ( const variation_source& source, uint64_t at, uint64_t limit, int32_t point_count, base::list < int32_t >& out, bool& all );

	uint64_t variation_deltas ( const variation_source& source, uint64_t at, uint64_t limit, int32_t count, base::list < float >& out );

	void variation_infer ( const float* original, const base::list < int32_t >& ends, const bool* touched, float* deltas, int32_t point_count );

	bool variation_glyph ( const variation_source& source, uint16_t glyph, int32_t point_count, const float* xs, const float* ys, const base::list < int32_t >& ends, float* dx, float* dy );

}