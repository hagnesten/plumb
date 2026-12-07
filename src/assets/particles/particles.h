#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "assets/kv3/kv3.h"

namespace assets {

	enum class particle_source : int32_t {

		LITERAL,
		RANDOM,
		ATTRIBUTE,
		AGE,
		AGE_FRACTION,
		SYSTEM_AGE,
		PARTICLE_NUMBER,
		CONTROL_POINT,
		NUMBER_FRACTION,
		SPEED,
		NOISE,
		VECTOR_COMPONENT,

	};

	constexpr int32_t particle_curve_keys = 16;

	constexpr int32_t particle_control_limit = 64;

	constexpr int32_t particle_gradient_stops = 8;

	constexpr float particle_light_spread = 2.5f;

	constexpr float particle_light_strength = 0.35f;

	enum class scalar_expression : int32_t {

		ADD,
		SUBTRACT,
		MULTIPLY,
		DIVIDE,
		INPUT_1,
		MIN,
		MAX,
		MOD,

	};

	struct particle_float {

		particle_source source = particle_source::LITERAL;
		float value = 0.0f;
		float low = 0.0f;
		float high = 0.0f;
		float in0 = 0.0f;
		float in1 = 1.0f;
		float out0 = 0.0f;
		float out1 = 1.0f;
		int32_t attribute = 0;
		int32_t control = 0;
		int32_t component = 0;
		bool remap = false;
		float factor = 1.0f;
		bool multiply = false;
		int32_t keys = 0;
		float curve [ particle_curve_keys ] [ 4 ] = { };

	};

	enum class vector_source : int32_t {

		LITERAL,
		CONTROL_POINT,
		ATTRIBUTE,
		CONTROL_DELTA,
		VELOCITY,

	};

	struct particle_vector {

		vector_source source = vector_source::LITERAL;
		float value [ 3 ] = { };
		float scale [ 3 ] = { 1.0f, 1.0f, 1.0f };
		int32_t control = 0;
		int32_t other = 0;
		int32_t attribute = 0;

	};

	enum class vector_expression : int32_t {

		ADD,
		SUBTRACT,
		MULTIPLY,
		DIVIDE,
		INPUT_1,
		MIN,
		MAX,
		CROSS,

	};

	enum class particle_kind : int32_t {

