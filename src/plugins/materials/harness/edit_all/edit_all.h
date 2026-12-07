#pragma once

#include "plugins/api/api.h"
#include "assets/editable_doc/editable_doc.h"

namespace harness {

	bool edit_material_doc ( assets::editable_doc& doc );

	bool material_edit_all_mode ( plugin::host& owner );

}