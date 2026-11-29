#include "arm64/instruction/instruction.h"

uint64_t arm64::instruction::target ( ) const {

	if ( control == flow::NONE )
		return 0;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( operands [ i ].type == kind::LABEL )
			return static_cast < uint64_t > ( operands [ i ].value );

	}

	return 0;

}

bool arm64::instruction::direct ( ) const {

	if ( control == flow::NONE )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( operands [ i ].type == kind::LABEL )
			return true;

	}

	return false;

}

bool arm64::instruction::memory_target ( uint64_t& result ) const {

	if ( control != flow::NONE )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( operands [ i ].type == kind::LABEL ) {

			result = static_cast < uint64_t > ( operands [ i ].value );

			return true;

		}

	}

	return false;

}
