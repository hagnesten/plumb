#include "plugins/vpk/export/export.h"

#if defined ( PLUMB_PLUGIN_DLL )

extern "C" __declspec ( dllexport ) plugin::tool* plumb_plugin ( uint32_t version ) {

	return vpk::create ( version );

}

#endif