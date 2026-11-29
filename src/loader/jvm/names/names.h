#pragma once

#include "loader/jvm/classfile/classfile.h"
#include "base/writer/writer.h"

namespace loader::jvm {

	extern const wchar_t* const handle_kinds [ 10 ];

	bool names_same_bytes ( const uint8_t* a, uint32_t a_length, const uint8_t* b, uint32_t b_length );

	void member_comment ( const model& source, int32_t owner, const pool_entry& item, base::writer& out );

	void put_modified ( base::writer& out, const uint8_t* at, uint32_t length, bool dotted );

	void put_utf8 ( const model& source, int32_t owner, uint32_t index, base::writer& out, bool dotted );

	bool descriptor_type ( const uint8_t*& at, const uint8_t* end, base::writer& out );

	void class_title ( const model& source, int32_t owner, base::writer& out );

	void method_title ( const model& source, int32_t method, base::writer& out );

	void method_header ( const model& source, int32_t method, base::writer& out );

	void field_header ( const model& source, int32_t field, base::writer& out );

	void access_text ( uint16_t access, bool method, base::writer& out );

	bool pool_comment ( const model& source, int32_t owner, uint32_t index, base::writer& out );

	void handler_text ( const model& source, int32_t owner, const handler& item, base::writer& out );

}
