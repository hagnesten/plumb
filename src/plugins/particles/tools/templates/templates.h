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

	void template_flash ( assets::kv3_tree& tree );

	void template_tracer ( assets::kv3_tree& tree );

	void template_trail ( assets::kv3_tree& tree );

	void template_rope ( assets::kv3_tree& tree );

	void template_child ( assets::kv3_tree& tree, const wchar_t* path, double delay );

	void build_template ( effect_template kind, const wchar_t* name, assets::particle_effect& effect );

}