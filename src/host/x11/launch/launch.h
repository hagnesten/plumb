#pragma once

#include "host/launch/launch.h"
#include "host/loop/loop.h"
#include "ui/core/app/app.h"

namespace host {

	extern ui::app* program;

	extern render::gpu* device;

	extern bool software_only;

	void report ( const wchar_t* message );

}
