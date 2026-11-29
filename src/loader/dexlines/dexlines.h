#pragma once

#include "loader/dex/dex.h"
#include "loader/dexdebug/dexdebug.h"
#include "loader/dexvalues/dexvalues.h"

namespace loader {

	struct dex_line {

		base::text text;
		base::text note;
		uint64_t target = 0;
		uint8_t depth = 0;

	};

	void dex_add_line ( base::list < dex_line >& out, const base::writer& text, uint8_t depth, const wchar_t* note, uint64_t target );

	void dex_annotation_lines ( const dex_part& part, const dex_annotation& item, uint8_t depth, base::list < dex_line >& out );

	void dex_set_lines ( const dex_part& part, uint32_t set, uint8_t depth, base::list < dex_line >& out );

	void dex_class_lines ( const dex_part& part, uint32_t def, base::list < dex_line >& out );

	void dex_method_lines ( const dex_image& image, const dex_method& method, base::list < dex_line >& out );

	int32_t dex_head_lines ( const dex_image& image, uint64_t item, base::list < dex_line >& out );

	void dex_method_access ( const dex_image& image, uint64_t item, base::writer& out );

	uint32_t dex_parameter_name ( const dex_debug& info, uint32_t index );

}
