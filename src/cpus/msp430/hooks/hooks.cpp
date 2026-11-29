#include "cpus/msp430/hooks/hooks.h"
#include "cpus/msp430/table/table.h"

bool cpus::msp430::word_at ( const uint8_t* bytes, size_t size, int32_t index, uint32_t& value ) {

	size_t at = static_cast < size_t > ( index ) * 2;

	if ( index < 0 || at + 2 > size )
		return false;

	value = static_cast < uint32_t > ( bytes [ at ] ) | ( static_cast < uint32_t > ( bytes [ at + 1 ] ) << 8 );

	return true;

}

void cpus::msp430::put_piece ( char* out, int32_t room, char style, char letter, const char* before, const char* after ) {

	char piece [ 4 ] = { '%', style, letter, 0 };

	isa::add_text ( out, room, before );
	isa::add_text ( out, room, piece );
	isa::add_text ( out, room, after );

}

bool cpus::msp430::place_source ( isa::instruction& out, const uint8_t* bytes, size_t size, int32_t& index, uint32_t mode, uint32_t reg, uint32_t high, bool extended, bool target, char reg_letter, char value_letter, char* text, int32_t room, operand_form& form ) {

	form = operand_form ( );

	uint32_t word = 0;
	int32_t at = index;
	int32_t width = extended ? 20 : 16;
	uint64_t mask = extended ? 0xFFFFFull : 0xFFFFull;

	switch ( mode ) {

		case 0:

			if ( reg == 3 ) {

				isa::add_text ( text, room, "#0" );
				form.immediate = true;

				return true;

			}

			put_piece ( text, room, 'A', reg_letter, "", "" );
			form.registered = true;

			return true;

		case 1: {

			if ( reg == 3 ) {

				isa::add_text ( text, room, "#1" );
				form.immediate = true;
				form.value = 1;

				return true;

			}

			if ( !word_at ( bytes, size, at, word ) )
				return false;

			index++;

			int64_t value = static_cast < int64_t > ( ( static_cast < uint64_t > ( high ) << 16 ) | word );

			if ( reg == 0 ) {

				uint64_t place = ( out.address + static_cast < uint64_t > ( at ) * 2 + static_cast < uint64_t > ( isa::sign_extend ( value, width ) ) ) & mask;

				isa::set_field ( out, value_letter, static_cast < int64_t > ( place ), 20 );
				put_piece ( text, room, 'm', value_letter, "", "" );
				form.memory = true;
				form.value = static_cast < int64_t > ( place );

			} else if ( reg == 2 ) {

				isa::set_field ( out, value_letter, value, width );
				put_piece ( text, room, 'm', value_letter, "&", "" );
				form.memory = true;
				form.value = value;

			} else {

				isa::set_field ( out, value_letter, value, width );
				put_piece ( text, room, 's', value_letter, "", "(" );
				put_piece ( text, room, 'A', reg_letter, "", ")" );

			}

			return true;

		}

		case 2:

			if ( reg == 2 || reg == 3 ) {

				isa::add_text ( text, room, reg == 2 ? "#4" : "#2" );
				form.immediate = true;
				form.value = reg == 2 ? 4 : 2;

				return true;

			}

			put_piece ( text, room, 'A', reg_letter, "@", "" );

			return true;

		default:

			if ( reg == 0 ) {

				if ( !word_at ( bytes, size, at, word ) )
					return false;

				index++;

				int64_t value = static_cast < int64_t > ( ( static_cast < uint64_t > ( high ) << 16 ) | word );

				isa::set_field ( out, value_letter, value, width );
				put_piece ( text, room, target ? 'k' : 'w', value_letter, "#", "" );
				form.immediate = true;
				form.value = value;

				return true;

			}

			if ( reg == 2 || reg == 3 ) {

				isa::add_text ( text, room, reg == 2 ? "#8" : "#-1" );
				form.immediate = true;
				form.value = reg == 2 ? 8 : -1;

				return true;

			}

			put_piece ( text, room, 'A', reg_letter, "@", "+" );

			return true;

	}

}

