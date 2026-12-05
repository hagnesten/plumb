#pragma once

#include "demangle/swift/parser/parser.h"
#include "demangle/common/common.h"

namespace demangle::swift {

	class printer {

	public:

		printer ( const parser& source, bool brief );

		void run ( );

		output out;

	private:

		const parser& tree;
		bool brief = false;
		int32_t depth = 0;

		kind type_of ( int32_t index ) const;
		int32_t kid ( int32_t index, int32_t which ) const;
		int32_t count ( int32_t index ) const;
		int32_t find ( int32_t index, kind wanted ) const;
		bool named ( int32_t index, const char* module, const char* name ) const;

		void text ( int32_t index );
		void param_name ( uint64_t depth, uint64_t position );
		void signature ( int32_t index );
		void parameters ( int32_t function, int32_t labels );
		void function_signature ( int32_t type, int32_t labels, bool result );
		void type ( int32_t index );
		void type_body ( int32_t index );
		void context ( int32_t index );
		void entity ( int32_t index, bool top );
		void entity_body ( int32_t index, bool top );

	};

}