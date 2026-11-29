#include "ppc/instruction/instruction.h"

uint64_t ppc::instruction::target ( ) const {

	if ( control == flow::NONE )
		return 0;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( operands [ i ].type == kind::LABEL )
			return static_cast < uint64_t > ( operands [ i ].value );

	}

	return 0;

}

bool ppc::instruction::direct ( ) const {

	if ( control == flow::NONE )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( operands [ i ].type == kind::LABEL )
			return true;

	}

	return false;

}
