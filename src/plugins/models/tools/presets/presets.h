#pragma once

#include "plugins/models/core/core.h"

namespace models {

	struct hitbox_preset {

		base::text bone;
		float low [ 3 ] = { };
		float high [ 3 ] = { };
		float radius = 0.0f;
		bool used = false;

	};

	int32_t read_hitbox ( const assets::kv3_tree& tree, int32_t node, hitbox_preset& out );

	int32_t write_hitbox_preset ( const assets::editable_doc& doc, const base::list < assets::outline_item >& outline, base::list < char >& out );

	bool read_hitbox_preset ( const uint8_t* data, uint64_t size, base::list < hitbox_preset >& out );

	int32_t apply_hitbox_preset ( assets::editable_doc& doc, const base::list < assets::outline_item >& outline, base::list < hitbox_preset >& presets, doc_history::doc_step* step );

}