#pragma once

#include "plugins/kit/kit.h"
#include "assets/particle_sim/particle_sim.h"
#include "assets/texture/texture.h"
#include "assets/vmdl/vmdl.h"
#include "render/camera/camera.h"
#include "base/text/text.h"

namespace stage {

	constexpr int32_t particle_entry_limit = 48;

	constexpr float particle_speed_rate = 1.5f;

	constexpr int32_t particle_puff_slot = plugin::particle_texture_slots - 1;

	constexpr int32_t particle_puff_size = 128;

	constexpr int32_t particle_decode_limit = 1024;

	constexpr int32_t particle_model_limit = 16;

	constexpr int32_t particle_model_vertex_limit = 400000;

	constexpr int32_t mesh_vertex_floats = 8;

	constexpr float particle_puff_brightness = 1.25f;

	constexpr int32_t particle_ghost_limit = 4;

	constexpr int32_t overlay_floats = 8;

	struct model_map {

		base::list < uint8_t > pixels;
		int32_t width = 0;
		int32_t height = 0;
		int32_t format = 0;
		bool hemi = false;

	};

	struct particle_player {

		bool playing = true;
		bool loop = true;
		float speed = 1.0f;
		double clock = 0.0;
		float carry = 0.0f;

	};

	struct scene_frame {

		float matrix [ 16 ] = { };
		float eye [ 3 ] = { };
		float light [ 3 ] = { };
		int32_t width = 0;
		int32_t height = 0;

	};

	class texture_source {

	public:

		virtual ~texture_source ( ) = default;

		virtual bool read_map ( const wchar_t* texture, model_map& out ) = 0;

		virtual bool read_bytes ( const wchar_t* path, base::list < uint8_t >& out ) = 0;

	};

	void frame_particles ( const float* bounds, render::orbit_camera& camera );

	class particle_stage {

	public:

		int32_t texture ( const wchar_t* name, assets::texture_sheet& sheet, bool alpha_from_rgb = false );

		void forget ( );

		void restart ( assets::particle_scene& scene, particle_player& player );

		void step ( assets::particle_scene& scene, particle_player& player );

		void slots ( assets::particle_scene& scene );

		int32_t model ( const wchar_t* path );

		bool model_ready ( const wchar_t* path ) const;

		int32_t model_mesh ( const assets::particle_scene& scene, base::list < float >& packed, base::list < uint32_t >& indices, base::list < int32_t >& parts ) const;

		void render ( assets::particle_scene& scene, particle_player& player, const render::orbit_camera& camera, const scene_frame& frame, render::color background );

		void upload_textures ( );

		void build_quads ( assets::particle_scene& scene, particle_player& player, const render::orbit_camera& camera, base::list < float >& vertices, base::list < int32_t >& batches );

		plugin::kit* kit = nullptr;
		texture_source* source = nullptr;
		base::list < base::text > textures;
		base::list < model_map > maps;
		base::list < assets::texture_sheet > sheets;
		int32_t revision = 0;
		int32_t uploaded = -1;
		base::list < base::text > model_names;
		base::list < assets::model_mesh > models;
		base::list < model_map > model_maps;
		int32_t model_revision = 0;
		int32_t model_uploaded = -1;
		base::text stand_in;
		int32_t stand_in_control = 0;
		base::list < base::list < assets::particle_instance > > ghosts;
		float ghost_fade = 0.35f;
		base::list < float > overlay;
		double step_seconds = 0.0;
		int32_t steps_taken = 0;
		int32_t quads = 0;

	};

}