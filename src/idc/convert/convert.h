#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "idc/values/values.h"

namespace idc {

	int64_t to_long ( const value& item );

	base::extended to_real ( const value& item );

	int64_t parse_long ( const wchar_t* chars, int32_t length, int32_t radix );

	base::extended parse_real ( const wchar_t* chars, int32_t length );

	bool truthy ( const value& item );

	void append ( base::list < wchar_t >& out, const wchar_t* chars, int32_t length = -1 );

	void append_unsigned ( base::list < wchar_t >& out, uint64_t number, int32_t radix, bool upper );

	void append_signed ( base::list < wchar_t >& out, int64_t number );

	void append_real ( base::list < wchar_t >& out, const base::extended& number, int32_t count = 23 );

	void append_text_of ( base::list < wchar_t >& out, const value& item );

	void append_padded ( base::list < wchar_t >& out, const wchar_t* chars, int32_t length, int32_t width, bool left, wchar_t pad );

	value text_of ( const value& item );

	void describe ( base::list < wchar_t >& out, const value& item, int32_t indent, int32_t depth );

	wchar_t upper_char ( wchar_t c );

	wchar_t lower_char ( wchar_t c );

}
