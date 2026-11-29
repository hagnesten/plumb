#pragma once

#include "decompiler/managed/printer/printer.h"

namespace decompiler::managed {

	enum class type_shape : uint8_t {

		CLASS,
		STRUCT,
		INTERFACE_TYPE,
		ENUM,
		DELEGATE,

	};

	type_shape shape_of_type ( const loader::clr::model& source, int32_t type );

	bool interface_owner ( const loader::clr::model& source, int32_t type );

	void access_text ( uint32_t flags, base::writer& out );

	void method_modifiers ( const loader::clr::model& source, int32_t method, base::writer& out );

	void field_modifiers ( uint32_t flags, base::writer& out );

	void type_modifiers ( const loader::clr::model& source, int32_t type, base::writer& out );

	void declared_generics ( const loader::clr::model& source, uint32_t owner, int32_t skip, base::writer& out );

	int32_t inherited_generics ( const loader::clr::model& source, int32_t type );

	void print_type_name ( const method_state& state, text_sink& sink, int32_t type );

	void print_params ( const method_state& state, text_sink& sink, int32_t method );

	void print_method_header ( const method_state& state, text_sink& sink, int32_t method, const method_state* body );

	void print_type_header ( const method_state& state, text_sink& sink, int32_t type );

	int32_t open_context ( const method_state& state, text_sink& sink, int32_t type, bool self, uint64_t address );

	void close_context ( text_sink& sink, int32_t count, uint64_t address );

	void put_keyword_list ( text_sink& sink, const wchar_t* words );

}
