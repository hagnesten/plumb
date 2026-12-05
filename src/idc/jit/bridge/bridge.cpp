#include "idc/jit/bridge/bridge.h"
#include "idc/engine/engine.h"
#include "idc/convert/convert.h"

int32_t IDC_JIT_ABI idc::jit_bridge::execute ( engine* owner, int32_t index ) {

	return static_cast < int32_t > ( owner->execute ( index ) );

}

int32_t IDC_JIT_ABI idc::jit_bridge::evaluate ( engine* owner, int32_t index ) {

	owner->evaluate ( index );

	return owner->raising ? 1 : 0;

}

int32_t IDC_JIT_ABI idc::jit_bridge::truth ( engine* owner, int32_t index, int32_t report ) {

	value test = owner->evaluate ( index );

	if ( owner->raising )
		return 2;

	if ( test.is_real ( ) ) {

		owner->fail ( owner->nodes [ static_cast < size_t > ( report ) ], L"IDC type conversion error" );

		return 2;

	}

	return truthy ( test ) ? 1 : 0;

}

int32_t IDC_JIT_ABI idc::jit_bridge::tick ( engine* owner, int32_t index ) {

	return owner->tick ( owner->nodes [ static_cast < size_t > ( index ) ] ) ? 1 : 0;

}

idc::value* IDC_JIT_ABI idc::jit_bridge::slots ( engine* owner ) {

	return owner->stack.data ( ) + owner->frame;

}