#include "arm32/instruction/instruction.h"

uint64_t arm32::instruction::target ( ) const {

	if ( control == flow::NONE )
		return 0;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( operands [ i ].type == kind::LABEL && !operands [ i ].reference )
			return static_cast < uint64_t > ( operands [ i ].value );

	}

	return 0;

}

bool arm32::instruction::direct ( ) const {

	if ( control == flow::NONE )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( operands [ i ].type == kind::LABEL && !operands [ i ].reference )
			return true;

	}

	return false;

}

bool arm32::instruction::memory_target ( uint64_t& result ) const {

	for ( int32_t i = 0; i < count; i++ ) {

		if ( operands [ i ].type == kind::LABEL && operands [ i ].reference ) {

			result = static_cast < uint64_t > ( operands [ i ].value );

			return true;

		}

	}

	return false;

}
