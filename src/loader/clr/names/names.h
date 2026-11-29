#pragma once

#include "loader/clr/metadata/metadata.h"
#include "base/writer/writer.h"

namespace loader::clr {

	extern const wchar_t* const primitive_names [ 0x1D ];

	extern const uint32_t coded_kinds [ 4 ];

	extern const wchar_t* const access_names [ 8 ];

	uint32_t table_of ( uint32_t token );

	uint32_t row_of ( uint32_t token );

	uint32_t encoded_token ( uint32_t value );

	int32_t field_owner ( const model& source, uint32_t row );

	void put_utf8 ( base::writer& out, const char* text );

	void type_def_name ( const model& source, uint32_t row, base::writer& out );

	void type_ref_name ( const model& source, uint32_t row, base::writer& out, bool scope );

	void type_token_name ( const model& source, uint32_t token, base::writer& out, int32_t depth );

	bool type_signature ( const model& source, const uint8_t*& at, const uint8_t* end, base::writer& out, int32_t depth );

	bool method_signature ( const model& source, const uint8_t*& at, const uint8_t* end, const wchar_t* name, base::writer& out, int32_t depth );

	bool blob_type ( const model& source, uint32_t index, base::writer& out );

	void member_name ( const model& source, uint32_t token, base::writer& out );

	void token_text ( const model& source, uint32_t token, base::writer& out );

	void string_text ( const model& source, uint32_t token, base::writer& out, int32_t limit );

	void method_title ( const model& source, int32_t index, base::writer& out );

	void method_header ( const model& source, int32_t index, base::writer& out );

	void locals_text ( const model& source, uint32_t token, base::writer& out );

	void clause_text ( const model& source, const clause& item, base::writer& out );

	void flags_text ( uint32_t flags, base::writer& out );

	void field_text ( const model& source, int32_t index, base::writer& out );

	void property_text ( const model& source, int32_t index, base::writer& out );

	void event_text ( const model& source, int32_t index, base::writer& out );

}
