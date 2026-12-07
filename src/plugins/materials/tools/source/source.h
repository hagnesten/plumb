#pragma once

#include "plugins/shared/services/services.h"

namespace materials {

	constexpr int32_t preview_texture_limit = 512;

	constexpr int32_t preview_bgra_format = 9;

	class preview_source : public stage::texture_source {

	public:

		bool read_map ( const wchar_t* texture, stage::model_map& out ) override;

		bool read_bytes ( const wchar_t* path, base::list < uint8_t >& out ) override;

		void tint_pixels ( base::list < uint8_t >& pixels ) const;

		services::archive_access* archive = nullptr;

		base::text material;

		bool is_color_texture ( const wchar_t* texture ) const;

		base::text color_texture;

		base::list < uint8_t > bytes;

		float tint [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	};

	void build_preview_sphere ( const wchar_t* material, assets::model_mesh& out );

}