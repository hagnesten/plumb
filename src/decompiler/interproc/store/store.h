#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "decompiler/output/output.h"

namespace decompiler {

	struct derived_store {

		base::list < uint64_t > functions;
		base::list < int32_t > offsets;
		base::list < wchar_t > chars;
		base::list < int32_t > slots;
		int32_t used = 0;

		const wchar_t* find ( uint64_t function ) const;

		bool record ( uint64_t function, const result& code );

		bool record_text ( uint64_t function, const wchar_t* prototype );

		void clear ( );

		int32_t count ( ) const;

	private:

		int32_t slot_of ( uint64_t function ) const;

		void grow ( );

	};

	bool header_prototype ( const result& code, base::list < wchar_t >& out );

}
