#pragma once

#include "plugins/models/core/core.h"
#include "assets/joints/joints.h"
#include "assets/ragdoll/ragdoll.h"

namespace models {

	bool ragdoll_from_doc ( const assets::editable_doc& doc, const assets::model_mesh& mesh, const base::list < float >& world, assets::ragdoll_state& out );

}