#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "demangle/common/common.h"
#include "demangle/itanium/nodes/nodes.h"

namespace demangle::itanium {

	enum operator_kind : uint8_t {

		OP_PREFIX,
		OP_POSTFIX,
		OP_BINARY,
		OP_ARRAY,
		OP_MEMBER,
		OP_NEW,
		OP_DELETE,
		OP_CALL,
		OP_CAST,
		OP_CONDITIONAL,
		OP_NAME_ONLY,
		OP_NAMED_CAST,
		OP_OF_ID

	};

	struct operator_info {

		char code [ 3 ];
		operator_kind type;
		bool flag;
		precedence order;
		const char* name;

	};

	struct name_state {

		bool conversion = false;
		bool ends_with_args = false;
		bool explicit_object = false;
		uint8_t quals = 0;
		uint8_t reference = REF_NONE;
		int32_t forward_begin = 0;

	};

	struct saved_params {

		base::list < int32_t > params;
		base::list < int32_t > outer;

	};

	class parser {

	public:

		parser ( tree& target, const char* text, int32_t length );

		int32_t parse ( );

		static constexpr int32_t depth_limit = 160;

		static constexpr int32_t node_limit = 1 << 20;

	private:

		char look ( int32_t ahead = 0 ) const;

		bool consume ( char value );

		bool consume ( const char* text );

		int32_t left ( ) const;

		bool digit ( ) const;

		int32_t make ( kind type );

		int32_t make_name ( const char* text );

		int32_t make_name ( slice text );

		int32_t make_pair ( kind type, int32_t a, int32_t b );

		int32_t pop_array ( int32_t begin, int32_t& count );

		node& at ( int32_t id );

		slice parse_number ( bool negative = false );

		bool parse_positive ( int32_t& out );

		bool parse_seq_id ( int32_t& out );

		slice parse_bare_source_name ( );

		void skip_discriminator ( );

		bool parse_call_offset ( );

		const operator_info* parse_operator_encoding ( );

		uint8_t parse_cv ( );

		int32_t parse_encoding ( );

		int32_t parse_encoding_body ( );

		bool end_of_encoding ( ) const;

		int32_t make_special ( const char* text, int32_t child );

		int32_t parse_special_name ( );

		int32_t parse_name ( name_state* state );

		int32_t parse_name_body ( name_state* state );

		int32_t parse_local_name ( name_state* state );

		int32_t parse_closure ( int32_t list );

		int32_t parse_unscoped_name ( name_state* state, bool* substitution );

		int32_t parse_unqualified_name ( name_state* state, int32_t scope, int32_t module );

		bool parse_module_name ( int32_t& module );

		int32_t parse_abi_tags ( int32_t base );

		int32_t parse_source_name ( );

		int32_t parse_unnamed_type_name ( name_state* state );

		int32_t parse_ctor_dtor_name ( int32_t& scope, name_state* state );

		int32_t parse_operator_name ( name_state* state );

		int32_t parse_nested_name ( name_state* state );

		int32_t parse_substitution ( );

		int32_t parse_type ( );

		int32_t parse_type_body ( );

		int32_t parse_builtin_d ( bool& done );

		int32_t parse_qualified_type ( );

		int32_t parse_qualified_body ( );

		int32_t parse_function_type ( );

		int32_t parse_array_type ( );

		int32_t parse_member_pointer_type ( );

		int32_t parse_class_enum_type ( );

		int32_t parse_vector_type ( );

		int32_t parse_decltype ( );

		int32_t parse_template_param ( );

		bool is_template_param_decl ( ) const;

		int32_t invent_param ( uint8_t type, int32_t list );

		int32_t parse_template_param_decl ( int32_t list );

		int32_t parse_param_decl_body ( int32_t list );

		int32_t parse_template_args ( bool tag );

		int32_t make_pack ( int32_t list, int32_t count );

		int32_t parse_template_arg ( );

		int32_t parse_template_arg_body ( );

		int32_t parse_constraint ( );

		int32_t parse_expr ( );

		int32_t parse_expr_body ( );

		int32_t make_unary ( kind type, const char* text, int32_t child, precedence order );

		int32_t parse_expr_list ( char end, int32_t& count );

		int32_t parse_operator_expr ( const operator_info* op, bool global );

		int32_t parse_expr_primary ( );

		int32_t parse_integer_literal ( const char* type );

		int32_t parse_float_literal ( uint8_t width );

		int32_t parse_function_param ( );

		int32_t parse_fold_expr ( );

		int32_t parse_braced_expr ( );

		int32_t parse_braced_body ( );

		int32_t parse_requires_expr ( );

		int32_t parse_unresolved_name ( bool global );

		int32_t parse_unresolved_type ( );

		int32_t parse_simple_id ( );

		int32_t parse_base_unresolved_name ( );

		int32_t parse_destructor_name ( );

		bool resolve_forward ( name_state& state );

		void save_params ( saved_params& into );

		void restore_params ( saved_params& from );

		int32_t list_size ( int32_t entry ) const;

		int32_t list_item ( int32_t entry, int32_t index ) const;

		void list_push ( int32_t entry, int32_t value );

		int32_t new_scoped ( );

		tree& out;
		const char* first;
		const char* last;
		base::list < int32_t > names;
		base::list < int32_t > subs;
		base::list < int32_t > params;
		base::list < int32_t > outer;
		base::list < int32_t > forwards;
		base::list < base::list < int32_t > > scoped;
		bool try_args = true;
		bool permit_forward = false;
		bool incomplete = false;
		bool exhausted = false;
		int32_t lambda_level = 0x7FFFFFFF;
		int32_t synthetic [ 3 ] = { 0, 0, 0 };
		int32_t depth = 0;

	};

	extern const operator_info operators [ ];

	extern const int32_t operator_count;

	const char* symbol_of ( const operator_info* op );

	bool is_digit ( char c );

}
