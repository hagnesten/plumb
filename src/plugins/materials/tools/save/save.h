#pragma once

#include "plugins/materials/core/core.h"
#include "base/writer/writer.h"

namespace materials {

	bool material_output_path ( const wchar_t* folder, const wchar_t* game_path, base::writer& out );

	bool save_material_to ( const assets::editable_doc& doc, const wchar_t* path );

	bool verify_saved_material ( const assets::editable_doc& doc, const wchar_t* path, assets::editable_compare& compared );

}