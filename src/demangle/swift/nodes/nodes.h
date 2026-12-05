#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace demangle::swift {

	enum class kind : uint8_t {

		none,
		global,
		module,
		identifier,
		operator_name,
		klass,
		structure,
		enumeration,
		protocol,
		type_alias,
		extension,
		type,
		bound_generic,
		tuple,
		tuple_element,
		element_name,
		function_type,
		empty_list,
		first_marker,
		variadic,
		label_list,
		arguments,
		result,
		throws,
		async,
		sendable,
		function,
		variable,
		subscript,
		accessor,
		constructor,
		allocator,
		destructor,
		deallocator,
		ivar_destroyer,
		ivar_initializer,
		initializer,
		default_argument,
		closure,
		implicit_closure,
		number,
		statics,
		metatype,
		protocol_list,
		inout,
		shared,
		owned,
		weak,
		unowned,
		generic_param,
		generic_signature,
		param_count,
		requirement,
		generic_type,
		builtin,
		conformance,
		prefix,
		wrapper,
		witness,
		any_object

	};

	struct node {

		kind type = kind::none;
		int32_t text = 0;
		int32_t length = 0;
		uint64_t value = 0;
		uint64_t extra = 0;
		base::list < int32_t > kids;

	};

	const char* standard_type ( char tag, kind& type );

	const char* operator_character ( char tag );

}