		UNKNOWN,
		EMIT_INSTANT,
		EMIT_CONTINUOUS,
		EMIT_MAINTAIN,
		INIT_SPHERE,
		INIT_BOX,
		INIT_LIFETIME,
		INIT_RADIUS,
		INIT_ALPHA,
		INIT_COLOR,
		INIT_ROTATION,
		INIT_ROTATION_SPEED,
		INIT_SEQUENCE,
		INIT_FLOAT,
		INIT_VECTOR,
		INIT_VELOCITY,
		INIT_TRAIL,
		INIT_OFFSET,
		INIT_RING,
		OP_DECAY,
		OP_MOVEMENT,
		OP_FADE_IN,
		OP_FADE_OUT,
		OP_FADE_IN_SIMPLE,
		OP_FADE_OUT_SIMPLE,
		OP_FADE_AND_KILL,
		OP_RADIUS,
		OP_COLOR,
		OP_SPIN,
		OP_SPIN_UPDATE,
		OP_OSCILLATE_SCALAR,
		OP_OSCILLATE_VECTOR,
		OP_ALPHA_DECAY,
		OP_LERP_SCALAR,
		OP_LERP_VECTOR,
		OP_VELOCITY_DECAY,
		OP_SET_FLOAT,
		OP_RAMP_SCALAR,
		OP_SET_VECTOR,
		OP_MAX_VELOCITY,
		OP_CLAMP_SCALAR,
		INIT_VELOCITY_NOISE,
		INIT_SCALE_VELOCITY,
		INIT_AGE_NOISE,
		INIT_GLOBAL_SCALE,
		INIT_INHERIT,
		INIT_DISTANCE_CP,
		INIT_WARP,
		INIT_NORMAL_OFFSET,
		INIT_CREATION_NOISE,
		INIT_SNAPSHOT,
		OP_INHERIT,
		OP_NOISE,
		OP_VECTOR_NOISE,
		OP_LERP_ATTRIBUTE,
		OP_EXPRESSION,
		OP_DISTANCE_CP,
		OP_PLANE_CULL,
		OP_DISTANCE_CULL,
		OP_DAMPEN_CP,
		OP_RADIUS_DECAY,
		OP_END_CAP_DECAY,
		OP_END_CAP_TIMED,
		INIT_PATH,
		INIT_MOVE_BETWEEN,
		INIT_GRID,
		INIT_COUNT_REMAP,
		INIT_SCALAR_TO_VECTOR,
		OP_REMAP_SPEED,
		OP_CULL,
		OP_ROTATE_AXIS,
		OP_NORMALIZE,
		INIT_GROUND,
		INIT_TRANSFORM_VECTOR,
		INIT_NORMAL_VELOCITY,
		OP_VECTOR_ATTRIBUTE,
		OP_ORIENT_2D,
		INIT_SEQUENCE_LIFE,
		OP_REMAP_CP_VECTOR,
		OP_REMAP_CP_SCALAR,
		OP_DOT_PRODUCT,
		OP_RESTART,
		OP_CP_DISTANCE,
		OP_SET_TO_CP,
		OP_DECAY_MAINTAIN,
		OP_REMAP_SCALAR,
		PRE_SET_CP,
		PRE_SET_CPS,
		PRE_CP_DISTANCE,
		PRE_REMAP_CP,
		PRE_STOP_AFTER,
		PRE_PLAYER,
		PRE_CENTER,
		PRE_CHOOSE_CHILDREN,
		OP_CHILD_CP,
		OP_CHILD_CPS,
		PRE_CP_ORIENT,
		PRE_CP_POINT_AT,
		INIT_ORIENT_ROTATIONS,
		OP_ORIENT_ROTATIONS,
		OP_CP_ROTATION,
		OP_CP_YAW,
		INIT_NORMAL_ALIGN,
		INIT_DIRECTION_VECTOR,
		INIT_VECTOR_EXPRESSION,
		OP_VECTOR_EXPRESSION,
		INIT_VELOCITY_CP,
		INIT_FROM_KILLED,
		OP_GROUND,
		INIT_VELOCITY_RADIAL,
		INIT_ORIENT_CP,
		OP_ORIENT_CP,
		OP_MODEL_CPS,
		INIT_EXPRESSION,
		OP_POINT_NEXT,
		OP_VELOCITY_VECTOR,
		OP_VECTOR_DISTANCE,
		OP_VECTOR_FLOAT,
		OP_DIRECTION_CP,
		INIT_SPIRAL,
		INIT_FROM_CPS,
		PRE_ENABLE_CHILDREN,
		PRE_CP_EXPRESSION,
		PRE_GRAVITY_CP,
		OP_PATH,
		OP_VELOCITY_MATCH,
		OP_COLOR_RANDOM,
		OP_CROSS,
		INIT_EPITROCHOID,
		OP_LOOP_SPHERE,
		OP_DIFFERENCE_PREVIOUS,
		PRE_SPEED_CP,
		OP_CP_VELOCITY,
		OP_CP_TO_VECTOR,
		OP_VISIBILITY,
		OP_CONNECT_PARENT,
		INIT_RADIUS_OBJECT,
		PRE_MODEL_VOLUME,
		INIT_SEQUENCE_MODEL,
		PRE_RADIAL_SCREEN,
		NOTHING,

	};

	enum class particle_draw : int32_t {

		SPRITES,
		TRAILS,
		ROPES,
		MODELS,
		LIGHTS,
		OTHER,

	};

	enum class particle_blend : int32_t {

		ALPHA,
		ADD,
		MOD,

	};

	struct particle_op {

