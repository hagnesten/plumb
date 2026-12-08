#pragma once

#include "assets/vmdl/vmdl.h"

namespace assets {

	struct smd_bone {

		base::text name;
		int32_t parent = -1;
		float position [ 3 ] = { };
		float euler [ 3 ] = { };

	};

	struct smd_corner {

		int32_t parent = 0;
		float position [ 3 ] = { };
		float normal [ 3 ] = { };
		float uv [ 2 ] = { };
		int32_t links = 0;
		int32_t bones [ 4 ] = { };
		float weights [ 4 ] = { };

	};

	struct smd_scene {

		base::list < smd_bone > bones;
		base::list < smd_corner > corners;
		base::list < int32_t > triangle_materials;
		base::list < base::text > materials;
		int32_t bad_lines = 0;

	};

	void view_to_smd ( const float* view, float* out );

	void smd_to_view ( const float* source, float* out );

	void smd_euler_matrix ( const float* euler, float* out );

	void smd_bone_worlds ( const smd_scene& scene, base::list < float >& out );

	void write_smd ( const model_mesh& mesh, base::list < char >& out );

	bool read_smd ( const uint8_t* data, uint64_t size, smd_scene& out );

}