#pragma once

#include "ui/core/app/app.h"
#include "decompiler/namer/namer.h"

namespace ui {

	struct other_names : decompiler::namer {

		app* owner = nullptr;

		bool name ( uint64_t address, bool code, wchar_t* out, int32_t room ) override;

		bool literal ( uint64_t address, wchar_t* out, int32_t room ) override;

	};

}
