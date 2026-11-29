#pragma once

#include "ui/core/app/app.h"

namespace ui {

	enum class import_format : int32_t {

		MAP,
		IDC,
		GHIDRA,

	};

	struct idc_call {

		wchar_t name [ 32 ] = { };
		uint64_t address = 0;
		bool relative = false;
		wchar_t text [ 1024 ] = { };
		bool has_text = false;

	};

	void interop_put ( base::list < wchar_t >& out, const wchar_t* text );

	void interop_put_quoted ( base::list < wchar_t >& out, const wchar_t* text );

	void interop_put_offset ( base::list < wchar_t >& out, uint64_t value );

	bool interop_hex_token ( const wchar_t* text, int32_t length, uint64_t& out );

	bool interop_contains ( const wchar_t* text, const wchar_t* needle );

	import_format interop_detect ( const wchar_t* path, const wchar_t* text );

	void interop_skip_space ( const wchar_t*& at );

	bool interop_number ( const wchar_t*& at, uint64_t& value );

	bool interop_address ( const wchar_t*& at, uint64_t& value, bool& relative );

	bool interop_string ( const wchar_t*& at, wchar_t* out, int32_t room );

	bool interop_idc_call ( const wchar_t*& at, idc_call& out );

	const wchar_t* interop_attribute ( const wchar_t* tag, const wchar_t* end, const wchar_t* name, wchar_t* out, int32_t room );

	void interop_unescape_xml ( wchar_t* text );

}