bool cpus::msp430::place_destination ( isa::instruction& out, const uint8_t* bytes, size_t size, int32_t& index, uint32_t mode, uint32_t reg, uint32_t high, bool extended, char reg_letter, char value_letter, char* text, int32_t room, operand_form& form ) {

	form = operand_form ( );

	if ( !mode ) {

		put_piece ( text, room, 'A', reg_letter, "", "" );
		form.registered = true;

		return true;

	}

	uint32_t word = 0;
	int32_t at = index;
	int32_t width = extended ? 20 : 16;
	uint64_t mask = extended ? 0xFFFFFull : 0xFFFFull;

	if ( !word_at ( bytes, size, at, word ) )
		return false;

	index++;

	int64_t value = static_cast < int64_t > ( ( static_cast < uint64_t > ( high ) << 16 ) | word );

	if ( reg == 0 ) {

		uint64_t place = ( out.address + static_cast < uint64_t > ( at ) * 2 + static_cast < uint64_t > ( isa::sign_extend ( value, width ) ) ) & mask;

		isa::set_field ( out, value_letter, static_cast < int64_t > ( place ), 20 );
		put_piece ( text, room, 'm', value_letter, "", "" );
		form.memory = true;
		form.value = static_cast < int64_t > ( place );

	} else if ( reg == 2 ) {

		isa::set_field ( out, value_letter, value, width );
		put_piece ( text, room, 'm', value_letter, "&", "" );
		form.memory = true;
		form.value = value;

	} else {

		isa::set_field ( out, value_letter, value, width );
		put_piece ( text, room, 's', value_letter, "", "(" );
		put_piece ( text, room, 'A', reg_letter, "", ")" );

	}

	return true;

}

void cpus::msp430::settle_length ( isa::instruction& out, const uint8_t* bytes, size_t size, int32_t words ) {

	out.count = static_cast < uint8_t > ( words );
	out.length = static_cast < uint8_t > ( words * 2 );

	for ( int32_t i = 0; i < words && i < isa::unit_room; i++ ) {

		uint32_t word = 0;

		word_at ( bytes, size, i, word );
		out.units [ i ] = word;

	}

}

bool cpus::msp430::size_suffix ( uint32_t ext, uint32_t byte_flag, bool extended, char* name, int32_t room ) {

	if ( !extended ) {

		if ( byte_flag )
			isa::add_text ( name, room, ".b" );

		return true;

	}

	bool whole = ( ( ext >> 6 ) & 1 ) != 0;

	if ( !whole && !byte_flag )
		return false;

	isa::add_text ( name, room, whole ? ( byte_flag ? ".b" : ".w" ) : ".a" );

	return true;

}

void cpus::msp430::repeat_prefix ( uint32_t ext, char* name, int32_t room ) {

	uint32_t low = ext & 15;
	bool counted = ( ( ext >> 7 ) & 1 ) != 0;

	if ( !counted && !low )
		return;

	char prefix [ isa::name_room ] = { };
	char number [ 4 ] = { };

	isa::set_text ( prefix, isa::name_room, "rpt " );

	if ( counted ) {

		isa::add_text ( prefix, isa::name_room, "r" );
		number [ 0 ] = static_cast < char > ( low >= 10 ? '1' : '0' + low );
		number [ 1 ] = static_cast < char > ( low >= 10 ? '0' + low - 10 : 0 );

	} else {

		uint32_t count = low + 1;

		isa::add_text ( prefix, isa::name_room, "#" );
		number [ 0 ] = static_cast < char > ( count >= 10 ? '1' : '0' + count );
		number [ 1 ] = static_cast < char > ( count >= 10 ? '0' + count - 10 : 0 );

	}

	isa::add_text ( prefix, isa::name_room, number );
	isa::add_text ( prefix, isa::name_room, " { " );
	isa::add_text ( prefix, isa::name_room, name );
	isa::set_text ( name, room, prefix );

}

