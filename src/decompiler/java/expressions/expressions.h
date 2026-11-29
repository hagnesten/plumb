#pragma once

#include "decompiler/java/model/model.h"
#include "decompiler/java/sink/sink.h"

namespace decompiler::java {

	void print_type ( const method_state& state, text_sink& sink, const java_type& type );

	void print_class_name ( const method_state& state, text_sink& sink, int32_t name );

	void print_variable ( const method_state& state, text_sink& sink, int32_t variable );

	void print_string_literal ( text_sink& sink, const wchar_t* text );

	void print_char_literal ( text_sink& sink, int64_t value );

	void print_real ( text_sink& sink, double value, bool single );

	int32_t node_precedence ( const method_state& state, int32_t tree );

	const wchar_t* binary_text ( op_kind op );

	const wchar_t* compound_text ( op_kind op );

	void print_node ( const method_state& state, text_sink& sink, int32_t tree, int32_t parent );

	void print_value ( const method_state& state, text_sink& sink, int32_t tree, int32_t parent );

	void print_arguments ( const method_state& state, text_sink& sink, const node& item );

	void print_call ( const method_state& state, text_sink& sink, const node& item );

	void print_lambda ( const method_state& state, text_sink& sink, const node& item );

	bool owner_is_self ( const method_state& state, int32_t owner );

}
