#pragma once

#include "decompiler/managed/printer/printer.h"
#include "decompiler/managed/known_enums/known_enums.h"

namespace decompiler::managed {

	struct attribute_reader {

		const uint8_t* at = nullptr;
		const uint8_t* end = nullptr;
		bool ok = true;

	};

	struct attribute_tag {

		uint8_t tag = 0;
		uint8_t element = 0;
		const uint8_t* type_name = nullptr;
		uint32_t type_length = 0;

	};

	struct hidden_attribute {

		const char* space;
		const char* name;

	};

	extern const hidden_attribute hidden_attributes [ 19 ];

	uint32_t attribute_type ( const loader::clr::model& source, uint32_t constructor );

	bool hidden_attribute_type ( const loader::clr::model& source, uint32_t type );

	uint32_t encode_parent ( uint32_t parent );

	void collect_attributes ( const loader::clr::model& source, uint32_t parent, base::list < uint32_t >& out );

	bool has_attribute ( const loader::clr::model& source, uint32_t parent, const char* space, const char* name );

	int32_t attribute_argument_type ( const loader::clr::model& source, uint32_t parent, const char* space, const char* name );

	uint32_t read_u8 ( attribute_reader& reader );

	uint32_t read_u16 ( attribute_reader& reader );

	uint32_t read_u32 ( attribute_reader& reader );

	uint64_t read_u64 ( attribute_reader& reader );

	bool read_text ( attribute_reader& reader, const uint8_t*& text, uint32_t& length, bool& empty );

	void put_quoted ( base::writer& out, const uint8_t* text, uint32_t length );

	void put_type_name ( base::writer& out, const uint8_t* text, uint32_t length );

	int32_t type_named ( const loader::clr::model& source, const uint8_t* text, uint32_t length, const loader::clr::model*& owner );

	int32_t type_named_in ( const loader::clr::model& source, const uint8_t* text, uint32_t length );

	void enum_value_text ( const loader::clr::model& owner, int32_t type, int64_t value, base::writer& out );

	uint8_t enum_width ( const loader::clr::model& owner, int32_t type );

	bool read_tag ( attribute_reader& reader, attribute_tag& out );

	bool print_scalar ( base::writer& out, attribute_reader& reader, uint8_t element );

	bool print_enum_value ( const loader::clr::model* owner, int32_t type, const known_enum* known, base::writer& out, attribute_reader& reader );

	bool print_tagged ( const method_state& state, base::writer& out, attribute_reader& reader, const attribute_tag& tag, int32_t depth );

	bool print_element ( const method_state& state, base::writer& out, attribute_reader& reader, const uint8_t*& sig, const uint8_t* sig_end, int32_t depth );

	void attribute_name ( const loader::clr::model& source, uint32_t type, base::writer& out );

	bool attribute_text ( const method_state& state, uint32_t row, base::writer& name, base::writer& args );

	void print_attributes ( const method_state& state, text_sink& sink, uint32_t parent, uint64_t address );

	void inline_attributes ( const method_state& state, text_sink& sink, uint32_t parent );

	void print_pseudo ( const method_state& state, text_sink& sink, uint32_t parent, uint64_t address );

	void print_constraints ( const method_state& state, text_sink& sink, uint32_t owner );

	uint32_t param_row ( const loader::clr::model& source, int32_t method, int32_t sequence );

}