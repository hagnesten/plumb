#pragma once

#include "decompiler/managed/model/model.h"
#include "decompiler/output/output.h"

namespace decompiler::managed {

	struct text_sink {

		result* out = nullptr;
		int32_t indent = 0;
		bool open = false;
		uint64_t address = 0;
		int32_t checked_depth = 0;
		line current;

	};

	void sink_begin ( text_sink& sink, uint64_t address );

	void sink_put ( text_sink& sink, const wchar_t* text, syntax kind = syntax::PLAIN, uint64_t target = 0 );

	void sink_end ( text_sink& sink );

	void sink_line ( text_sink& sink, const wchar_t* text, syntax kind, uint64_t address );

	void sink_blank ( text_sink& sink, uint64_t address );

	void put_integer ( base::writer& out, int64_t value );

	int32_t precedence ( const method_state& state, int32_t node );

	int32_t op_precedence ( op_kind op );

	const wchar_t* op_text ( op_kind op );

	void print_node ( const method_state& state, text_sink& sink, int32_t node, int32_t parent );

	void print_number ( const method_state& state, text_sink& sink, const il_node& item );

	void print_char ( text_sink& sink, int64_t value );

	void print_variable ( const method_state& state, text_sink& sink, const il_node& item );

	void print_type ( const method_state& state, text_sink& sink, const sig_type& type );

	void print_token_type ( const method_state& state, text_sink& sink, uint32_t token );

	void print_receiver ( const method_state& state, text_sink& sink, int32_t receiver, uint32_t owner );

	void print_arguments ( const method_state& state, text_sink& sink, const il_node& item, int32_t first, int32_t count );

	void print_call ( const method_state& state, text_sink& sink, int32_t node, int32_t parent );

	void print_new ( const method_state& state, text_sink& sink, int32_t node );

	void print_initializer ( const method_state& state, text_sink& sink, int32_t first );

	void print_member_name ( const method_state& state, text_sink& sink, const il_node& item, syntax kind );

	void print_generic_args ( const method_state& state, text_sink& sink, const member_ref& member );

	void print_function ( const method_state& state, text_sink& sink, const il_node& item, int32_t owner );

	bool is_null_test ( const method_state& state, int32_t condition, int32_t value );

	void local_label ( const method_state& state, int64_t index, base::writer& out );

	void param_label ( const method_state& state, int64_t index, base::writer& out );

	void renamed_label ( const method_state& state, base::writer& out );

	void captured_label ( const method_state& state, int32_t index, base::writer& out );

	bool overflow_operator ( const il_node& item );

	void print_checked ( const method_state& state, text_sink& sink, int32_t node, bool checked );

	bool cache_field ( const method_state& state, const il_node& item );

	bool lambda_function ( const method_state& state, const il_node& function );

	bool print_lambda ( const method_state& state, text_sink& sink, int32_t function, int32_t owner );

	void print_string_label ( const method_state& state, text_sink& sink, uint32_t token );

}
