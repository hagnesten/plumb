#pragma once

#include "decompiler/java/model/model.h"

namespace decompiler::java {

	struct method_shape {

		java_type result;
		base::list < java_type > params;
		int32_t type_params = -1;
		bool ok = false;

	};

	java_type primitive_type ( wchar_t code );

	java_type parse_type ( method_state& state, const wchar_t*& at, const wchar_t* end );

	bool parse_method ( method_state& state, const wchar_t* text, method_shape& out );

	java_type signature_type ( method_state& state, const wchar_t*& at, const wchar_t* end, base::writer& out );

	bool parse_signature ( method_state& state, const wchar_t* text, method_shape& out );

	void type_parameters ( method_state& state, const wchar_t*& at, const wchar_t* end, base::writer& out );

	void simple_name ( const wchar_t* name, base::writer& out );

	void put_simple_name ( const wchar_t* name, int32_t length, base::writer& out );

	void type_text ( const method_state& state, const java_type& type, base::writer& out );

	void erased_text ( const method_state& state, const java_type& type, base::writer& out );

	void base_name ( const method_state& state, const java_type& type, base::writer& out );

	bool is_object_class ( const method_state& state, const java_type& type );

	bool is_string ( const method_state& state, const java_type& type );

	bool is_class_named ( const method_state& state, const java_type& type, const wchar_t* name );

	java_type element_type ( const java_type& type );

	java_type array_of ( const java_type& type, int32_t dims );

	java_type merge_type ( const method_state& state, const java_type& a, const java_type& b );

	int32_t type_rank ( const java_type& type );

	bool package_of ( const wchar_t* name, base::writer& out );

}
