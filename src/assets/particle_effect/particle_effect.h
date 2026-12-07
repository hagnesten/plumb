#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "assets/kv3_edit/kv3_edit.h"
#include "assets/particle_sim/particle_sim.h"

namespace assets {

	struct effect_system {

		base::text path;
		bool linked = false;
		kv3_tree tree;
		base::list < uint8_t > compiled;

	};

	struct effect_state {

		base::text label;
		uint64_t merge = 0;
		base::list < effect_system > systems;

	};

	struct particle_effect {

		base::text name;
		base::list < effect_system > systems;
		base::list < effect_state > history;
		int32_t at = 0;
		int32_t saved_at = 0;
		uint32_t revision = 0;

	};

	constexpr int32_t effect_history_limit = 256;

	void effect_begin ( particle_effect& effect, const wchar_t* name );

	int32_t effect_add_system ( particle_effect& effect, const wchar_t* path, bool linked, const kv3_document& document );

	int32_t effect_find_system ( const particle_effect& effect, const wchar_t* path );

	void effect_children ( const effect_system& system, base::list < base::text >& out );

	bool effect_same_children ( const base::list < effect_system >& a, const base::list < effect_system >& b );

	void effect_commit ( particle_effect& effect, const wchar_t* label, uint64_t merge );

	bool effect_undo ( particle_effect& effect );

	bool effect_redo ( particle_effect& effect );

	bool effect_jump ( particle_effect& effect, int32_t state );

	bool effect_dirty ( const particle_effect& effect );

	void effect_entry ( const effect_system& system, particle_entry& out );

	void effect_scene ( const particle_effect& effect, particle_scene& scene, bool reset );

}