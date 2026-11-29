#include "dalvik/instruction/instruction.h"

bool dalvik::instruction::direct ( ) const {

	if ( control != flow::JUMP && control != flow::BRANCH )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( operands [ i ].type == kind::BRANCH && !operands [ i ].width )
			return true;

	}

	return false;

}

uint64_t dalvik::instruction::target ( ) const {

	for ( int32_t i = 0; i < count; i++ ) {

		if ( operands [ i ].type == kind::BRANCH && !operands [ i ].width )
			return static_cast < uint64_t > ( operands [ i ].value );

	}

	return 0;

}

uint64_t dalvik::instruction::payload ( ) const {

	for ( int32_t i = 0; i < count; i++ ) {

		if ( operands [ i ].type == kind::BRANCH && operands [ i ].width )
			return static_cast < uint64_t > ( operands [ i ].value );

	}

	return 0;

}
