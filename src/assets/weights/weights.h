#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	constexpr int32_t weight_slots = 4;

	struct vertex_weights {

		int32_t bones [ weight_slots ] = { -1, -1, -1, -1 };
		float weights [ weight_slots ] = { };

	};

	struct weight_entry {

		int32_t bone = -1;
		float weight = 0.0f;

	};

	float weight_sum ( const vertex_weights& value );

	float weight_of ( const vertex_weights& value, int32_t bone );

	void quantize_weights ( vertex_weights& value );

	void keep_strongest ( const base::list < weight_entry >& entries, vertex_weights& out );

	void add_weight ( vertex_weights& value, int32_t bone, float amount );

	void set_weight ( vertex_weights& value, int32_t bone, float amount );

	void blend_weights ( const vertex_weights* sources, const float* factors, int32_t count, vertex_weights& out );

	bool same_weights ( const vertex_weights& a, const vertex_weights& b, float tolerance );

}