		particle_kind kind = particle_kind::UNKNOWN;
		int32_t node = -1;
		bool off = false;
		int32_t control = 0;
		int32_t field = 3;
		bool scale_initial = false;
		float start = 0.0f;
		particle_float inputs [ 3 ];
		particle_vector vector_inputs [ 2 ];
		float scalars [ 8 ] = { };
		float vectors [ 4 ] [ 3 ] = { };
		float colors [ 2 ] [ 4 ] = { };
		int32_t second = 0;
		int32_t stops = 0;
		float gradient [ particle_gradient_stops ] [ 4 ] = { };

	};

	enum class particle_orient : int32_t {

		SCREEN,
		SCREEN_Z,
		WORLD_Z,
		NORMAL,
		SCREEN_NORMAL,
		FULL,

	};

	struct particle_renderer {

		particle_draw draw = particle_draw::SPRITES;
		particle_blend blend = particle_blend::ALPHA;
		int32_t node = -1;
		bool off = false;
		base::text texture;
		float animation_rate = 0.1f;
		bool fit_lifetime = false;
		bool flat = false;
		bool alpha_from_rgb = false;
		base::text model;
		bool ignore_radius = false;
		int32_t submodel_field = -1;
		float radius_scale = 1.0f;
		float alpha_scale = 1.0f;
		float max_length = 2000.0f;
		float min_length = 0.0f;
		float overbright = 1.0f;
		particle_orient orient = particle_orient::SCREEN;
		float length_scale = 1.0f;
		float length_fade = 0.0f;
		float taper = 1.0f;
		float tail_alpha = 1.0f;
		float tail_color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float v_world = 0.0f;
		float v_scroll = 0.0f;
		float v_offset = 0.0f;
		int32_t tessellation = 0;
		bool flip_u = false;
		bool flip_v = false;

	};

	struct particle_child {

		base::text path;
		float delay = 0.0f;
		int32_t group = 0;
		int32_t index = -1;
		bool end_cap = false;

	};

	struct particle_system {

		kv3_document document;
		int32_t max_particles = 1000;
		int32_t initial_particles = 0;
		float radius = 5.0f;
		float lifespan = 1.0f;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float rotation = 0.0f;
		float rotation_speed = 0.0f;
		int32_t sequence = 0;
		float bounds [ 6 ] = { -10.0f, -10.0f, -10.0f, 10.0f, 10.0f, 10.0f };
		base::list < particle_op > pre_emission;
		base::list < particle_op > emitters;
		base::list < particle_op > initializers;
		base::list < particle_op > operators;
		base::list < particle_renderer > renderers;
		base::list < particle_child > children;
		int32_t unsupported = 0;
		float preview [ particle_control_limit ] [ 3 ] = { };
		uint64_t preview_mask = 0;

	};

	struct particle_class_name {

		const wchar_t* name;
		particle_kind kind;

	};

	extern const particle_class_name particle_classes [ ];

	extern const int32_t particle_class_count;

	extern const wchar_t* const particle_section_keys [ 4 ];

	particle_kind particle_class_kind ( const wchar_t* name );

	float kv3_number ( const kv3_document& document, int32_t node, const wchar_t* key, float fallback );

	void kv3_vector ( const kv3_document& document, int32_t node, const wchar_t* key, float* out, int32_t count, float fallback );

	void kv3_color ( const kv3_document& document, int32_t node, const wchar_t* key, float* out );

	particle_float read_particle_float ( const kv3_document& document, int32_t node, const wchar_t* key, float fallback );

	particle_vector read_particle_vector ( const kv3_document& document, int32_t node, const wchar_t* key );

	bool particle_renderer_known ( const wchar_t* name );

	float particle_curve ( const float ( *keys ) [ 4 ], int32_t count, float x );

	void particle_gradient ( const particle_op& op, float t, float* out );

	void read_op_gradient ( const kv3_document& document, int32_t input, particle_op& out );

	void read_particle_op ( const kv3_document& document, int32_t node, particle_op& out );

	void read_particle_renderer ( const kv3_document& document, int32_t node, particle_renderer& out );

	bool load_particle_system ( const uint8_t* data, uint64_t size, particle_system& out );

	bool read_particle_definition ( particle_system& out );

}