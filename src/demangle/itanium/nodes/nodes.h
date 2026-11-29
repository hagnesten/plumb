#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "demangle/common/common.h"

namespace demangle::itanium {

	enum class kind : uint8_t {

		name_type,
		node_array,
		dot_suffix,
		vendor_qual,
		qual_type,
		conversion_operator,
		postfix_qualified,
		elaborated,
		transformed,
		abi_tag,
		enable_if,
		objc_proto,
		pointer,
		reference,
		pointer_to_member,
		array,
		function_type,
		noexcept_spec,
		dynamic_exception_spec,
		explicit_object,
		function_encoding,
		literal_operator,
		special_name,
		ctor_vtable,
		nested_name,
		member_like_friend,
		module_name,
		module_entity,
		local_name,
		qualified_name,
		vector_type,
		pixel_vector,
		binary_fp,
		bit_int,
		synthetic_param,
		type_param_decl,
		constrained_param_decl,
		non_type_param_decl,
		template_param_decl,
		param_pack_decl,
		parameter_pack,
		argument_pack,
		pack_expansion,
		template_args,
		forward_reference,
		name_with_args,
		global_qualified,
		expanded_special,
		special_substitution,
		ctor_dtor,
		dtor_name,
		unnamed_type,
		closure_type,
		structured_binding,
		binary_expr,
		subscript_expr,
		postfix_expr,
		conditional_expr,
		member_expr,
		subobject_expr,
		enclosing_expr,
		cast_expr,
		sizeof_pack_expr,
		call_expr,
		new_expr,
		delete_expr,
		prefix_expr,
		function_param,
		conversion_expr,
		member_conversion_expr,
		init_list,
		braced_expr,
		braced_range_expr,
		fold_expr,
		throw_expr,
		bool_expr,
		string_literal,
		lambda_expr,
		enum_literal,
		integer_literal,
		float_literal,
		qualified_arg,
		requires_expr,
		expr_requirement,
		type_requirement,
		nested_requirement

	};

	enum class cache : uint8_t {

		yes,
		no,
		unknown

	};

	enum class precedence : uint8_t {

		primary,
		postfix,
		unary,
		cast,
		pointer_member,
		multiplicative,
		additive,
		shift,
		spaceship,
		relational,
		equality,
		bit_and,
		bit_xor,
		bit_or,
		logical_and,
		logical_or,
		conditional,
		assign,
		comma,
		fallback

	};

	enum special_kind : uint8_t {

		SPECIAL_ALLOCATOR,
		SPECIAL_BASIC_STRING,
		SPECIAL_STRING,
		SPECIAL_ISTREAM,
		SPECIAL_OSTREAM,
		SPECIAL_IOSTREAM

	};

	enum qualifier : uint8_t {

		QUAL_NONE = 0,
		QUAL_CONST = 1,
		QUAL_VOLATILE = 2,
		QUAL_RESTRICT = 4

	};

	enum reference_qualifier : uint8_t {

		REF_NONE,
		REF_LVALUE,
		REF_RVALUE

	};

	enum node_flag : uint8_t {

		FLAG_A = 1,
		FLAG_B = 2

	};

	struct node {

		kind type = kind::name_type;
		precedence order = precedence::primary;
		cache rhs = cache::no;
		cache array = cache::no;
		cache function = cache::no;
		uint8_t flags = 0;
		uint8_t quals = 0;
		uint8_t extra = 0;
		bool printing = false;
		int32_t a = -1;
		int32_t b = -1;
		int32_t c = -1;
		int32_t d = -1;
		int32_t list = 0;
		int32_t count = 0;
		int32_t list2 = 0;
		int32_t count2 = 0;
		int32_t number = 0;
		slice text;
		slice text2;

	};

	struct tree {

		base::list < node > nodes;
		base::list < int32_t > arrays;

	};

}
