#pragma once

#include "assets/particle_effect/particle_effect.h"

namespace particles {

	enum class effect_template : int32_t {

		EMPTY,
		SMOKE,
		SPARKS,
		TRACER,
		TRAIL,
		ROPE,
		EXPLOSION,
		DUST,
		EMBERS,
		MUZZLE_FLASH,
		WATER_SPLASH,
		MAGIC_RING,
		RAIN,
		COUNT,

	};

	constexpr int32_t template_count = static_cast < int32_t > ( effect_template::COUNT );

	extern const wchar_t* const template_names [ template_count ];

	extern const wchar_t* const template_notes [ template_count ];

	extern const int32_t template_motions [ template_count ];

	void template_root ( assets::kv3_tree& tree, int32_t limit );

	int32_t tb_list ( assets::kv3_tree& tree, const wchar_t* key );

	int32_t tb_module ( assets::kv3_tree& tree, int32_t list, const wchar_t* name );

	void tb_number ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, double value, bool whole );

	void tb_string ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, const wchar_t* value );

	void tb_vector ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, double x, double y, double z );

	void tb_color ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, int32_t r, int32_t g, int32_t b );

	void template_smoke ( assets::kv3_tree& tree, int32_t burst );

	void template_sparks ( assets::kv3_tree& tree, int32_t burst, bool warm );

	void template_flash ( assets::kv3_tree& tree, double size, double life_time );

	void template_tracer ( assets::kv3_tree& tree );

	void template_trail ( assets::kv3_tree& tree );

	void template_rope ( assets::kv3_tree& tree );

	void template_child ( assets::kv3_tree& tree, const wchar_t* path, double delay );

	void template_dust ( assets::kv3_tree& tree );

	void template_embers ( assets::kv3_tree& tree );

	void template_droplets ( assets::kv3_tree& tree, bool from_killed, int32_t count, double speed );

	void template_ripple ( assets::kv3_tree& tree, bool from_killed );

	void template_ring ( assets::kv3_tree& tree );

	void template_rain ( assets::kv3_tree& tree );

	int32_t tb_emit_burst ( assets::kv3_tree& tree, int32_t list, double count );

	void tb_range ( assets::kv3_tree& tree, int32_t list, const wchar_t* name, const wchar_t* low_key, const wchar_t* high_key, double low, double high, bool whole );

	void build_template ( effect_template kind, const wchar_t* name, assets::particle_effect& effect );

}