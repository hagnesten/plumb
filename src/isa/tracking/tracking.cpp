#include "isa/tracking/tracking.h"

void isa::forget ( tracked& state, int32_t reg ) {

	if ( reg < 0 || reg >= 32 )
		return;

	state.form [ reg ] = held::NONE;
	state.value [ reg ] = 0;
	state.where [ reg ] = 0;
	state.size [ reg ] = 0;
	state.pointer &= ~( 1u << reg );

}

void isa::hold ( tracked& state, int32_t reg, uint64_t value ) {

	if ( reg < 0 || reg >= 32 )
		return;

	forget ( state, reg );
	state.form [ reg ] = held::KNOWN;
	state.value [ reg ] = value;

}

bool isa::holding ( const tracked& state, int32_t reg, uint64_t& value ) {

	if ( reg < 0 || reg >= 32 || state.form [ reg ] != held::KNOWN )
		return false;

	value = state.value [ reg ];

	return true;

}

void isa::base_of ( tracked& state, int32_t reg, uint64_t base ) {

	if ( reg < 0 || reg >= 32 )
		return;

	forget ( state, reg );
	state.form [ reg ] = held::BASED;
	state.where [ reg ] = base;

}

void isa::entry_of ( tracked& state, int32_t reg, uint64_t table, uint8_t size ) {

	if ( reg < 0 || reg >= 32 )
		return;

	forget ( state, reg );
	state.form [ reg ] = held::ENTRY;
	state.where [ reg ] = table;
	state.size [ reg ] = size;

}

void isa::copy_reg ( tracked& state, int32_t to, int32_t from ) {

	if ( to < 0 || to >= 32 || from < 0 || from >= 32 || to == from )
		return;

	state.form [ to ] = state.form [ from ];
	state.value [ to ] = state.value [ from ];
	state.where [ to ] = state.where [ from ];
	state.size [ to ] = state.size [ from ];
	state.pointer = ( state.pointer & ~( 1u << to ) ) | ( ( ( state.pointer >> from ) & 1 ) << to );

}

void isa::swap_regs ( tracked& state, int32_t one, int32_t two ) {

	if ( one < 0 || one >= 32 || two < 0 || two >= 32 || one == two )
		return;

	held form = state.form [ one ];
	uint64_t value = state.value [ one ];
	uint64_t where = state.where [ one ];
	uint8_t size = state.size [ one ];
	uint32_t bit = ( state.pointer >> one ) & 1;

	copy_reg ( state, one, two );
	state.form [ two ] = form;
	state.value [ two ] = value;
	state.where [ two ] = where;
	state.size [ two ] = size;
	state.pointer = ( state.pointer & ~( 1u << two ) ) | ( bit << two );

}

int32_t isa::cell_find ( const tracked& state, uint64_t address ) {

	for ( int32_t i = first_cell; i < first_cell + cell_slots; i++ ) {

		if ( ( ( state.cells >> i ) & 1 ) && state.cell [ i ] == address )
			return i;

	}

	return -1;

}

void isa::cell_store ( tracked& state, uint64_t address, int32_t from ) {

	int32_t slot = cell_find ( state, address );

	if ( slot < 0 )
		slot = first_cell + static_cast < int32_t > ( address & ( cell_slots - 1 ) );

	if ( from < 0 || from >= 32 || state.form [ from ] == held::NONE ) {

		forget ( state, slot );
		state.cells &= ~( 1u << slot );

		return;

	}

	copy_reg ( state, slot, from );
	state.cell [ slot ] = address;
	state.cells |= 1u << slot;

}

void isa::cell_forget ( tracked& state ) {

	for ( int32_t i = first_cell; i < first_cell + cell_slots; i++ )
		forget ( state, i );

	state.cells = 0;

}

void isa::refer ( insight& out, uint64_t address, bool writes ) {

	out.data = address;
	out.referenced = true;
	out.writes = writes;

}

void isa::land ( insight& out, uint64_t address ) {

	out.landing = address;
	out.landed = true;

}

void isa::table_at ( insight& out, uint64_t table, uint8_t entry, uint8_t shift, uint8_t shape ) {

	out.table = table;
	out.entry = entry;
	out.shift = shift;
	out.shape = shape;
	out.tabled = true;

}

void isa::load_from ( insight& out, uint64_t address, int32_t reg, uint8_t size, bool sign ) {

	refer ( out, address, false );
	out.load_reg = static_cast < int8_t > ( reg );
	out.load_size = size;
	out.load_sign = sign;

}

int32_t isa::operand_narrow ( const instruction& ins, int32_t index, char* out, int32_t room ) {

	wchar_t wide [ 120 ];
	bool label = false;
	uint64_t target = 0;
	int32_t length = operand_text ( ins, index, wide, 120, label, target );
	int32_t at = 0;

	for ( int32_t i = 0; i < length && at < room - 1; i++ )
		out [ at++ ] = static_cast < char > ( wide [ i ] < 128 ? wide [ i ] : '?' );

	if ( room > 0 )
		out [ at ] = 0;

	return at;

}

bool isa::operand_value ( const instruction& ins, int32_t index, uint64_t& value ) {

	int32_t start = 0;
	int32_t end = 0;

	if ( !operand_span ( ins, index, start, end ) )
		return false;

	for ( int32_t i = start; i < end && ins.syntax [ i ]; i++ ) {

		if ( ins.syntax [ i ] != '%' )
			continue;

		if ( ins.syntax [ i + 1 ] == '%' ) {

			i++;

			continue;

		}

		placeholder item;
		int64_t raw = 0;

		if ( !scan_placeholder ( ins.syntax, i, item ) )
			return false;

		if ( !table_style ( item.style ) && evaluate ( ins, item, raw ) ) {

			value = static_cast < uint64_t > ( raw ) + ( item.style == 'm' && ins.cpu ? ins.cpu->data_base : 0 );

			return true;

		}

		i = item.end - 1;

	}

	return false;

}

bool isa::named ( const instruction& ins, const char* name ) {

	return same_name ( ins.name, name );

}

bool isa::starts ( const char* text, const char* head ) {

	for ( int32_t i = 0; head [ i ]; i++ ) {

		if ( text [ i ] != head [ i ] )
			return false;

	}

	return true;

}

bool isa::same_name ( const char* one, const char* two ) {

	int32_t i = 0;

	for ( ; one [ i ] && two [ i ]; i++ ) {

		if ( one [ i ] != two [ i ] )
			return false;

	}

	return one [ i ] == two [ i ];

}

int32_t isa::register_number ( const char* text, const char* const* names, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ ) {

		if ( names [ i ] && same_name ( text, names [ i ] ) )
			return i;

	}

	return -1;

}
