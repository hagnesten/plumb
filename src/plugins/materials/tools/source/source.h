#pragma once

#include "plugins/shared/services/services.h"

namespace materials {

	class preview_source : public stage::texture_source {

	public:

		bool read_map ( const wchar_t* texture, stage::model_map& out ) override;

		bool read_bytes ( const wchar_t* path, base::list < uint8_t >& out ) override;

		services::archive_access* archive = nullptr;

		base::text material;

		base::list < uint8_t > bytes;

	};

	void build_preview_sphere ( const wchar_t* material, assets::model_mesh& out );

}