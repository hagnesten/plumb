#pragma once

#include "plugins/api/api.h"
#include "plugins/shared/local_archive/local_archive.h"

namespace harness {

	class edited_source : public stage::texture_source {

	public:

		bool read_map ( const wchar_t* texture, stage::model_map& out ) override;

		bool read_bytes ( const wchar_t* path, base::list < uint8_t >& out ) override;

		services::local_archive* base_source = nullptr;
		base::text edited_path;
		base::list < uint8_t > edited_bytes;
		int32_t served = 0;

	};

	bool model_particles_all_mode ( plugin::host& owner );

}