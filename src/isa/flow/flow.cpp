#include "isa/flow/flow.h"
#include "isa/operands/operands.h"

void isa::locate_target ( instruction& ins ) {

	ins.direct = false;
	ins.target = 0;

	if ( ins.control != flow::JUMP && ins.control != flow::BRANCH && ins.control != flow::CALL )
		return;

	placeholder item;
	int64_t value = 0;

	if ( !first_placeholder ( ins, "jkg", 0, syntax_room, item ) || !evaluate ( ins, item, value ) )
		return;

	ins.target = static_cast < uint64_t > ( value );
	ins.direct = true;

}

bool isa::data_reference ( const instruction& ins, uint64_t& address ) {

	placeholder item;
	int64_t value = 0;

	if ( !first_placeholder ( ins, "m", 0, syntax_room, item ) || !evaluate ( ins, item, value ) )
		return false;

	address = static_cast < uint64_t > ( value ) + ( ins.cpu ? ins.cpu->data_base : 0 );

	return true;

}

bool isa::wide_value ( const instruction& ins, uint64_t& value ) {

	placeholder item;
	int64_t raw = 0;
	int32_t width = 0;

	if ( !first_placeholder ( ins, "w", 0, syntax_room, item ) || !field ( ins, item.letter, raw, width ) )
		return false;

	value = width >= 64 ? static_cast < uint64_t > ( raw ) : static_cast < uint64_t > ( raw ) & ( ( 1ull << width ) - 1 );

	return true;

}

bool isa::ends_flow ( const instruction& ins ) {

	if ( ins.conditional )
		return false;

	return ins.control == flow::JUMP || ins.control == flow::RETURN || ins.control == flow::STOP;

}
