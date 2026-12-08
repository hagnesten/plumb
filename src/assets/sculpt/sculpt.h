#pragma once

#include "assets/mesh_topology/mesh_topology.h"

namespace assets {

	constexpr int32_t sculpt_brush_count = 11;

	constexpr int32_t sculpt_dab_limit = 4096;

	enum class sculpt_brush : int32_t {

		draw,
		clay,
		inflate,
		smooth,
		flatten,
		pinch,
		crease,
		grab,
		scrape,
		layer,
		blob

	};

	extern const wchar_t* const sculpt_brush_names [ sculpt_brush_count ];

	struct sculpt_settings {

		sculpt_brush brush = sculpt_brush::draw;
		float radius = 1.0f;
		float strength = 0.5f;
		float spacing = 0.25f;
		float delta [ 3 ] = { };
		int32_t mirror = -1;
		bool subtract = false;
		bool front_only = true;

	};

	struct sculpt_surface {

		base::list < float > positions;
		base::list < float > normals;
		base::list < int32_t > weld;
		base::list < int32_t > members;
		base::list < int32_t > neighbor_start;
		base::list < int32_t > neighbors;
		base::list < int32_t > first_vertex;
		int32_t welds = 0;

	};

	struct sculpt_report {

		int32_t dabs = 0;
		int32_t touched = 0;
		float largest_move = 0.0f;

	};

	bool build_sculpt_surface ( const topology_mesh& mesh, sculpt_surface& out );

	void sculpt_normals ( const topology_mesh& mesh, sculpt_surface& surface );

	bool parse_sculpt_brush ( const wchar_t* name, sculpt_brush& out );

	void sculpt_dab ( sculpt_surface& surface, const base::list < float >& start, const sculpt_settings& settings, const float* center, base::list < uint8_t >& touched );

	bool sculpt_stroke ( const topology_mesh& mesh, const base::list < float >& points, const sculpt_settings& settings, base::list < float >& moved, base::list < uint8_t >& touched, sculpt_report& report );

}