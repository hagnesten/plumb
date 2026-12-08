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

	struct attachment_preset {

		base::text name;
		base::text bone;
		float offset [ 3 ] = { };

	};

	struct joint_preset {

		base::text first;
		base::text second;
		float swing = 0.0f;
		float twist_min = 0.0f;
		float twist_max = 0.0f;

	};

	int32_t collect_rig_presets ( const assets::editable_doc& doc, const base::list < assets::outline_item >& outline, base::list < attachment_preset >& attachments, base::list < joint_preset >& joints );

	void write_rig_preset ( const base::list < attachment_preset >& attachments, const base::list < joint_preset >& joints, base::list < char >& out );

	int32_t read_rig_preset ( const uint8_t* data, uint64_t size, base::list < attachment_preset >& attachments, base::list < joint_preset >& joints );

	int32_t apply_rig_preset ( assets::editable_doc& doc, const base::list < attachment_preset >& attachments, const base::list < joint_preset >& joints );

	int32_t read_hitbox ( const assets::kv3_tree& tree, int32_t node, hitbox_preset& out );

	int32_t write_hitbox_preset ( const assets::editable_doc& doc, const base::list < assets::outline_item >& outline, base::list < char >& out );

	bool read_hitbox_preset ( const uint8_t* data, uint64_t size, base::list < hitbox_preset >& out );

	int32_t apply_hitbox_preset ( assets::editable_doc& doc, const base::list < assets::outline_item >& outline, base::list < hitbox_preset >& presets, doc_history::doc_step* step );

}