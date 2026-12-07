#include "ui/plugins/builtin/builtin.h"

#if defined ( PLUMB_STATIC_PLUGINS )

#include "plugins/vpk/core/core.h"
#include "plugins/particles/core/core.h"
#include "plugins/models/core/core.h"
#include "plugins/materials/core/core.h"

const ui::builtin_plugin ui::builtin_plugins [ ] = {
	{ L"vpk", vpk::create },
	{ L"particles", particles::create },
	{ L"models", models::create },
	{ L"materials", materials::create }
};

const int32_t ui::builtin_plugin_count = 4;

#else

const ui::builtin_plugin ui::builtin_plugins [ ] = { { L"", nullptr } };

const int32_t ui::builtin_plugin_count = 0;

#endif