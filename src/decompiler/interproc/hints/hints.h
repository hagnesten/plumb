#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "decompiler/output/output.h"

namespace decompiler {

	struct param_hint {

		uint64_t function = 0;
		int32_t index = 0;
		bool conflict = false;
		wchar_t type [ 64 ] = { };

	};

	struct hint_store {

		base::list < param_hint > items;

		const wchar_t* find ( uint64_t function, int32_t index ) const;

		bool add ( uint64_t function, int32_t index, const wchar_t* type );

		int32_t absorb ( const result& code );

		void clear ( );

	};

	bool hint_worthy ( const wchar_t* type );

	int32_t param_key_index ( const wchar_t* key );

}
