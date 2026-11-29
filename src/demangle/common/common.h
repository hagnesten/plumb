#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace demangle {

	class output {

	public:

		output ( ) = default;

		void add ( const char* text );

		void add ( const char* text, int32_t length );

		void add ( char value );

		void number ( uint64_t value );

		char back ( ) const;

		int32_t position ( ) const;

		void rewind ( int32_t to );

		void clear ( );

		bool full ( ) const;

		const char* data ( ) const;

		bool copy ( wchar_t* out, int32_t room ) const;

		static constexpr int32_t limit = 1 << 18;

	private:

		base::list < char > chars;
		bool overflow = false;

	};

	struct slice {

		const char* text = nullptr;
		int32_t length = 0;

	};

	bool same ( slice value, const char* text );

	bool begins ( slice value, const char* text );

	int32_t length_of ( const char* text );

}
