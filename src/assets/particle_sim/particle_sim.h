#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "assets/particles/particles.h"
#include "assets/texture/texture.h"

namespace assets {

	struct particle {

		float position [ 3 ] = { };
		float velocity [ 3 ] = { };
		float radius = 5.0f;
		float base_radius = 5.0f;
		float lifetime = 1.0f;
		float age = 0.0f;
		float alpha = 1.0f;
		float base_alpha = 1.0f;
		float roll = 0.0f;
		float roll_speed = 0.0f;
		float yaw = 0.0f;
		float pitch = 0.0f;
		float normal [ 3 ] = { 0.0f, 0.0f, 1.0f };
		float color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float base_color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float sequence = 0.0f;
		float trail = 0.1f;
		float created = 0.0f;
		float scratch = 0.0f;
		float scratch_vector [ 3 ] = { };
		uint32_t id = 0;
		uint32_t seed = 0;
		bool dead = false;

	};

	struct particle_entry {

		particle_system system;
		base::text path;
		base::list < texture_sheet > sheets;
		base::list < int32_t > slots;
		bool hidden = false;

	};

	struct particle_instance {

		int32_t entry = -1;
		int32_t parent = -1;
		int32_t child = -1;
		float delay = 0.0f;
		float time = 0.0f;
		bool started = false;
		uint32_t random = 1;
		uint32_t next_id = 0;
		base::list < particle > particles;
		base::list < float > carry;
		const float* control = nullptr;
		const particle_instance* source = nullptr;
		const base::list < texture_sheet >* sheets = nullptr;
		base::list < particle > killed;
		const particle* spawning_from = nullptr;
		float restart = 0.0f;
		float local [ particle_control_limit ] [ 3 ] = { };
		float local_angles [ particle_control_limit ] [ 3 ] = { };
		float forced [ particle_control_limit ] [ 3 ] = { };
		uint64_t forced_mask = 0;
		float prior [ particle_control_limit ] [ 3 ] = { };
		float control_velocity [ particle_control_limit ] [ 3 ] = { };
		bool prior_set = false;
		float object_radius = 40.0f;
		bool end_cap = false;
		bool stopped = false;
		float stop_age = 0.0f;
		base::list < float > init_cost;
		base::list < float > init_spent;
		base::list < float > op_cost;

	};

	struct particle_scene {

		base::list < particle_entry > entries;
		base::list < particle_instance > instances;
		float time = 0.0f;
		float control [ particle_control_limit ] [ 3 ] = { };
		float control_base [ particle_control_limit ] [ 3 ] = { };
		float control_angles [ particle_control_limit ] [ 3 ] = { };
		int32_t control_motion [ particle_control_limit ] = { };
		float control_radius = 40.0f;
		float viewer [ 3 ] = { -200.0f, 0.0f, 64.0f };
		float stop_time = -1.0f;

	};

	constexpr float particle_never = 1.0e9f;

	constexpr int32_t particle_rope_pieces = 64;

	constexpr int32_t particle_rope_tessellation = 16;

	constexpr float particle_cost_blend = 0.1f;

	constexpr int32_t particle_killed_limit = 512;

	enum class control_motion : int32_t {

		STILL,
		ORBIT,
		SWAY,
		LINE,
		COUNT,

	};

	constexpr float control_turn_rate = 1.5f;

	constexpr float particle_step = 1.0f / 60.0f;

	constexpr int32_t particle_vertex_floats = 9;

	constexpr int32_t particle_batch_ints = 4;

	constexpr float particle_degrees = 0.0174532925f;

	float particle_random ( uint32_t& state );

	float particle_unit ( uint32_t seed, uint32_t salt );

	float evaluate_particle_float ( const particle_float& input, const particle& item, float time, uint32_t& random, int32_t limit, const float* control = nullptr );

	float particle_expression ( const particle_op& op, const particle& item, float time, uint32_t& random, int32_t limit, const float* control );

	float* particle_scalar ( particle& item, int32_t field );

	int32_t particle_field_read ( const particle& item, int32_t field, float* out );

	void particle_field_write ( particle& item, int32_t field, const float* value, int32_t count, bool scale );

	float particle_remap ( float value, const float* scalars );

	void particle_angle_matrix ( const float* degrees, float* out );

	void evaluate_particle_vector ( const particle_vector& input, const particle& item, const float* control, float* out );

	void apply_vector_expression ( vector_expression expression, const float* a, const float* b, bool normalize, float* out );

	float particle_noise ( const float* position, float time, float scale, uint32_t seed );

	void spawn_particle ( const particle_system& system, particle_instance& instance, particle& item );

	void step_particle_instance ( const particle_system& system, particle_instance& instance, float dt );

	void reset_particle_scene ( particle_scene& scene );

	void step_particle_scene ( particle_scene& scene, float dt );

	void run_pre_emission ( const particle_system& system, particle_instance& instance, particle_scene& scene );

	void set_child_controls ( const particle_system& system, int32_t at, particle_scene& scene );

	void move_controls ( particle_scene& scene );

	void apply_preview_controls ( particle_scene& scene );

	int32_t live_particles ( const particle_scene& scene );

	void particle_quads ( const particle_scene& scene, const float* right, const float* up, const float* forward, base::list < float >& vertices, base::list < int32_t >& batches );

	float lattice_noise ( int32_t x, int32_t y, uint32_t seed );

	float value_noise ( float x, float y, uint32_t seed );

	void particle_puff_texture ( int32_t size, base::list < uint8_t >& bgra );

}