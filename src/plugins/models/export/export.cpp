#include "plugins/models/export/export.h"

#if defined ( PLUMB_PLUGIN_DLL )

extern "C" __declspec ( dllexport ) plugin::tool* plumb_plugin ( uint32_t version ) {

	return models::create ( version );

}

#endif