bool cpus::msp430::double_operand ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size, int32_t start, uint32_t ext, bool extended ) {

	uint32_t word = 0;

	if ( !word_at ( bytes, size, start, word ) )
		return false;

	uint32_t op = word >> 12;
	uint32_t src = ( word >> 8 ) & 15;
	uint32_t ad = ( word >> 7 ) & 1;
	uint32_t bw = ( word >> 6 ) & 1;
	uint32_t as = ( word >> 4 ) & 3;
	uint32_t dst = word & 15;
	const char* base = isa::table_name ( cpu, 1, op );

	if ( !base )
		return false;

	bool registers = !as && !ad;
	uint32_t src_high = extended && !registers ? ( ext >> 7 ) & 15 : 0;
	uint32_t dst_high = extended && !registers ? ext & 15 : 0;
	bool to_pc = !dst && !ad;
	bool changes = op != 9 && op != 11;
	bool branch = !extended && op == 4 && to_pc;
	bool pop = !extended && op == 4 && src == 1 && as == 3 && !to_pc;
	char name [ isa::name_room ] = { };
	char source [ 32 ] = { };
	char target [ 32 ] = { };
	char text [ isa::syntax_room ] = { };
	operand_form from;
	operand_form to;
	int32_t index = start + 1;

	isa::set_field ( out, 's', src, 4 );
	isa::set_field ( out, 'd', dst, 4 );

	if ( !extended && word == 0x4130 ) {

		isa::set_text ( out.name, isa::name_room, "ret" );
		out.syntax [ 0 ] = 0;
		out.control = isa::flow::RETURN;
		settle_length ( out, bytes, size, 1 );

		return true;

	}

	if ( !extended && word == 0x4303 ) {

		isa::set_text ( out.name, isa::name_room, "nop" );
		out.syntax [ 0 ] = 0;
		settle_length ( out, bytes, size, 1 );

		return true;

	}

	isa::set_text ( name, isa::name_room, branch ? "br" : ( pop ? "pop" : base ) );

	if ( extended )
		isa::add_text ( name, isa::name_room, "x" );

	if ( !branch && !size_suffix ( ext, bw, extended, name, isa::name_room ) )
		return false;

	if ( !place_source ( out, bytes, size, index, as, src, src_high, extended, branch, 's', 'x', source, 32, from ) )
		return false;

	if ( !place_destination ( out, bytes, size, index, ad, dst, dst_high, extended, 'd', 'y', target, 32, to ) )
		return false;

	if ( branch ) {

		isa::set_text ( text, isa::syntax_room, source );
		out.control = isa::flow::JUMP;

		if ( from.immediate )
			isa::aim ( out, static_cast < uint64_t > ( from.value ) & 0xFFFFFull );
		else
			out.aimed = true;

	} else if ( pop )
		isa::set_text ( text, isa::syntax_room, target );
	else {

		isa::set_text ( text, isa::syntax_room, source );
		isa::add_text ( text, isa::syntax_room, ", " );
		isa::add_text ( text, isa::syntax_room, target );

		if ( to_pc && changes )
			out.control = isa::flow::JUMP;

	}

	if ( extended && registers )
		repeat_prefix ( ext, name, isa::name_room );

	isa::set_text ( out.name, isa::name_room, name );
	isa::set_text ( out.syntax, isa::syntax_room, text );
	out.writes = to.memory && !from.memory && changes;
	settle_length ( out, bytes, size, index );

	return true;

}

bool cpus::msp430::single_operand ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size, int32_t start, uint32_t ext, bool extended ) {

	uint32_t word = 0;

	if ( !word_at ( bytes, size, start, word ) )
		return false;

	uint32_t op = ( word >> 7 ) & 7;
	uint32_t bw = ( word >> 6 ) & 1;
	uint32_t as = ( word >> 4 ) & 3;
	uint32_t reg = word & 15;
	const char* base = isa::table_name ( cpu, 3, op );

	if ( !base || op > 5 || ( extended && op == 5 ) )
		return false;

	if ( !extended && bw && ( op == 1 || op == 3 || op == 5 ) )
		return false;

	bool registers = !as;
	bool unsigned_shift = extended && registers && !op && ( ( ext >> 8 ) & 1 );
	uint32_t high = extended && !registers ? ext & 15 : 0;
	char name [ isa::name_room ] = { };
	char text [ isa::syntax_room ] = { };
	operand_form from;
	int32_t index = start + 1;

	isa::set_field ( out, 'd', reg, 4 );
	isa::set_text ( name, isa::name_room, unsigned_shift ? "rru" : base );

	if ( extended )
		isa::add_text ( name, isa::name_room, "x" );

	if ( !size_suffix ( ext, bw, extended, name, isa::name_room ) )
		return false;

	if ( !place_source ( out, bytes, size, index, as, reg, high, extended, op == 5, 'd', 'y', text, isa::syntax_room, from ) )
		return false;

	if ( op == 5 ) {

		out.control = isa::flow::CALL;

		if ( from.immediate )
			isa::aim ( out, static_cast < uint64_t > ( from.value ) & 0xFFFFFull );
		else
			out.aimed = true;

	}

	if ( extended && registers )
		repeat_prefix ( ext, name, isa::name_room );

	isa::set_text ( out.name, isa::name_room, name );
	isa::set_text ( out.syntax, isa::syntax_room, text );
	out.writes = from.memory && op <= 3;
	settle_length ( out, bytes, size, index );

	return true;

}

