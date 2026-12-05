#pragma once

#include "demangle/swift/nodes/nodes.h"

namespace demangle::swift {

	class parser {

	public:

		parser ( const char* text, int32_t length );

		bool run ( );

		const char* text_of ( int32_t index ) const;

		int32_t root = -1;
		base::list < node > nodes;
		base::list < char > chars;

		static constexpr int32_t node_limit = 1 << 14;

	private:

		const char* text = nullptr;
		int32_t length = 0;
		int32_t at = 0;
		bool failed = false;
		base::list < int32_t > stack;
		base::list < int32_t > substitutions;
		int32_t word_at [ 26 ] = { };
		int32_t word_length [ 26 ] = { };
		int32_t words = 0;

		char peek ( ) const;
		char next ( );
		bool eat ( char value );

		int32_t make ( kind type );
		int32_t make_text ( kind type, const char* value, int32_t count );
		int32_t make_type ( int32_t child );
		void add ( int32_t parent, int32_t child );
		kind type_of ( int32_t index ) const;
		int32_t kid ( int32_t index, int32_t which ) const;

		void push ( int32_t index );
		int32_t pop ( );
		int32_t pop_kind ( kind wanted );
		int32_t top_kind ( ) const;

		static bool is_context ( kind value );
		static bool is_decl_name ( kind value );

		int32_t pop_module ( );
		int32_t pop_context ( );
		int32_t pop_decl_name ( );
		int32_t pop_entity ( );
		int32_t pop_protocol ( );
		int32_t pop_type_child ( );
		int32_t pop_params ( kind which );
		int32_t pop_function_type ( kind which );
		int32_t pop_labels ( int32_t type );
		int32_t pop_conformance ( );

		int64_t natural ( );
		bool index ( uint64_t& value );

		int32_t identifier ( );
		int32_t operator_identifier ( );
		int32_t local_name ( );
		int32_t any_generic ( kind which );
		int32_t standard ( );
		int32_t multi_substitution ( );
		int32_t bound_generic ( );
		int32_t tuple ( );
		int32_t plain_function ( );
		int32_t entity ( kind which );
		int32_t accessor ( int32_t child );
		int32_t subscript ( );
		int32_t function_entity ( );
		int32_t extension ( );
		int32_t metadata ( );
		int32_t witness ( );
		int32_t thunk ( );
		int32_t special ( );
		int32_t builtin_type ( );
		int32_t generic_param ( uint64_t depth, uint64_t position );
		int32_t generic_param_index ( );
		int32_t generic_signature ( bool counted );
		int32_t requirement ( );
		int32_t protocol_list ( );
		int32_t annotation ( );
		int32_t prefixed ( const char* label, int32_t child );
		int32_t step ( );

	};

}