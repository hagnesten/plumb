#pragma once

#include "decompiler/java/model/model.h"
#include "decompiler/java/sink/sink.h"

namespace decompiler::java {

	void print_declaration ( const method_state& state, text_sink& sink, int32_t variable );

	void print_step_text ( const method_state& state, text_sink& sink, const step& item, int32_t declare );

	void print_condition ( const method_state& state, text_sink& sink, int32_t condition );

	void print_label_name ( text_sink& sink, int32_t label );

	void print_block_label ( text_sink& sink, int32_t block );

	void print_if ( const method_state& state, text_sink& sink, const statement& item );

	void print_switch ( const method_state& state, text_sink& sink, const statement& item );

	void print_try ( const method_state& state, text_sink& sink, const statement& item );

	void print_loop ( const method_state& state, text_sink& sink, const statement& item );

	void print_statement ( const method_state& state, text_sink& sink, int32_t index );

	void print_list ( const method_state& state, text_sink& sink, int32_t list );

	void open_block ( text_sink& sink );

	void close_block ( text_sink& sink, uint64_t address );

}
