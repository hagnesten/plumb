#include "plugins/materials/export/export.h"

#if defined ( PLUMB_PLUGIN_DLL )

extern "C" __declspec ( dllexport ) plugin::tool* plumb_plugin ( uint32_t version ) {

	return materials::create ( version );

}

#endif