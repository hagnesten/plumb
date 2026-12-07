#pragma once

#include "plugins/api/api.h"
#include "base/list/list.h"
#include "base/writer/writer.h"
#include "assets/model/model.h"

namespace harness {

	extern plugin::host* bound;

	void bind ( plugin::host& owner );

	const wchar_t* argument ( const wchar_t* name );

	uint64_t number_argument ( const wchar_t* name, uint64_t fallback );

	void append ( base::list < char >& out, const base::writer& line );

	void write_text ( const wchar_t* path, const base::list < char >& out );

	void map_archive_parts ( const wchar_t* path, assets::asset_archive& archive );

}