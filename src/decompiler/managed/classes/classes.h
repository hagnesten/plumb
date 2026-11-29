#pragma once

#include "decompiler/managed/printer/printer.h"

namespace decompiler::managed {

	bool constant_text ( const loader::clr::model& source, uint32_t parent, base::writer& out, syntax& kind );

	bool accessor_method ( const loader::clr::model& source, int32_t method );

	bool hidden_field ( const loader::clr::model& source, int32_t field );

	bool has_field_named ( const loader::clr::model& source, int32_t type, const char* name, const char* suffix, const char* prefix );

	void print_field ( const method_state& view, text_sink& sink, int32_t field, const method_state* values, int32_t value );

	bool generated_name ( const char* name );

	void print_enum_body ( const method_state& view, text_sink& sink, int32_t type );

	void print_property ( const method_state& view, text_sink& sink, int32_t property );

	void print_event ( const method_state& view, text_sink& sink, int32_t index );

	void print_method_member ( const method_state& view, text_sink& sink, int32_t method );

	void print_delegate ( const method_state& view, text_sink& sink, int32_t type );

	void print_whole_type ( const loader::clr::model& source, const loader::binary& file, int32_t type, text_sink& sink, int32_t depth, decompiler::namer* names );

}
