#include "decompiler/winstructs/winstructs.h"
#include "decompiler/typebank/bank/bank.h"

const decompiler::builtin_field* decompiler::builtin_field_at ( const wchar_t* owner, int64_t offset, int32_t& index, int32_t wanted ) {

	return bank_member ( owner, offset, index, wanted );

}

int32_t decompiler::slot_struct_for ( const wchar_t* pointer_type ) {

	return bank_shape_for ( pointer_type );

}

const decompiler::slot_struct* decompiler::slot_struct_at ( int32_t kind ) {

	return bank_shape ( kind );

}

const decompiler::slot_field* decompiler::slot_field_at ( int32_t kind, int64_t offset, int32_t size, int32_t& index ) {

	const slot_struct* shape = slot_struct_at ( kind );

	if ( !shape || ( offset == 0 && size == shape->size ) )
		return nullptr;

	for ( int32_t i = 0; i < shape->field_count; i++ ) {

		const slot_field& item = shape->fields [ i ];

		if ( offset < item.offset || offset >= item.offset + static_cast < int64_t > ( item.size ) * item.count || ( size && item.size != size ) )
			continue;

		int64_t delta = offset - item.offset;

		if ( delta % item.size )
			continue;

		index = static_cast < int32_t > ( delta / item.size );

		return &item;

	}

	return nullptr;

}