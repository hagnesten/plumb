#pragma once

#include "plugins/models/core/core.h"

namespace models {

	const wchar_t* archive_relative ( const wchar_t* game_path );

	bool model_output_path ( const wchar_t* folder, const wchar_t* game_path, base::writer& out );

	bool source_output_path ( const wchar_t* folder, const wchar_t* game_path, base::writer& out );

	bool save_model_to ( const assets::editable_doc& doc, const wchar_t* path );

	bool verify_saved_model ( const assets::editable_doc& doc, const wchar_t* path, assets::editable_compare& compared );

}