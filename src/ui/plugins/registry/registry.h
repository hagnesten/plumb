#pragma once

#include "ui/core/app/app.h"
#include "plugins/api/api.h"

namespace ui {

	struct builtin_plugin {

		const wchar_t* id;
		plugin::entry create;

	};

	constexpr int32_t builtin_plugin_count = 2;

	extern const builtin_plugin builtin_plugins [ builtin_plugin_count ];

	extern const wchar_t* plugin_command_labels [ plugin_command_slots ];

	extern const wchar_t* plugin_command_keys [ plugin_command_slots ];

	bool plugin_in_list ( const wchar_t* list, const wchar_t* id );

}