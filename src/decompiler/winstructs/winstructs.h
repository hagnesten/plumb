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

	extern const slot_field version_fields [ 11 ];
	extern const slot_field system_fields [ 12 ];
	extern const slot_field find_fields [ 16 ];
	extern const slot_field context_fields [ 44 ];
	extern const slot_field rect_fields [ 4 ];
	extern const slot_field startup_fields [ 18 ];
	extern const slot_field process_fields [ 4 ];
	extern const slot_field handle_fields [ 10 ];
	extern const slot_struct slot_structs [ 8 ];

	template < size_t n >
	constexpr int32_t slot_field_count ( const slot_field ( & ) [ n ] ) {

		return static_cast < int32_t > ( n );

	}

	const builtin_field* builtin_field_at ( const wchar_t* owner, int64_t offset, int32_t& index );

	int32_t slot_struct_for ( const wchar_t* pointer_type );

	const slot_struct* slot_struct_at ( int32_t kind );

	const slot_field* slot_field_at ( int32_t kind, int64_t offset, int32_t size, int32_t& index );

}
