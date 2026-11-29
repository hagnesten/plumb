#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "base/writer/writer.h"

namespace typelib {

	struct problem {

		int32_t file = 0;
		int32_t line = 0;
		char message [ 200 ] = { };

	};

	class report {

	public:

		void add ( int32_t file, int32_t line, const char* first, const char* second = nullptr, const char* third = nullptr );

		void format ( int32_t index, base::writer& out ) const;

		const wchar_t* file_name ( int32_t file ) const;

		void clear ( );

		base::list < problem > problems;
		base::list < base::text > files;
		int32_t total = 0;
		int32_t limit = 64;

	};

}
