#pragma once

#include "plugins/particles/core/core.h"
#include "platform/files/files.h"

namespace harness {

	class edit_archive : public services::archive_access {

	public:

		~edit_archive ( ) override;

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

	constexpr int32_t edit_line_room = 1024;

	bool edit_mode ( particles::editor& editor, plugin::host& owner );

	bool edit_check ( particles::editor& editor, const wchar_t* rest, base::writer& result );

}