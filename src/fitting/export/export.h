#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"
#include "fitting/model/model.h"

namespace fitting {

	struct field_out {

		int32_t offset = 0;
		int32_t size = 0;
		base::text name;
		base::text type;

	};

	struct vtable_names {

		void* context = nullptr;
		bool ( *name_of ) ( void* context, int32_t owner, int32_t node, int32_t entry, wchar_t* out, int32_t room ) = nullptr;

	};

	void put_line ( base::list < wchar_t >& out, const wchar_t* text );

	void class_order ( const model& m, base::list < int32_t >& order );

	void header_text ( const model& m, int32_t pointer_size, const vtable_names& names, base::list < wchar_t >& out );

	void decompiler_fields ( const model& m, int32_t index, int32_t pointer_size, base::list < field_out >& out );

}
