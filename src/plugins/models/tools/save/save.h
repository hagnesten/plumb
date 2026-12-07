#pragma once

#include "plugins/models/core/core.h"

namespace models {

	bool model_output_path ( const wchar_t* folder, const wchar_t* game_path, base::writer& out );

	bool save_model_to ( const assets::model_doc& doc, const wchar_t* path );

	bool verify_saved_model ( const assets::model_doc& doc, const wchar_t* path, assets::model_compare& compared );

}