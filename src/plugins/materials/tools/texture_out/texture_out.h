#pragma once

#include "plugins/materials/core/core.h"
#include "assets/vtex_write/vtex_write.h"
#include "base/writer/writer.h"

namespace materials {

	struct texture_written {

		int32_t width = 0;
		int32_t height = 0;
		int32_t mips = 0;
		int32_t format = 0;
		int64_t bytes = 0;
		double psnr = 0.0;

	};

	bool texture_format_named ( const wchar_t* name, int32_t& format );

	void texture_game_path ( const wchar_t* path, base::writer& out );

	bool write_png_texture ( const wchar_t* png_path, const wchar_t* game_path, int32_t format, bool data, const wchar_t* folder, base::writer& written_path, texture_written& info, base::text& problem );

	int32_t texture_self_test ( base::writer& notes );

}