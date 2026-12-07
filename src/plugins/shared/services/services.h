#pragma once

#include "plugins/shared/stage/stage.h"
#include "assets/model/model.h"

namespace services {

	constexpr const wchar_t* archive_name = L"vpk.archive";

	constexpr const wchar_t* particle_editor_name = L"particles.editor";

	class archive_access : public stage::texture_source {

	public:

		virtual const assets::asset_archive* archive ( ) const = 0;

		virtual int32_t find ( const wchar_t* path ) = 0;

		virtual bool extract ( int32_t entry, base::list < uint8_t >& out ) = 0;

		virtual int32_t picked ( ) const = 0;

	};

	class particle_editing {

	public:

		virtual ~particle_editing ( ) = default;

		virtual bool open_entry ( int32_t entry ) = 0;

	};

}