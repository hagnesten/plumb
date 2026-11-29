#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "demangle/common/common.h"
#include "demangle/microsoft/nodes/nodes.h"

namespace demangle::microsoft {

	enum name_behavior : uint8_t {

		NAMES_NONE = 0,
		NAMES_TEMPLATE = 1,
		NAMES_SIMPLE = 2

	};

	enum qualifier_mode : uint8_t {

		MODE_DROP,
		MODE_MANGLE,
		MODE_RESULT

	};

	enum identifier_group : uint8_t {

		GROUP_BASIC,
		GROUP_UNDER,
		GROUP_DOUBLE_UNDER

	};

	struct backrefs {

		static constexpr int32_t max = 10;

		int32_t params [ max ] = { };
		int32_t param_count = 0;
		int32_t names [ max ] = { };
		int32_t name_count = 0;

	};

	class parser {

	public:

		parser ( tree& target, const char* text, int32_t length );

		int32_t parse ( );

		static constexpr int32_t depth_limit = 96;

		static constexpr int32_t node_limit = 1 << 19;

	private:

		bool empty ( ) const;

		char front ( ) const;

		int32_t left ( ) const;

		bool consume ( char value );

		bool consume ( const char* text );

		bool starts ( const char* text ) const;

		bool starts_digit ( ) const;

		void skip ( int32_t count );

		int32_t make ( kind type );

		node& at ( int32_t id );

		slice store ( const output& text );

		bool enter ( );

		void leave ( );

		int32_t pop_array ( int32_t begin );

		int32_t parse_symbol ( );

		int32_t typeinfo_name ( );

		int32_t md5_name ( );

		int32_t special_intrinsic ( bool& handled );

		int32_t string_literal ( );

		uint8_t char_literal ( );

		uint32_t wide_literal ( );

		int32_t special_table ( const char* text );

		int32_t vcall_thunk ( );

		int32_t static_guard ( bool thread );

		int32_t untyped_variable ( const char* text );

		int32_t base_class_descriptor ( );

		int32_t init_fini ( bool destructor );

		int32_t declarator ( );

		int32_t fully_qualified_symbol_name ( );

		int32_t fully_qualified_type_name ( );

		int32_t name_scope_chain ( int32_t identifier );

		int32_t name_scope_piece ( );

		int32_t backref_name ( );

		int32_t template_instantiation ( uint8_t behavior );

		int32_t unqualified_symbol_name ( uint8_t behavior );

		int32_t unqualified_type_name ( bool memorize );

		int32_t simple_name ( bool memorize );

		slice simple_string ( bool memorize );

		int32_t anonymous_namespace ( );

		bool local_scope_pattern ( ) const;

		int32_t locally_scoped_piece ( );

		int32_t identifier_code ( );

		int32_t identifier_code ( identifier_group group );

		void memorize_string ( slice text );

		void memorize_identifier ( int32_t identifier );

		bool number ( uint64_t& value, bool& negative );

		uint64_t unsigned_number ( );

		int64_t signed_number ( );

		int32_t encoded_symbol ( int32_t name );

		int32_t variable_encoding ( uint8_t storage );

		int32_t function_encoding ( );

		uint16_t function_class_code ( );

		int32_t function_type ( bool this_quals );

		uint8_t pointer_ext_qualifiers ( );

		uint8_t function_ref_qualifier ( );

		uint8_t qualifiers ( bool& member );

		uint8_t calling ( );

		bool throw_spec ( );

		int32_t function_parameters ( bool& variadic );

		int32_t template_parameters ( );

		int32_t template_parameter ( );

		int32_t parse_type ( uint8_t mode );

		int32_t parse_type_body ( uint8_t mode );

		bool is_member_pointer ( bool& failed ) const;

		void pointer_cv ( uint8_t& quals, uint8_t& affinity_out );

		int32_t pointer_type ( );

		int32_t member_pointer_type ( );

		int32_t class_type ( );

		int32_t array_type ( );

		int32_t custom_type ( );

		int32_t primitive_type ( );

		int32_t primitive ( const char* text );

		int32_t synthesize_name ( const char* text );

		int32_t synthesize_name ( int32_t identifier );

		int32_t synthesize_variable ( int32_t type, const char* text );

		int32_t last_component ( int32_t qualified ) const;

		tree& out;
		const char* first;
		const char* last;
		backrefs refs;
		base::list < int32_t > scratch;
		node spare;
		int32_t depth = 0;
		bool error = false;

	};

	extern const char* const basic_codes [ 36 ];

	extern const char* const under_codes [ 36 ];

	extern const char* const double_under_codes [ 36 ];

	bool is_digit ( char c );

	bool rebased_hex ( char c );

	uint32_t trailing_nulls ( const uint8_t* bytes, int32_t length );

	uint32_t embedded_nulls ( const uint8_t* bytes, uint32_t length );

	uint32_t char_size ( const uint8_t* bytes, uint32_t chars, uint64_t total );

}
