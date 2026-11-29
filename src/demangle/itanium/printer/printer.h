#pragma once

#include "base/types/types.h"
#include "demangle/common/common.h"
#include "demangle/itanium/nodes/nodes.h"

namespace demangle::itanium {

	class printer {

	public:

		printer ( tree& source, output& target );

		bool run ( int32_t root, bool brief );

		static constexpr int32_t depth_limit = 400;

		static constexpr int64_t step_limit = 4000000;

	private:

		node& at ( int32_t id );

		int32_t item ( int32_t list, int32_t index );

		bool enter ( );

		void leave ( );

		void brief ( int32_t id );

		void print ( int32_t id );

		void left ( int32_t id );

		void left_body ( int32_t id );

		void left_expression ( int32_t id );

		void right ( int32_t id );

		void right_body ( int32_t id );

		bool has_rhs ( int32_t id );

		bool has_array ( int32_t id );

		bool has_function ( int32_t id );

		bool slow ( int32_t id, int32_t which );

		int32_t syntax ( int32_t id );

		slice base_name ( int32_t id );

		void operand ( int32_t id, precedence order = precedence::fallback, bool strictly = false );

		void comma_list ( int32_t list, int32_t count );

		void open ( char value = '(' );

		void close ( char value = ')' );

		void qualifiers ( uint8_t quals );

		void reference_qualifier ( uint8_t reference );

		void pack_start ( int32_t count );

		void expand ( int32_t child );

		void declarator ( int32_t id );

		void signed_number ( slice value );

		void float_literal ( int32_t id );

		void collapse ( int32_t id, uint8_t& kind_out, int32_t& target );

		void reference_left ( int32_t id );

		void reference_right ( int32_t id );

		tree& source;
		output& out;
		uint32_t gt_is_gt = 1;
		uint32_t pack_index = 0xFFFFFFFFu;
		uint32_t pack_max = 0xFFFFFFFFu;
		int32_t depth = 0;
		int64_t steps = 0;
		bool failed = false;

	};

	extern const char* const special_long [ 6 ];

	extern const char* const special_short [ 6 ];

	uint64_t hex_bits ( const char* text, int32_t count );

	void hex_digits ( output& out, uint64_t bits, int32_t digits );

	void exponent ( output& out, int64_t value );

	void hex_double ( output& out, uint64_t bits );

	void hex_extended ( output& out, uint64_t high, uint64_t mantissa );

	uint64_t float_to_double ( uint32_t bits );

}
