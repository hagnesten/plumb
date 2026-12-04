#pragma once

#include "ui/core/app/app.h"

namespace ui {

	struct fit_type_group {

		const wchar_t* caption;
		int32_t first;
		int32_t count;
		const wchar_t* labels [ 5 ];

	};

	extern const fit_type_group fit_type_groups [ 7 ];

	constexpr int32_t fit_row_limit = 20000;

	constexpr int32_t fit_chain_limit = 12;

	constexpr double fit_fade = 1.6;

	const wchar_t* memory_leaf_name ( const wchar_t* path );

	bool fit_vtable_name ( void* context, int32_t owner, int32_t node, int32_t entry, wchar_t* out, int32_t room );

}
