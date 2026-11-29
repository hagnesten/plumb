#pragma once

#include "ui/core/app/app.h"

namespace ui {

	void interop_put ( base::list < wchar_t >& out, const wchar_t* text );

	void interop_put_quoted ( base::list < wchar_t >& out, const wchar_t* text );

	void interop_put_offset ( base::list < wchar_t >& out, uint64_t value );

	bool interop_hex_token ( const wchar_t* text, int32_t length, uint64_t& out );

}
