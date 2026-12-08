#pragma once

#include "assets/dmx/dmx.h"
#include "assets/mesh_import/mesh_import.h"
#include "assets/vmdl/vmdl.h"

namespace assets {

	void model_to_dmx ( const model_mesh& mesh, dmx_document& out );

	bool dmx_joint_worlds ( const dmx_document& doc, int32_t model, base::list < int32_t >& joints, base::list < int32_t >& parents, base::list < float >& positions );

	bool import_from_dmx ( const dmx_document& doc, import_mesh& out );

}