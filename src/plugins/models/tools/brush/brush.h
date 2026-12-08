#pragma once

#include "plugins/models/core/core.h"
#include "assets/weights/weights.h"

namespace models {

	constexpr float brush_radius_pixels = 36.0f;

	constexpr float brush_strength = 0.08f;

	constexpr float brush_spacing = 4.0f;

	float brush_falloff ( float distance, float radius );

	int32_t paint_weights ( const assets::model_mesh& mesh, const float* center, float radius, int32_t bone, float strength, bool subtract, base::list < assets::vertex_weights >& values, base::list < int32_t >& touched );

	void merge_touched ( base::list < int32_t >& into, const base::list < int32_t >& more );

	void show_weights ( assets::model_mesh& mesh, const base::list < assets::vertex_weights >& values, const base::list < int32_t >& touched );

}