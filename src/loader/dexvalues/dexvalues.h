#pragma once

#include "loader/dex/dex.h"

namespace loader {

	constexpr uint8_t dex_value_byte = 0x00;
	constexpr uint8_t dex_value_short = 0x02;
	constexpr uint8_t dex_value_char = 0x03;
	constexpr uint8_t dex_value_int = 0x04;
	constexpr uint8_t dex_value_long = 0x06;
	constexpr uint8_t dex_value_float = 0x10;
	constexpr uint8_t dex_value_double = 0x11;
	constexpr uint8_t dex_value_method_type = 0x15;
	constexpr uint8_t dex_value_method_handle = 0x16;
	constexpr uint8_t dex_value_string = 0x17;
	constexpr uint8_t dex_value_type = 0x18;
	constexpr uint8_t dex_value_field = 0x19;
	constexpr uint8_t dex_value_method = 0x1A;
	constexpr uint8_t dex_value_enum = 0x1B;
	constexpr uint8_t dex_value_array = 0x1C;
	constexpr uint8_t dex_value_annotation = 0x1D;
	constexpr uint8_t dex_value_null = 0x1E;
	constexpr uint8_t dex_value_boolean = 0x1F;
	constexpr uint32_t dex_no_index = 0xFFFFFFFFu;

	struct dex_value {

		uint64_t start = 0;
		uint64_t body = 0;
		uint64_t bits = 0;
		uint32_t index = 0;
		uint32_t count = 0;
		uint8_t type = dex_value_null;
		uint8_t arg = 0;

	};

	struct dex_annotation {

		uint64_t offset = 0;
		uint64_t body = 0;
		uint32_t type = 0;
		uint32_t count = 0;
		uint8_t visibility = 0;

	};

	struct dex_member_set {

		uint32_t index = 0;
		uint32_t offset = 0;

	};

	struct dex_directory {

		uint32_t class_set = 0;
		base::list < dex_member_set > fields;
		base::list < dex_member_set > methods;
		base::list < dex_member_set > parameters;

	};

	struct dex_class_def {

		uint32_t type = 0;
		uint32_t access = 0;
		uint32_t super = dex_no_index;
		uint32_t interfaces = 0;
		uint32_t source = dex_no_index;
		uint32_t annotations = 0;
		uint32_t data = 0;
		uint32_t statics = 0;

	};

	struct dex_member_def {

		uint32_t index = 0;
		uint32_t access = 0;
		uint32_t code = 0;
		uint8_t group = 0;

	};

	bool dex_value_read ( const dex_part& part, dex_cursor& r, dex_value& out, int32_t depth );

	int64_t dex_value_integer ( const dex_value& value );

	bool dex_value_array_next ( const dex_part& part, dex_cursor& r, dex_value& out );

	void dex_value_text ( const dex_part& part, const dex_value& value, base::writer& out, int32_t depth );

	void dex_char_text ( base::writer& out, uint16_t value );

	bool dex_annotation_body ( const dex_part& part, dex_cursor& r, dex_annotation& out );

	bool dex_annotation_read ( const dex_part& part, uint32_t offset, dex_annotation& out );

	bool dex_element_next ( const dex_part& part, dex_cursor& r, uint32_t& name, dex_value& value );

	bool dex_element_find ( const dex_part& part, const dex_annotation& item, const wchar_t* name, dex_value& value );

	void dex_annotation_text ( const dex_part& part, const dex_annotation& item, base::writer& out, int32_t depth );

	void dex_annotation_set ( const dex_part& part, uint32_t offset, base::list < dex_annotation >& out );

	void dex_annotation_refs ( const dex_part& part, uint32_t offset, base::list < uint32_t >& sets );

	bool dex_directory_read ( const dex_part& part, uint32_t def, dex_directory& out );

	bool dex_class_read ( const dex_part& part, uint32_t def, dex_class_def& out );

	void dex_class_members ( const dex_part& part, uint32_t def, base::list < dex_member_def >& out );

	void dex_type_list ( const dex_part& part, uint32_t offset, base::list < uint32_t >& out );

	bool dex_static_value ( const dex_part& part, uint32_t def, uint32_t ordinal, dex_value& out );

	void dex_default_text ( const dex_part& part, uint32_t field, base::writer& out );

	bool dex_string_is ( const dex_part& part, uint32_t index, const wchar_t* text );

	bool dex_type_is ( const dex_part& part, uint32_t index, const wchar_t* text );

	const wchar_t* dex_visibility_name ( uint8_t visibility );

	void dex_access_text ( uint32_t flags, uint32_t what, base::writer& out );

	bool dex_system_text ( const dex_part& part, const dex_annotation& item, base::writer& out );

	void dex_join_strings ( const dex_part& part, const dex_value& array, base::writer& out );

	void dex_list_values ( const dex_part& part, const dex_value& array, base::writer& out, const wchar_t* gap );

	extern const wchar_t* const dex_access_words [ 18 ];

	extern const uint32_t dex_access_masks [ 18 ];

	extern const uint8_t dex_access_scopes [ 18 ];

}
