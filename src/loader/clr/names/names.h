#pragma once

#include "loader/clr/metadata/metadata.h"
#include "base/writer/writer.h"

namespace loader::clr {

	struct generic_scope {

		const model* type_model = nullptr;
		uint32_t type_owner = 0;
		const model* method_model = nullptr;
		uint32_t method_owner = 0;

	};

	extern const wchar_t* const primitive_names [ 0x1D ];

	generic_scope method_scope ( const model& source, int32_t method );

	generic_scope type_scope ( const model& source, int32_t type );

	generic_scope member_scope ( const model& source, uint32_t token );

	bool generic_param_name ( const model& source, uint32_t owner, uint32_t number, base::writer& out );

	extern const uint32_t coded_kinds [ 4 ];

	extern const wchar_t* const access_names [ 8 ];

	uint32_t table_of ( uint32_t token );

	uint32_t row_of ( uint32_t token );

	uint32_t encoded_token ( uint32_t value );

	int32_t field_owner ( const model& source, uint32_t row );

	void put_utf8 ( base::writer& out, const char* text );

	void type_def_name ( const model& source, uint32_t row, base::writer& out );

	void type_ref_name ( const model& source, uint32_t row, base::writer& out, bool scope );

	void type_token_name ( const model& source, uint32_t token, base::writer& out, int32_t depth, const generic_scope* scope = nullptr );

	bool type_signature ( const model& source, const uint8_t*& at, const uint8_t* end, base::writer& out, int32_t depth, const generic_scope* scope = nullptr );

	bool method_signature ( const model& source, const uint8_t*& at, const uint8_t* end, const wchar_t* name, base::writer& out, int32_t depth, const generic_scope* scope = nullptr );

	bool blob_type ( const model& source, uint32_t index, base::writer& out, const generic_scope* scope = nullptr );

	void member_name ( const model& source, uint32_t token, base::writer& out, const generic_scope* caller = nullptr );

	void token_text ( const model& source, uint32_t token, base::writer& out, const generic_scope* caller = nullptr );

	void string_text ( const model& source, uint32_t token, base::writer& out, int32_t limit );

	void method_title ( const model& source, int32_t index, base::writer& out );

	void method_header ( const model& source, int32_t index, base::writer& out );

	void locals_text ( const model& source, uint32_t token, base::writer& out, const generic_scope* scope = nullptr );

	void clause_text ( const model& source, const clause& item, base::writer& out );

	void flags_text ( uint32_t flags, base::writer& out );

	void field_text ( const model& source, int32_t index, base::writer& out );

	void property_text ( const model& source, int32_t index, base::writer& out );

	void event_text ( const model& source, int32_t index, base::writer& out );

}
