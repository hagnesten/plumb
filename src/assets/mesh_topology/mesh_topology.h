#pragma once

#include "assets/editable_doc/editable_doc.h"
#include "base/text/text.h"

namespace assets {

	struct topology_call {

		int32_t mesh = -1;
		int32_t data_block = -1;
		int32_t object = -1;
		int32_t node = -1;
		int32_t vertex_buffer = 0;
		int32_t index_buffer = 0;
		int64_t start = 0;
		int64_t count = 0;
		int64_t base_vertex = 0;
		int64_t vertex_count = 0;
		bool meshlets = false;
		bool morphs = false;

	};

	struct topology_edit {

		base::list < int32_t > sources;
		base::list < float > positions;
		base::list < uint32_t > triangles;
		base::list < int32_t > blend_with;
		base::list < float > blend_weight;

	};

	struct topology_mesh {

		base::list < float > positions;
		base::list < uint32_t > triangles;
		int32_t vertex_count = 0;

	};

	bool read_topology_calls ( const editable_doc& doc, int32_t mesh, base::list < topology_call >& out );

	bool read_topology_mesh ( const editable_doc& doc, const topology_call& call, topology_mesh& out );

	bool read_buffer_topology ( const editable_doc& doc, int32_t mesh, int32_t vertex_buffer, topology_mesh& out );

	bool topology_blocks ( const editable_doc& doc, const topology_call& call, base::list < int32_t >& out );

	bool morph_room ( const editable_doc& doc, const topology_call& call, int32_t added, base::text& problem );

	bool apply_topology ( editable_doc& doc, const topology_call& call, const topology_edit& edit, base::list < int32_t >& raw_blocks, base::text& problem );

}