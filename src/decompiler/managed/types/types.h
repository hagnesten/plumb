#pragma once

#include "decompiler/managed/model/model.h"
#include "base/writer/writer.h"

namespace decompiler::managed {

	struct keyword_entry {

		const char* name;
		const wchar_t* keyword;
		value_kind kind;

	};

	extern const keyword_entry keywords [ 15 ];

	uint32_t coded_type ( uint32_t value );

	bool skip_type ( const uint8_t*& at, const uint8_t* end, int32_t depth );

	sig_type read_type ( const method_state& state, const uint8_t*& at, const uint8_t* end, int32_t context );

	value_kind resolve_kind ( const method_state& state, const uint8_t* at, const uint8_t* end, int32_t context, int32_t depth );

	value_kind named_kind ( const loader::clr::model& source, uint32_t token, bool value_type );

	sig_type token_type ( const method_state& state, uint32_t token, int32_t context );

	sig_type element_type ( const method_state& state, const sig_type& array );

	sig_type pointed_type ( const method_state& state, const sig_type& pointer );

	bool read_shape ( const method_state& state, uint32_t blob, int32_t context, method_shape& out );

	bool read_shape_at ( const method_state& state, const uint8_t* at, const uint8_t* end, int32_t context, method_shape& out );

	bool field_type ( const method_state& state, uint32_t blob, int32_t context, sig_type& out );

	void instance_text ( const method_state& state, uint32_t token, const uint8_t* const* args, const uint8_t* end, int32_t count, int32_t context, base::writer& out, int32_t depth );

	void type_text ( const method_state& state, const sig_type& type, base::writer& out );

	void sig_text ( const method_state& state, const uint8_t*& at, const uint8_t* end, int32_t context, base::writer& out, int32_t depth );

	void token_text ( const method_state& state, uint32_t token, int32_t context, base::writer& out, bool generic_params );

	void plain_name ( const loader::clr::model& source, uint32_t token, base::writer& out );

	void put_trimmed ( base::writer& out, const char* name );

	const char* type_space ( const loader::clr::model& source, uint32_t token );

	const char* type_simple ( const loader::clr::model& source, uint32_t token );

	bool type_is ( const loader::clr::model& source, uint32_t token, const char* space, const char* name );

	const wchar_t* keyword_name ( value_kind kind );

	void generic_name ( const method_state& state, bool method, uint32_t number, base::writer& out );

	void generic_list ( const loader::clr::model& source, uint32_t owner, base::writer& out );

	int32_t generic_count ( const loader::clr::model& source, uint32_t owner );

	bool param_name ( const loader::clr::model& source, int32_t method, int32_t sequence, base::writer& out );

	uint32_t param_flags ( const loader::clr::model& source, int32_t method, int32_t sequence );

	int32_t make_context ( method_state& state, const uint8_t* type_at, const uint8_t* type_end, const uint8_t* method_at, const uint8_t* method_end, int32_t parent );

	uint32_t signature_token ( const sig_type& type );

	bool constant_integer ( const loader::clr::model& source, uint32_t parent, int64_t& value );

	bool enum_member ( const method_state& state, const sig_type& type, int64_t value, base::writer& out );

	bool same_text_utf8 ( const char* a, const char* b );

	bool starts_utf8 ( const char* text, const char* prefix );

}
