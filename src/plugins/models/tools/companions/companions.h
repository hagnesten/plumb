#pragma once

#include "plugins/models/core/core.h"

namespace models {

	constexpr int32_t companion_limit = 4;

	extern const wchar_t* const companion_arms_path;

	extern const wchar_t* const companion_default_glove;

	int32_t companion_bone_map ( const assets::model_mesh& main, const assets::model_mesh& companion, const wchar_t* attach, base::list < int32_t >& out );

	void append_companion ( assets::model_mesh& display, const assets::model_mesh& main, const model_companion& companion );

	int32_t read_companion_attachments ( const base::list < uint8_t >& bytes, model_companion& companion );

	void build_display_mesh ( const assets::model_mesh& main, const base::list < model_companion >& companions, assets::model_mesh& out );

}