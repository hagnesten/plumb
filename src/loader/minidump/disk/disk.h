#pragma once

#include "loader/crash/splice/splice.h"

namespace loader {

	bool minidump_disk_matches ( const binary& disk, const crash_module& module );

	void minidump_relocate ( const binary& disk, uint64_t bias, uint64_t base, base::list < crash_piece >& pieces, int32_t first );

	bool minidump_wow_path ( const wchar_t* path, base::writer& out );

	bool minidump_disk_module ( binary& file, crash_module& module, base::list < crash_piece >& pieces );

	void minidump_load_disk ( binary& file, crash_image& image );

}
