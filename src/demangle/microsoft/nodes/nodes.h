#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "demangle/common/common.h"

namespace demangle::microsoft {

	enum class kind : uint8_t {

		named_identifier,
		vcall_thunk_identifier,
		dynamic_structor_identifier,
		intrinsic_identifier,
		literal_operator_identifier,
		static_guard_identifier,
		conversion_identifier,
		structor_identifier,
		base_class_descriptor,
		qualified_name,
		parameter_reference,
		integer_literal,
		primitive_type,
		function_signature,
		thunk_signature,
		pointer_type,
		tag_type,
		array_type,
		custom_type,
		node_array,
		special_table_symbol,
		static_guard_variable,
		string_literal_symbol,
		variable_symbol,
		function_symbol,
		md5_symbol

	};

	enum qualifier : uint8_t {

		QUAL_NONE = 0,
		QUAL_CONST = 1,
		QUAL_VOLATILE = 2,
		QUAL_FAR = 4,
		QUAL_HUGE = 8,
		QUAL_UNALIGNED = 16,
		QUAL_RESTRICT = 32,
		QUAL_POINTER64 = 64

	};

	enum function_class : uint16_t {

		FC_NONE = 0,
		FC_PUBLIC = 1 << 0,
		FC_PROTECTED = 1 << 1,
		FC_PRIVATE = 1 << 2,
		FC_GLOBAL = 1 << 3,
		FC_STATIC = 1 << 4,
		FC_VIRTUAL = 1 << 5,
		FC_FAR = 1 << 6,
		FC_EXTERN_C = 1 << 7,
		FC_NO_PARAMETERS = 1 << 8,
		FC_VIRTUAL_ADJUST = 1 << 9,
		FC_VIRTUAL_ADJUST_EX = 1 << 10,
		FC_STATIC_ADJUST = 1 << 11

	};

	enum calling_convention : uint8_t {

		CC_NONE,
		CC_CDECL,
		CC_PASCAL,
		CC_THISCALL,
		CC_STDCALL,
		CC_FASTCALL,
		CC_CLRCALL,
		CC_EABI,
		CC_VECTORCALL,
		CC_SWIFT,
		CC_SWIFT_ASYNC

	};

	enum storage_class : uint8_t {

		SC_NONE,
		SC_PRIVATE_STATIC,
		SC_PROTECTED_STATIC,
		SC_PUBLIC_STATIC,
		SC_GLOBAL,
		SC_FUNCTION_LOCAL

	};

	enum affinity : uint8_t {

		AFFINITY_NONE,
		AFFINITY_POINTER,
		AFFINITY_REFERENCE,
		AFFINITY_RVALUE

	};

	enum tag_kind : uint8_t {

		TAG_CLASS,
		TAG_STRUCT,
		TAG_UNION,
		TAG_ENUM

	};

	enum char_kind : uint8_t {

		CHAR_NARROW,
		CHAR_WIDE,
		CHAR_16,
		CHAR_32

	};

	enum reference_qualifier : uint8_t {

		REF_NONE,
		REF_LVALUE,
		REF_RVALUE

	};

	enum output_flag : uint8_t {

		OUT_DEFAULT = 0,
		OUT_NO_CALLING_CONVENTION = 1

	};

	struct node {

		kind type = kind::named_identifier;
		uint8_t quals = 0;
		uint8_t sub = 0;
		uint8_t call = CC_NONE;
		uint8_t reference = REF_NONE;
		bool flag = false;
		bool variadic = false;
		uint16_t function = FC_GLOBAL;
		int32_t params = -1;
		int32_t a = -1;
		int32_t b = -1;
		int32_t c = -1;
		int32_t list = 0;
		int32_t count = 0;
		int64_t numbers [ 4 ] = { 0, 0, 0, 0 };
		slice name;

	};

	struct tree {

		base::list < node > nodes;
		base::list < int32_t > arrays;
		base::list < base::list < char > > strings;

	};

}
