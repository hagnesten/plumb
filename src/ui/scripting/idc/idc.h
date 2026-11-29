#pragma once

#include "idc/host/host.h"
#include "idc/engine/engine.h"
#include "script/engine/engine.h"
#include "base/list/list.h"

namespace ui {

	class app;

	struct idc_bridge : idc::host {

		app* owner = nullptr;
		script::engine* values = nullptr;
		int32_t uses = 0;
		base::list < wchar_t > pending;

		void print ( const wchar_t* text, int32_t length ) override;

		bool ready ( ) override;

		bool invoke ( const wchar_t* name, const idc::value* args, int32_t count, idc::value& result, base::writer& reason ) override;

		bool read_file ( const wchar_t* path, const wchar_t* from, base::list < wchar_t >& source, base::writer& resolved ) override;

		idc::value from_script ( script::value item, int32_t depth );

		void flush ( );

	};

}
