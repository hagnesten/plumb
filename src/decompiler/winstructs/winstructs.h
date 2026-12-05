#pragma once

#include "base/types/types.h"

namespace decompiler {

	struct builtin_field {

		const wchar_t* owner;
		int32_t offset;
		int32_t size;
		int32_t count;
		const wchar_t* name;
		const wchar_t* type;
		const wchar_t* pointee;
		bool record;

	};

	struct slot_field {

		int32_t offset;
		int32_t size;
		int32_t count;
		const wchar_t* name;

	};

	struct slot_struct {

		const wchar_t* type;
		int32_t size;
		const slot_field* fields;
		int32_t field_count;

	};

	const builtin_field* builtin_field_at ( const wchar_t* owner, int64_t offset, int32_t& index, int32_t wanted = 0 );

	int32_t slot_struct_for ( const wchar_t* pointer_type );

	const slot_struct* slot_struct_at ( int32_t kind );

	const slot_field* slot_field_at ( int32_t kind, int64_t offset, int32_t size, int32_t& index );

}