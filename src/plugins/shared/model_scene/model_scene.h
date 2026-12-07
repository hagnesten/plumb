#pragma once

#include "plugins/shared/stage/stage.h"
#include "assets/vmdl/vmdl.h"
#include "render/camera/camera.h"

namespace stage {

	constexpr float model_frame_margin = 1.25f;

	constexpr int32_t model_slot_limit = 31;

	constexpr int32_t model_texture_limit = 2048;

	struct model_texture {

		base::text material;
		base::list < uint8_t > pixels;
		int32_t width = 0;
		int32_t height = 0;
		int32_t format = 0;
		model_map maps [ 3 ];
		int32_t flags = 0;

	};

	bool read_material ( texture_source& source, const wchar_t* material, model_texture& out );

	void frame_model ( const assets::model_mesh& mesh, float aspect, render::orbit_camera& camera );

	void prepare_frame ( const render::orbit_camera& camera, math::rect view, float dpi, scene_frame& out );

	bool project_point ( const scene_frame& frame, math::rect view, const float* point, math::vec2& out );

	void transform_point ( const float* matrix, const float* point, float* out );

	class model_scene {

	public:

		int32_t material_slot ( const wchar_t* material );

		void parts ( const assets::model_mesh& mesh, uint32_t lod_bit, uint64_t groups, base::list < int32_t >& triples );

		void render ( plugin::host& gpu, const void* owner, const assets::model_mesh& mesh, int32_t mesh_revision, uint32_t lod_bit, uint64_t groups, const scene_frame& frame, render::color background, const base::list < float >& lines, int32_t lines_revision, particle_stage* effects = nullptr, const base::list < float >* quads = nullptr, const base::list < int32_t >* batches = nullptr );

		void forget ( );

		texture_source* source = nullptr;
		base::list < model_texture > textures;
		int32_t textures_revision = 0;
		int32_t textures_uploaded = -1;
		int32_t mesh_uploaded = -1;
		int32_t mesh_uploads = 0;
		int32_t lines_uploaded = -1;

	};

}