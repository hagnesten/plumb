#pragma once

#include "base/types/types.h"
#include "demangle/common/common.h"
#include "demangle/microsoft/nodes/nodes.h"

namespace demangle::microsoft {

	class printer {

	public:

		printer ( tree& source, output& target );

		bool run ( int32_t root, bool brief );

		void emit ( int32_t id, uint8_t flags );

		bool good ( ) const;

		static constexpr int32_t depth_limit = 400;

		static constexpr int64_t step_limit = 4000000;

	private:

		node& at ( int32_t id );

		bool enter ( );

		void leave ( );

		void emit_body ( int32_t id, uint8_t flags );

		void pre ( int32_t id, uint8_t flags );

		void pre_body ( int32_t id, uint8_t flags );

		void post ( int32_t id, uint8_t flags );

		void post_body ( int32_t id, uint8_t flags );

		void signature_pre ( int32_t id, uint8_t flags );

		void signature_post ( int32_t id, uint8_t flags );

		void template_parameters ( int32_t id );

		void array ( int32_t id, const char* separator );

		void qualifiers ( uint8_t quals, bool before, bool after );

		bool single_qualifier ( uint8_t quals, uint8_t mask, bool space );

		void space_if_necessary ( );

		void calling ( uint8_t convention );

		void signed_value ( int64_t value );

		tree& source;
		output& out;
		int32_t depth = 0;
		int64_t steps = 0;
		bool failed = false;

	};

	void escaped_char ( output& out, uint32_t value );

	bool is_alnum ( char c );

	void hex_escape ( output& out, uint32_t value );

}