bool cpus::msp430::address_word ( isa::instruction& out ) {

	uint32_t word = out.units [ 0 ];
	uint32_t kind = ( word >> 4 ) & 15;

	if ( word == 0x0110 ) {

		isa::set_text ( out.name, isa::name_room, "reta" );
		out.syntax [ 0 ] = 0;
		out.control = isa::flow::RETURN;

		return true;

	}

	if ( word & 15 )
		return true;

	if ( kind == 8 ) {

		int64_t value = 0;
		int32_t width = 0;

		isa::field ( out, 'i', value, width );
		out.control = isa::flow::JUMP;
		isa::aim ( out, static_cast < uint64_t > ( value ) & 0xFFFFFull );

		return true;

	}

	out.control = isa::flow::JUMP;
	out.aimed = true;

	return true;

}

int32_t cpus::msp430::register_of ( const char* text ) {

	return isa::register_number ( text, registers, 16 );

}

bool cpus::msp430::indexed ( const char* text, uint64_t& offset, int32_t& reg ) {

	int32_t open = -1;
	int32_t length = 0;

	while ( text [ length ] ) {

		if ( text [ length ] == '(' && open < 0 )
			open = length;

		length++;

	}

	if ( open <= 0 || text [ length - 1 ] != ')' || length - open > 8 )
		return false;

	char inner [ 8 ] = { };

	for ( int32_t i = open + 1; i < length - 1; i++ )
		inner [ i - open - 1 ] = text [ i ];

	reg = register_of ( inner );
	offset = 0;

	return reg >= 0;

}

void cpus::msp430::base_name ( const char* name, char* out, int32_t room ) {

	const char* at = name;

	for ( int32_t i = 0; name [ i ]; i++ ) {

		if ( name [ i ] == '{' && name [ i + 1 ] == ' ' )
			at = name + i + 2;

	}

	int32_t k = 0;

	for ( ; at [ k ] && at [ k ] != '.' && k < room - 1; k++ )
		out [ k ] = at [ k ];

	out [ k ] = 0;

}

