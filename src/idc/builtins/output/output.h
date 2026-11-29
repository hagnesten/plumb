#pragma once

#include "idc/engine/engine.h"

namespace idc {

	struct format_spec {

		bool left = false;
		bool plus = false;
		bool space = false;
		bool alternate = false;
		bool zero = false;
		int32_t width = 0;
		int32_t precision = -1;
		wchar_t conversion = 0;

	};

	void put_number ( base::list < wchar_t >& out, const format_spec& spec, const wchar_t* sign, const wchar_t* prefix, const base::list < wchar_t >& digits );

	void put_real ( base::list < wchar_t >& out, const format_spec& spec, const base::extended& number );

}
