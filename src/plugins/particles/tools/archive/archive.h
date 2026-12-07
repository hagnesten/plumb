#pragma once

#include "plugins/shared/services/services.h"
#include "platform/files/files.h"

namespace particles {

	class local_archive : public services::archive_access {

	public:

		~local_archive ( ) override;

		bool open ( const wchar_t* path );

		const assets::asset_archive* archive ( ) const override;

		int32_t find ( const wchar_t* path ) override;

		bool extract ( int32_t entry, base::list < uint8_t >& out ) override;

		int32_t picked ( ) const override;

		bool read_map ( const wchar_t* texture, stage::model_map& out ) override;

		bool read_bytes ( const wchar_t* path, base::list < uint8_t >& out ) override;

		platform::mapping map;
		assets::asset_archive files;
		bool ready = false;

	};

	constexpr int32_t local_texture_limit = 256;

}