void cpus::msp430::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	char name [ isa::name_room ] = { };
	char first [ 40 ] = { };
	char second [ 40 ] = { };
	int32_t count = isa::operand_count ( ins );
	uint64_t value = 0;
	uint64_t offset = 0;
	int32_t index = -1;

	base_name ( ins.name, name, isa::name_room );

	if ( count > 0 )
		isa::operand_narrow ( ins, 0, first, 40 );

	if ( count > 1 )
		isa::operand_narrow ( ins, 1, second, 40 );

	int32_t source = register_of ( first );
	int32_t target = register_of ( second );

	if ( isa::same_name ( name, "br" ) || isa::same_name ( name, "call" ) || isa::same_name ( name, "calla" ) || ( ( isa::same_name ( name, "mov" ) || isa::same_name ( name, "mova" ) ) && target == 0 ) ) {

		if ( source >= 0 && isa::holding ( state, source, value ) )
			isa::land ( out, value & 0xFFFFF );
		else if ( indexed ( first, offset, index ) && !isa::holding ( state, index, value ) && isa::operand_value ( ins, 0, offset ) && !isa::same_name ( name, "call" ) && !isa::same_name ( name, "calla" ) )
			isa::table_at ( out, offset & 0xFFFFF, 2, 0, isa::POINTER_TABLE );

		return;

	}

	if ( isa::same_name ( name, "add" ) && target == 0 && source > 0 ) {

		isa::table_at ( out, ins.next ( ), 2, 0, isa::STUB_TABLE );

		return;

	}

	if ( count < 2 ) {

		if ( count == 1 && source >= 0 && !isa::same_name ( name, "push" ) && !isa::same_name ( name, "pushm" ) )
			isa::forget ( state, source );

		return;

	}

	if ( target < 0 ) {

		if ( isa::same_name ( name, "popm" ) )
			for ( int32_t r = 4; r < 16; r++ )
				isa::forget ( state, r );

		return;

	}

	if ( isa::same_name ( name, "mov" ) || isa::same_name ( name, "mova" ) || isa::same_name ( name, "movx" ) ) {

		if ( first [ 0 ] == '#' && isa::operand_value ( ins, 0, value ) )
			isa::hold ( state, target, value & 0xFFFFF );
		else if ( source >= 0 )
			isa::copy_reg ( state, target, source );
		else
			isa::forget ( state, target );

		return;

	}

	if ( ( isa::same_name ( name, "add" ) || isa::same_name ( name, "adda" ) || isa::same_name ( name, "sub" ) || isa::same_name ( name, "suba" ) ) && first [ 0 ] == '#' && isa::operand_value ( ins, 0, offset ) && isa::holding ( state, target, value ) ) {

		bool up = name [ 0 ] == 'a';

		isa::hold ( state, target, ( up ? value + offset : value - offset ) & 0xFFFFF );

		return;

	}

	if ( isa::same_name ( name, "cmp" ) || isa::same_name ( name, "cmpa" ) || isa::same_name ( name, "bit" ) )
		return;

	isa::forget ( state, target );

}

bool cpus::msp430::opens ( const isa::description& cpu, const uint8_t* bytes, size_t size ) {

	if ( size < 4 )
		return false;

	bool push_one = bytes [ 1 ] == 0x12 && bytes [ 0 ] >= 0x04 && bytes [ 0 ] <= 0x0B;
	bool push_two = bytes [ 3 ] == 0x12 && bytes [ 2 ] >= 0x04 && bytes [ 2 ] <= 0x0B;
	bool pushm = ( bytes [ 1 ] == 0x15 || bytes [ 1 ] == 0x14 ) && ( bytes [ 0 ] & 15 ) >= 4 && ( bytes [ 0 ] & 15 ) <= 11;

	return ( push_one && push_two ) || pushm || ( bytes [ 0 ] == 0x31 && bytes [ 1 ] == 0x80 );

}

bool cpus::msp430::hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	uint32_t word = out.units [ 0 ];

	if ( ( word & 0xF800 ) == 0x1800 ) {

		uint32_t next = 0;

		if ( !word_at ( bytes, size, 1, next ) )
			return false;

		if ( next >= 0x4000 )
			return double_operand ( cpu, out, bytes, size, 1, word, true );

		if ( ( next & 0xFC00 ) == 0x1000 )
			return single_operand ( cpu, out, bytes, size, 1, word, true );

		return false;

	}

	if ( word >= 0x4000 )
		return double_operand ( cpu, out, bytes, size, 0, 0, false );

	if ( ( word & 0xFFF0 ) == 0x1390 ) {

		int64_t value = 0;
		int32_t width = 0;

		isa::field ( out, 'x', value, width );
		isa::set_field ( out, 't', static_cast < int64_t > ( ( out.address + 2 + static_cast < uint64_t > ( isa::sign_extend ( value, 20 ) ) ) & 0xFFFFFull ), 20 );

		return true;

	}

	if ( ( word & 0xFE00 ) == 0x1600 ) {

		int64_t count = 0;
		int64_t low = 0;
		int32_t width = 0;

		isa::field ( out, 'n', count, width );
		isa::field ( out, 'd', low, width );
		isa::set_field ( out, 'r', ( low + count ) & 15, 4 );

		return true;

	}

	if ( ( word & 0xFC00 ) == 0x1000 )
		return single_operand ( cpu, out, bytes, size, 0, 0, false );

	if ( !( word & 0xF000 ) )
		return address_word ( out );

	return true;

}
