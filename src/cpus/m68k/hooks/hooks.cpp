#include "cpus/m68k/hooks/hooks.h"
#include "cpus/m68k/table/table.h"

bool cpus::m68k::fetch ( operand_writer& w, uint32_t& value ) {

	size_t at = static_cast < size_t > ( w.word ) * 2;

	if ( at + 2 > w.size || w.word >= 11 ) {

		w.failed = true;

		return false;

	}

	value = ( static_cast < uint32_t > ( w.bytes [ at ] ) << 8 ) | w.bytes [ at + 1 ];
	w.word++;

	return true;

}

bool cpus::m68k::fetch_long ( operand_writer& w, uint32_t& value ) {

	uint32_t high = 0;
	uint32_t low = 0;

	if ( !fetch ( w, high ) || !fetch ( w, low ) )
		return false;

	value = ( high << 16 ) | low;

	return true;

}

uint64_t cpus::m68k::word_address ( const operand_writer& w ) {

	return w.out->address + static_cast < uint64_t > ( w.word ) * 2;

}

void cpus::m68k::put ( operand_writer& w, const char* text ) {

	for ( int32_t i = 0; text && text [ i ]; i++ )
		put_char ( w, text [ i ] );

}

void cpus::m68k::put_char ( operand_writer& w, char value ) {

	if ( w.length < isa::syntax_room - 1 ) {

		w.text [ w.length++ ] = value;
		w.text [ w.length ] = 0;

	} else
		w.failed = true;

}

void cpus::m68k::put_unsigned ( operand_writer& w, uint64_t value ) {

	char reverse [ 20 ];
	int32_t count = 0;

	do {

		reverse [ count++ ] = "0123456789abcdef" [ value & 15 ];
		value >>= 4;

	} while ( value );

	put ( w, "0x" );

	while ( count )
		put_char ( w, reverse [ --count ] );

}

void cpus::m68k::put_signed ( operand_writer& w, int64_t value ) {

	if ( value < 0 ) {

		put_char ( w, '-' );
		put_unsigned ( w, 0 - static_cast < uint64_t > ( value ) );

	} else
		put_unsigned ( w, static_cast < uint64_t > ( value ) );

}

void cpus::m68k::put_decimal ( operand_writer& w, uint64_t value ) {

	char reverse [ 24 ];
	int32_t count = 0;

	do {

		reverse [ count++ ] = static_cast < char > ( '0' + value % 10 );
		value /= 10;

	} while ( value );

	while ( count )
		put_char ( w, reverse [ --count ] );

}

void cpus::m68k::put_field ( operand_writer& w, char style, uint64_t value, int32_t width ) {

	if ( w.letters >= isa::entry_fields ) {

		put_unsigned ( w, value );

		return;

	}

	char letter = static_cast < char > ( 'a' + w.letters++ );
	char piece [ 4 ] = { '%', style, letter, 0 };

	isa::set_field ( *w.out, letter, static_cast < int64_t > ( value ), width );
	put ( w, piece );

}

void cpus::m68k::put_register ( operand_writer& w, uint32_t reg ) {

	reg &= 15;

	if ( reg == 15 ) {

		put ( w, "sp" );

		return;

	}

	put_char ( w, reg < 8 ? 'd' : 'a' );
	put_char ( w, static_cast < char > ( '0' + ( reg & 7 ) ) );

}

void cpus::m68k::put_index ( operand_writer& w, uint32_t ext ) {

	uint32_t scale = ( ext >> 9 ) & 3;

	put_register ( w, ext >> 12 );
	put ( w, ( ext & 0x800 ) ? ".l" : ".w" );

	if ( scale && ( w.cpu->mode & ( M020 | CF ) ) ) {

		put_char ( w, '*' );
		put_char ( w, static_cast < char > ( '0' + ( 1 << scale ) ) );

	}

}

int32_t cpus::m68k::size_code ( const char* name ) {

	int32_t length = 0;

	while ( name [ length ] )
		length++;

	if ( length < 2 || name [ length - 2 ] != '.' )
		return 2;

	switch ( name [ length - 1 ] ) {

		case 'b':
			return 0;

		case 'w':
			return 1;

		case 'l':
			return 2;

		case 's':
			return 3;

		case 'd':
			return 4;

		case 'x':
			return 5;

		case 'p':
			return 6;

		default:
			return 2;

	}

}

bool cpus::m68k::allowed ( uint32_t mode, uint32_t reg, char kind ) {

	bool valid = mode < 7 || reg <= 4;
	bool data = mode != 1;
	bool memory = mode >= 2;
	bool control = mode == 2 || mode == 5 || mode == 6 || ( mode == 7 && reg <= 3 );
	bool alterable = mode < 7 || reg <= 1;

	if ( !valid )
		return false;

	switch ( kind ) {

		case 'a':
			return true;

		case 'd':
			return data;

		case 'm':
			return memory;

		case 'c':
			return control;

		case 'A':
			return alterable;

		case 'D':
			return data && alterable;

		case 'M':
			return memory && alterable;

		case 'C':
			return control && alterable;

		case 's':
			return ( control && alterable ) || mode == 4;

		case 'l':
			return control || mode == 3;

		case 'n':
			return data && !( mode == 7 && reg == 4 );

		case 'b':
			return mode == 0 || control;

		case 'B':
			return mode == 0 || ( control && alterable );

		default:
			return false;

	}

}

bool cpus::m68k::full_extension ( operand_writer& w, uint32_t ext, uint32_t reg, bool pc, uint64_t base ) {

	bool base_suppress = ( ext >> 7 ) & 1;
	bool index_suppress = ( ext >> 6 ) & 1;
	uint32_t base_size = ( ext >> 4 ) & 3;
	uint32_t indirect = ext & 7;
	int64_t displacement = 0;
	int64_t outer = 0;
	bool has_outer = false;
	uint32_t value = 0;

	if ( !base_size || ( ext & 8 ) || ( index_suppress && indirect >= 4 ) || indirect == 4 )
		return false;

	if ( base_size == 2 ) {

		if ( !fetch ( w, value ) )
			return false;

		displacement = isa::sign_extend ( value, 16 );

	} else if ( base_size == 3 ) {

		if ( !fetch_long ( w, value ) )
			return false;

		displacement = isa::sign_extend ( value, 32 );

	}

	if ( ( indirect & 3 ) == 2 ) {

		if ( !fetch ( w, value ) )
			return false;

		outer = isa::sign_extend ( value, 16 );
		has_outer = true;

	} else if ( ( indirect & 3 ) == 3 ) {

		if ( !fetch_long ( w, value ) )
			return false;

		outer = isa::sign_extend ( value, 32 );
		has_outer = true;

	}

	bool memory = indirect != 0;
	bool post = !index_suppress && indirect >= 5;
	bool wrote = false;

	put_char ( w, '(' );

	if ( memory )
		put_char ( w, '[' );

	if ( base_size >= 2 ) {

		if ( pc && !base_suppress )
			put_field ( w, 'm', ( base + static_cast < uint64_t > ( displacement ) ) & 0xFFFFFFFFull, 32 );
		else
			put_signed ( w, displacement );

		wrote = true;

	}

	if ( !base_suppress || pc ) {

		if ( wrote )
			put_char ( w, ',' );

		if ( pc )
			put ( w, base_suppress ? "zpc" : "pc" );
		else
			put_register ( w, 8 + reg );

		wrote = true;

	}

	if ( !index_suppress && !post ) {

		if ( wrote )
			put_char ( w, ',' );

		put_index ( w, ext );
		wrote = true;

	}

	if ( memory )
		put_char ( w, ']' );

	if ( post ) {

		put_char ( w, ',' );
		put_index ( w, ext );

	}

	if ( has_outer ) {

		put_char ( w, ',' );
		put_signed ( w, outer );

	}

	put_char ( w, ')' );

	return true;

}

bool cpus::m68k::immediate ( operand_writer& w, int32_t size ) {

	uint32_t value = 0;
	uint32_t second = 0;
	uint32_t third = 0;

	put_char ( w, '#' );

	switch ( size ) {

		case 0:

			if ( !fetch ( w, value ) || ( value & 0xFF00 ) )
				return false;

			put_unsigned ( w, value & 0xFF );

			return true;

		case 1:

			if ( !fetch ( w, value ) )
				return false;

			put_unsigned ( w, value );

			return true;

		case 2:

			if ( !fetch_long ( w, value ) )
				return false;

			put_field ( w, 'w', value, 32 );

			return true;

		case 3:

			if ( !fetch_long ( w, value ) )
				return false;

			put_unsigned ( w, value );

			return true;

		case 4:

			if ( !fetch_long ( w, value ) || !fetch_long ( w, second ) )
				return false;

			put_unsigned ( w, ( static_cast < uint64_t > ( value ) << 32 ) | second );

			return true;

		default: {

			if ( !fetch_long ( w, value ) || !fetch_long ( w, second ) || !fetch_long ( w, third ) )
				return false;

			char digits [ 25 ];
			uint32_t parts [ 3 ] = { value, second, third };

			for ( int32_t p = 0; p < 3; p++ ) {

				for ( int32_t k = 0; k < 8; k++ )
					digits [ p * 8 + k ] = "0123456789abcdef" [ ( parts [ p ] >> ( 28 - k * 4 ) ) & 15 ];

			}

			digits [ 24 ] = 0;
			put ( w, "0x" );
			put ( w, digits );

			return true;

		}

	}

}

bool cpus::m68k::effective ( operand_writer& w, uint32_t mode, uint32_t reg, char kind, int32_t size ) {

	uint32_t value = 0;

	if ( !allowed ( mode, reg, kind ) )
		return false;

	if ( mode == 1 && size == 0 )
		return false;

	switch ( mode ) {

		case 0:
			put_register ( w, reg );
			return true;

		case 1:
			put_register ( w, 8 + reg );
			return true;

		case 2:
			put_char ( w, '(' );
			put_register ( w, 8 + reg );
			put_char ( w, ')' );
			return true;

		case 3:
			put_char ( w, '(' );
			put_register ( w, 8 + reg );
			put ( w, ")+" );
			return true;

		case 4:
			put ( w, "-(" );
			put_register ( w, 8 + reg );
			put_char ( w, ')' );
			return true;

		case 5:

			if ( !fetch ( w, value ) )
				return false;

			put_char ( w, '(' );
			put_signed ( w, isa::sign_extend ( value, 16 ) );
			put_char ( w, ',' );
			put_register ( w, 8 + reg );
			put_char ( w, ')' );

			return true;

		case 6: {

			uint64_t base = word_address ( w );

			if ( !fetch ( w, value ) )
				return false;

			if ( value & 0x100 ) {

				if ( !( w.cpu->mode & M020 ) )
					return false;

				return full_extension ( w, value, reg, false, base );

			}

			if ( ( w.cpu->mode & CF ) && ( ( value >> 9 ) & 3 ) == 3 )
				return false;

			put_char ( w, '(' );
			put_signed ( w, isa::sign_extend ( value & 0xFF, 8 ) );
			put_char ( w, ',' );
			put_register ( w, 8 + reg );
			put_char ( w, ',' );
			put_index ( w, value );
			put_char ( w, ')' );

			return true;

		}

		default:
			break;

	}

	switch ( reg ) {

		case 0:

			if ( !fetch ( w, value ) )
				return false;

			put_char ( w, '(' );
			put_field ( w, w.jumps ? 'k' : 'm', static_cast < uint64_t > ( isa::sign_extend ( value, 16 ) ) & 0xFFFFFFFFull, 32 );
			put ( w, ").w" );

			return true;

		case 1:

			if ( !fetch_long ( w, value ) )
				return false;

			put_char ( w, '(' );
			put_field ( w, w.jumps ? 'k' : 'm', value, 32 );
			put ( w, ").l" );

			return true;

		case 2: {

			uint64_t base = word_address ( w );

			if ( !fetch ( w, value ) )
				return false;

			put_char ( w, '(' );
			put_field ( w, w.jumps ? 'k' : 'm', ( base + static_cast < uint64_t > ( isa::sign_extend ( value, 16 ) ) ) & 0xFFFFFFFFull, 32 );
			put ( w, ",pc)" );

			return true;

		}

		case 3: {

			uint64_t base = word_address ( w );

			if ( !fetch ( w, value ) )
				return false;

			if ( value & 0x100 ) {

				if ( !( w.cpu->mode & M020 ) )
					return false;

				return full_extension ( w, value, 0, true, base );

			}

			if ( ( w.cpu->mode & CF ) && ( ( value >> 9 ) & 3 ) == 3 )
				return false;

			put_char ( w, '(' );
			put_field ( w, 'm', ( base + static_cast < uint64_t > ( isa::sign_extend ( value & 0xFF, 8 ) ) ) & 0xFFFFFFFFull, 32 );
			put ( w, ",pc," );
			put_index ( w, value );
			put_char ( w, ')' );

			return true;

		}

		case 4:
			return immediate ( w, size );

		default:
			return false;

	}

}

void cpus::m68k::register_list ( operand_writer& w, uint32_t mask, bool reversed ) {

	bool first = true;

	if ( reversed ) {

		uint32_t flipped = 0;

		for ( int32_t i = 0; i < 16; i++ ) {

			if ( ( mask >> i ) & 1 )
				flipped |= 1u << ( 15 - i );

		}

		mask = flipped;

	}

	for ( int32_t group = 0; group < 2; group++ ) {

		int32_t i = 0;

		while ( i < 8 ) {

			if ( !( ( mask >> ( group * 8 + i ) ) & 1 ) ) {

				i++;

				continue;

			}

			int32_t j = i;

			while ( j + 1 < 8 && ( ( mask >> ( group * 8 + j + 1 ) ) & 1 ) )
				j++;

			if ( !first )
				put_char ( w, '/' );

			put_register ( w, static_cast < uint32_t > ( group * 8 + i ) );

			if ( j > i ) {

				put_char ( w, '-' );
				put_register ( w, static_cast < uint32_t > ( group * 8 + j ) );

			}

			first = false;
			i = j + 1;

		}

	}

	if ( first )
		put ( w, "0" );

}

void cpus::m68k::float_list ( operand_writer& w, uint32_t mask, bool reversed ) {

	bool first = true;
	int32_t i = 0;

	while ( i < 8 ) {

		int32_t bit = reversed ? i : 7 - i;

		if ( !( ( mask >> bit ) & 1 ) ) {

			i++;

			continue;

		}

		int32_t j = i;

		while ( j + 1 < 8 && ( ( mask >> ( reversed ? j + 1 : 7 - ( j + 1 ) ) ) & 1 ) )
			j++;

		if ( !first )
			put_char ( w, '/' );

		put ( w, "fp" );
		put_char ( w, static_cast < char > ( '0' + i ) );

		if ( j > i ) {

			put ( w, "-fp" );
			put_char ( w, static_cast < char > ( '0' + j ) );

		}

		first = false;
		i = j + 1;

	}

	if ( first )
		put ( w, "0" );

}

bool cpus::m68k::bitfield ( operand_writer& w, uint32_t ext ) {

	put_char ( w, '{' );

	if ( ext & 0x800 ) {

		if ( ext & 0x400 )
			return false;

		put_register ( w, ( ext >> 6 ) & 7 );

	} else
		put_decimal ( w, ( ext >> 6 ) & 31 );

	put_char ( w, ':' );

	if ( ext & 0x20 ) {

		if ( ext & 0x18 )
			return false;

		put_register ( w, ext & 7 );

	} else
		put_decimal ( w, ( ext & 31 ) ? ( ext & 31 ) : 32 );

	put_char ( w, '}' );

	return true;

}

bool cpus::m68k::control_register ( operand_writer& w, uint32_t number ) {

	const char* name = nullptr;

	switch ( number ) {

		case 0x000: name = "sfc"; break;
		case 0x001: name = "dfc"; break;
		case 0x002: name = "cacr"; break;
		case 0x003: name = ( w.cpu->mode & CF ) ? "asid" : "tc"; break;
		case 0x004: name = ( w.cpu->mode & CF ) ? "acr0" : "itt0"; break;
		case 0x005: name = ( w.cpu->mode & CF ) ? "acr1" : "itt1"; break;
		case 0x006: name = ( w.cpu->mode & CF ) ? "acr2" : "dtt0"; break;
		case 0x007: name = ( w.cpu->mode & CF ) ? "acr3" : "dtt1"; break;
		case 0x008: name = "mmubar"; break;
		case 0x800: name = "usp"; break;
		case 0x801: name = "vbr"; break;
		case 0x802: name = "caar"; break;
		case 0x803: name = "msp"; break;
		case 0x804: name = "isp"; break;
		case 0x805: name = "mmusr"; break;
		case 0x806: name = "urp"; break;
		case 0x807: name = "srp"; break;
		case 0xC04: name = "rambar0"; break;
		case 0xC05: name = "rambar1"; break;
		case 0xC0F: name = "mbar"; break;
		default: break;

	}

	if ( name )
		put ( w, name );
	else
		put_unsigned ( w, number );

	return true;

}

bool cpus::m68k::marker ( operand_writer& w, char code, const char* rest, int32_t& used, int32_t size ) {

	isa::instruction& out = *w.out;
	uint32_t op = out.units [ 0 ];
	uint32_t ext = out.count > 1 ? out.units [ 1 ] : 0;
	uint32_t value = 0;

	used = 0;

	switch ( code ) {

		case 'e':
		case 'E': {

			used = 1;

			uint32_t mode = code == 'e' ? ( op >> 3 ) & 7 : ( op >> 6 ) & 7;
			uint32_t reg = code == 'e' ? op & 7 : ( op >> 9 ) & 7;

			return effective ( w, mode, reg, rest [ 0 ], size );

		}

		case 'd':
			put_register ( w, ( op >> 9 ) & 7 );
			return true;

		case 'D':
			put_register ( w, op & 7 );
			return true;

		case 'a':
			put_register ( w, 8 + ( ( op >> 9 ) & 7 ) );
			return true;

		case 'A':
			put_register ( w, 8 + ( op & 7 ) );
			return true;

		case 'I':

			if ( rest [ 0 ] == 'b' || rest [ 0 ] == 'w' || rest [ 0 ] == 'l' ) {

				used = 1;

				return immediate ( w, rest [ 0 ] == 'b' ? 0 : ( rest [ 0 ] == 'w' ? 1 : 2 ) );

			}

			put_char ( w, '(' );
			put_register ( w, 8 + ( op & 7 ) );
			put_char ( w, ')' );

			return true;

		case 'i':
			return immediate ( w, size );

		case 'q':
			put_char ( w, '#' );
			put_decimal ( w, ( ( op >> 9 ) & 7 ) ? ( ( op >> 9 ) & 7 ) : 8 );
			return true;

		case 'Q': {

			int64_t quick = isa::sign_extend ( op & 0xFF, 8 );

			put_char ( w, '#' );

			if ( quick < 0 )
				put_char ( w, '-' );

			put_decimal ( w, static_cast < uint64_t > ( quick < 0 ? -quick : quick ) );

			return true;

		}

		case '3':
			put_char ( w, '#' );

			if ( !( ( op >> 9 ) & 7 ) )
				put ( w, "-1" );
			else
				put_decimal ( w, ( op >> 9 ) & 7 );

			return true;

		case 'r':

			if ( op & 0x20 )
				put_register ( w, ( op >> 9 ) & 7 );
			else {

				put_char ( w, '#' );
				put_decimal ( w, ( ( op >> 9 ) & 7 ) ? ( ( op >> 9 ) & 7 ) : 8 );

			}

			return true;

		case 'B': {

			int64_t displacement = isa::sign_extend ( op & 0xFF, 8 );
			const char* suffix = ".s";

			if ( ( op & 0xFF ) == 0 ) {

				if ( !fetch ( w, value ) )
					return false;

				displacement = isa::sign_extend ( value, 16 );
				suffix = ".w";

			} else if ( ( op & 0xFF ) == 0xFF ) {

				if ( !( w.cpu->mode & ( M020 | CFB ) ) || !fetch_long ( w, value ) )
					return false;

				displacement = isa::sign_extend ( value, 32 );
				suffix = ".l";

			}

			isa::add_text ( out.name, isa::name_room, suffix );
			put_field ( w, 'k', ( out.address + 2 + static_cast < uint64_t > ( displacement ) ) & 0xFFFFFFFFull, 32 );

			return true;

		}

		case 'w': {

			uint64_t base = word_address ( w );

			if ( !fetch ( w, value ) )
				return false;

			put_field ( w, 'k', ( base + static_cast < uint64_t > ( isa::sign_extend ( value, 16 ) ) ) & 0xFFFFFFFFull, 32 );

			return true;

		}

		case 'W': {

			uint64_t base = word_address ( w );

			if ( !fetch_long ( w, value ) )
				return false;

			put_field ( w, 'k', ( base + static_cast < uint64_t > ( isa::sign_extend ( value, 32 ) ) ) & 0xFFFFFFFFull, 32 );

			return true;

		}

		case 'L':
			register_list ( w, ext, ( ( op >> 3 ) & 7 ) == 4 );
			return true;

		case 'c':
			return control_register ( w, ext & 0xFFF );

		case 'R':
			put_register ( w, ext >> 12 );
			return true;

		case 'k':
			return bitfield ( w, ext );

		case 'x':

			if ( !fetch ( w, value ) )
				return false;

			put_char ( w, '#' );
			put_signed ( w, isa::sign_extend ( value, 16 ) );

			return true;

		case 'X':

			if ( !fetch_long ( w, value ) )
				return false;

			put_char ( w, '#' );
			put_signed ( w, isa::sign_extend ( value, 32 ) );

			return true;

		case 'P':

			if ( !fetch ( w, value ) )
				return false;

			put_char ( w, '#' );
			put_unsigned ( w, value );

			return true;

		case 'p': {

			bool divide = ( op & 0x40 ) != 0;
			bool wide = ( ext & 0x400 ) != 0;
			uint32_t low = ( ext >> 12 ) & 7;
			uint32_t high = ext & 7;

			if ( ( w.cpu->mode & CF ) && wide )
				return false;

			if ( !( w.cpu->mode & ( M020 | CF ) ) )
				return false;

			if ( divide && !wide && low != high ) {

				char name [ isa::name_room ] = { };

				if ( w.cpu->mode & CF )
					isa::set_text ( name, isa::name_room, ( ext & 0x800 ) ? "rems.l" : "remu.l" );
				else
					isa::set_text ( name, isa::name_room, ( ext & 0x800 ) ? "divsl.l" : "divul.l" );

				isa::set_text ( out.name, isa::name_room, name );

			}

			if ( wide || ( divide && low != high ) ) {

				put_register ( w, high );
				put_char ( w, ':' );

			}

			put_register ( w, low );

			return true;

		}

		case 'u':
			put_register ( w, ext & 7 );
			return true;

		case 'U':
			put_register ( w, ( ext >> 6 ) & 7 );
			return true;

		case '2': {

			uint32_t one = 0;
			uint32_t two = 0;

			if ( !fetch ( w, one ) || !fetch ( w, two ) || ( one & 0x0E38 ) || ( two & 0x0E38 ) )
				return false;

			put_register ( w, one & 7 );
			put_char ( w, ':' );
			put_register ( w, two & 7 );
			put ( w, ", " );
			put_register ( w, ( one >> 6 ) & 7 );
			put_char ( w, ':' );
			put_register ( w, ( two >> 6 ) & 7 );
			put ( w, ", (" );
			put_register ( w, one >> 12 );
			put ( w, "):(" );
			put_register ( w, two >> 12 );
			put_char ( w, ')' );

			return true;

		}

		case 'Y':
		case 'Z':
			put ( w, "-(" );
			put_register ( w, 8 + ( code == 'Y' ? op & 7 : ( op >> 9 ) & 7 ) );
			put_char ( w, ')' );
			return true;

		case '+':
		case '=':
			put_char ( w, '(' );
			put_register ( w, 8 + ( code == '+' ? op & 7 : ( op >> 9 ) & 7 ) );
			put ( w, ")+" );
			return true;

		case 'm': {

			bool store = ( op & 0x80 ) != 0;

			isa::add_text ( out.name, isa::name_room, ( op & 0x40 ) ? ".l" : ".w" );

			if ( !fetch ( w, value ) )
				return false;

			if ( store ) {

				put_register ( w, ( op >> 9 ) & 7 );
				put ( w, ", " );

			}

			put_char ( w, '(' );
			put_signed ( w, isa::sign_extend ( value, 16 ) );
			put_char ( w, ',' );
			put_register ( w, 8 + ( op & 7 ) );
			put_char ( w, ')' );

			if ( !store ) {

				put ( w, ", " );
				put_register ( w, ( op >> 9 ) & 7 );

			}

			return true;

		}

		case 'j':
		case 'h':
			put ( w, "fp" );
			put_char ( w, static_cast < char > ( '0' + ( ( ext >> 7 ) & 7 ) ) );
			return true;

		case 'J':
			put ( w, "fp" );
			put_char ( w, static_cast < char > ( '0' + ( ( ext >> 10 ) & 7 ) ) );
			return true;

		case 'z':
			put ( w, "fp" );
			put_char ( w, static_cast < char > ( '0' + ( ext & 7 ) ) );
			return true;

		case 'K':

			put_char ( w, '{' );

			if ( ( ( ext >> 10 ) & 7 ) == 7 ) {

				if ( ext & 15 )
					return false;

				put_register ( w, ( ext >> 4 ) & 7 );

			} else {

				put_char ( w, '#' );
				put_signed ( w, isa::sign_extend ( ext & 0x7F, 7 ) );

			}

			put_char ( w, '}' );

			return true;

		case 'C': {

			uint32_t list = ( ext >> 10 ) & 7;
			const char* const names [ 3 ] = { "fpcr", "fpsr", "fpiar" };
			bool first = true;

			if ( !list )
				return false;

			if ( list == 1 || list == 2 || list == 4 )
				isa::set_text ( out.name, isa::name_room, "fmove.l" );

			for ( int32_t i = 0; i < 3; i++ ) {

				if ( !( ( list >> ( 2 - i ) ) & 1 ) )
					continue;

				if ( !first )
					put_char ( w, '/' );

				put ( w, names [ i ] );
				first = false;

			}

			return true;

		}

		case 'F': {

			uint32_t kind = ( ext >> 11 ) & 3;
			uint32_t mode = ( op >> 3 ) & 7;

			if ( kind & 1 ) {

				if ( ext & 0x8F )
					return false;

				put_register ( w, ( ext >> 4 ) & 7 );

				return true;

			}

			if ( ( kind == 0 ) != ( mode == 4 ) )
				return false;

			float_list ( w, ext & 0xFF, kind == 0 );

			return true;

		}

		case 'O': {

			uint32_t code_value = ext & 31;

			if ( code_value == 0 )
				put ( w, "sfc" );
			else if ( code_value == 1 )
				put ( w, "dfc" );
			else if ( ( code_value & 0x18 ) == 8 )
				put_register ( w, code_value & 7 );
			else if ( code_value & 0x10 ) {

				put_char ( w, '#' );
				put_decimal ( w, code_value & 15 );

			} else
				return false;

			return true;

		}

		case 'M': {

			uint32_t which = ( ext >> 10 ) & 7;

			if ( which == 0 )
				put ( w, "tc" );
			else if ( which == 2 )
				put ( w, "srp" );
			else if ( which == 3 )
				put ( w, "crp" );
			else
				return false;

			return true;

		}

		case 'T': {

			uint32_t which = ( ext >> 10 ) & 7;

			if ( which == 2 )
				put ( w, "tt0" );
			else if ( which == 3 )
				put ( w, "tt1" );
			else
				return false;

			return true;

		}

		case '9':
			put_register ( w, 8 + ( ( ext >> 5 ) & 7 ) );
			return true;

		case '6':
			put_char ( w, '(' );
			put_register ( w, 8 + ( op & 7 ) );
			put ( w, ")+, (" );
			put_register ( w, 8 + ( ( ext >> 12 ) & 7 ) );
			put ( w, ")+" );
			return true;

		case '7': {

			uint32_t kind = ( op >> 3 ) & 3;
			uint32_t address = 0;

			if ( !fetch_long ( w, address ) )
				return false;

			if ( kind & 1 ) {

				put_char ( w, '(' );
				put_field ( w, 'm', address, 32 );
				put ( w, ").l, " );

			}

			put_char ( w, '(' );
			put_register ( w, 8 + ( op & 7 ) );
			put ( w, kind & 2 ? ")" : ")+" );

			if ( !( kind & 1 ) ) {

				put ( w, ", (" );
				put_field ( w, 'm', address, 32 );
				put ( w, ").l" );

			}

			return true;

		}

		default:
			return false;

	}

}

bool cpus::m68k::coldfire_allows ( const isa::instruction& out, int32_t size ) {

	const char* name = out.name;
	uint32_t op = out.units [ 0 ];
	uint32_t mode = ( op >> 3 ) & 7;
	bool basic = ( out.cpu->mode & CFB ) == 0;

	if ( isa::starts ( name, "rol" ) || isa::starts ( name, "ror" ) || isa::starts ( name, "rox" ) )
		return false;

	if ( ( isa::starts ( name, "asl" ) || isa::starts ( name, "asr" ) || isa::starts ( name, "lsl" ) || isa::starts ( name, "lsr" ) ) && size != 2 )
		return false;

	const char* longs [ ] = { "add.", "adda.", "addi.", "addq.", "addx.", "and.", "andi.", "eor.", "eori.", "neg.", "negx.", "not.", "or.", "ori.", "sub.", "suba.", "subi.", "subq.", "subx.", "movem." };

	for ( const char* item : longs ) {

		if ( isa::starts ( name, item ) && size != 2 )
			return false;

	}

	if ( ( isa::starts ( name, "cmp." ) || isa::starts ( name, "cmpi." ) || isa::starts ( name, "cmpa." ) ) && size != 2 && basic )
		return false;

	if ( isa::starts ( name, "movem" ) && mode != 2 && mode != 5 )
		return false;

	if ( name [ 0 ] == 's' && ( op & 0xF0C0 ) == 0x50C0 && mode != 0 )
		return false;

	return true;

}

bool cpus::m68k::hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	operand_writer w;
	const char* source = out.syntax;
	char copy [ isa::syntax_room ] = { };
	int32_t code = size_code ( out.name );

	if ( isa::starts ( out.name, "cas" ) && !isa::starts ( out.name, "cas2" ) ) {

		uint32_t bits = ( out.units [ 0 ] >> 9 ) & 3;

		if ( !bits )
			return false;

		isa::add_text ( out.name, isa::name_room, bits == 1 ? ".b" : ( bits == 2 ? ".w" : ".l" ) );
		code = static_cast < int32_t > ( bits ) - 1;

	}

	if ( isa::starts ( out.name, "movea.b" ) )
		return false;

	int32_t length = 0;

	for ( int32_t i = 0; source [ i ] && length < isa::syntax_room - 1; i++ ) {

		if ( source [ i ] != '%' ) {

			copy [ length++ ] = source [ i ];

			continue;

		}

		isa::placeholder item;
		int64_t value = 0;
		wchar_t wide [ 40 ];
		isa::text_line line = { wide, 40, 0 };

		if ( !isa::scan_placeholder ( source, i, item ) || !isa::evaluate ( out, item, value ) )
			return false;

		isa::put_placeholder ( line, out, item );

		for ( int32_t k = 0; k < line.length && length < isa::syntax_room - 1; k++ )
			copy [ length++ ] = static_cast < char > ( wide [ k ] );

		i = item.end - 1;

	}

	copy [ length ] = 0;
	out.fields = 0;
	w.cpu = &cpu;
	w.out = &out;
	w.bytes = bytes;
	w.size = size;
	w.word = out.count;
	w.jumps = out.control == isa::flow::JUMP || out.control == isa::flow::CALL;

	for ( int32_t i = 0; copy [ i ]; i++ ) {

		char c = copy [ i ];

		if ( c != '`' ) {

			put_char ( w, c );

			continue;

		}

		int32_t used = 0;

		if ( !marker ( w, copy [ i + 1 ], copy + i + 2, used, code ) || w.failed )
			return false;

		i += 1 + used;

	}

	if ( w.failed )
		return false;

	if ( ( cpu.mode & CF ) && !coldfire_allows ( out, code ) )
		return false;

	isa::set_text ( out.syntax, isa::syntax_room, w.text );
	out.length = static_cast < uint8_t > ( w.word * 2 );
	out.count = static_cast < uint8_t > ( w.word );

	for ( int32_t k = 0; k < w.word && k < isa::unit_room; k++ )
		out.units [ k ] = ( static_cast < uint32_t > ( bytes [ k * 2 ] ) << 8 ) | bytes [ k * 2 + 1 ];

	if ( out.control == isa::flow::JUMP || out.control == isa::flow::CALL ) {

		isa::placeholder item;
		int64_t value = 0;

		if ( isa::first_placeholder ( out, "k", 0, isa::syntax_room, item ) && isa::evaluate ( out, item, value ) )
			isa::aim ( out, static_cast < uint64_t > ( value ) );
		else
			out.aimed = true;

	}

	return true;

}

int32_t cpus::m68k::register_of ( const char* text ) {

	if ( text [ 0 ] == 's' && text [ 1 ] == 'p' )
		return 15;

	if ( ( text [ 0 ] == 'd' || text [ 0 ] == 'a' ) && text [ 1 ] >= '0' && text [ 1 ] <= '7' )
		return ( text [ 0 ] == 'a' ? 8 : 0 ) + ( text [ 1 ] - '0' );

	return -1;

}

bool cpus::m68k::parse_ea ( const isa::instruction& ins, int32_t index, ea_view& out ) {

	char text [ 80 ] = { };
	int32_t length = isa::operand_narrow ( ins, index, text, 80 );
	uint64_t value = 0;

	out = ea_view ( );

	if ( length <= 0 )
		return false;

	if ( text [ 0 ] == '#' ) {

		out.immediate = true;

		if ( isa::operand_value ( ins, index, value ) )
			out.address = value;
		else {

			int64_t number = 0;
			bool negative = text [ 1 ] == '-';

			for ( int32_t i = negative ? 4 : 3; text [ i ]; i++ ) {

				char c = text [ i ];
				int32_t digit = c >= '0' && c <= '9' ? c - '0' : ( c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1 );

				if ( digit < 0 )
					break;

				number = number * 16 + digit;

			}

			out.address = static_cast < uint64_t > ( negative ? -number : number );

		}

		return true;

	}

	if ( register_of ( text ) >= 0 && length <= 2 ) {

		out.base = register_of ( text );

		return true;

	}

	bool has_value = isa::operand_value ( ins, index, value );
	int32_t at = 0;

	if ( text [ 0 ] == '-' && text [ 1 ] == '(' ) {

		out.predecrement = true;
		out.indirect = true;
		out.base = register_of ( text + 2 );

		return true;

	}

	if ( text [ 0 ] != '(' || text [ 1 ] == '[' )
		return false;

	at = 1;
	out.indirect = true;

	if ( register_of ( text + 1 ) >= 0 && text [ 3 ] == ')' ) {

		out.base = register_of ( text + 1 );
		out.postincrement = text [ 4 ] == '+';

		return true;

	}

	while ( text [ at ] && text [ at ] != ',' && text [ at ] != ')' )
		at++;

	if ( text [ at ] == ')' ) {

		out.absolute = has_value;
		out.address = value;
		out.indirect = false;

		return has_value;

	}

	if ( text [ at ] != ',' )
		return false;

	if ( has_value ) {

		out.address = value;
		out.relative = text [ at + 1 ] == 'p' && text [ at + 2 ] == 'c';

	}

	at++;

	if ( text [ at ] == 'p' && text [ at + 1 ] == 'c' )
		at += 2;
	else {

		out.base = register_of ( text + at );
		at += 2;

	}

	if ( text [ at ] == ',' ) {

		out.index = register_of ( text + at + 1 );
		out.word_index = text [ at + 3 ] == '.' && text [ at + 4 ] == 'w';

		if ( text [ at + 5 ] == '*' )
			out.scale = text [ at + 6 ] - '0';

	}

	return true;

}

void cpus::m68k::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	ea_view from;
	ea_view to;
	int32_t count = isa::operand_count ( ins );
	bool first = count > 0 && parse_ea ( ins, 0, from );
	bool second = count > 1 && parse_ea ( ins, 1, to );
	uint64_t value = 0;
	int32_t size = size_code ( ins.name );

	if ( ( ins.control == isa::flow::JUMP || ins.control == isa::flow::CALL ) && first && !ins.direct ) {

		if ( from.indirect && !from.relative && from.index < 0 && from.base >= 0 && !from.displacement && isa::holding ( state, from.base, value ) )
			isa::land ( out, value );
		else if ( from.indirect && from.base >= 8 && from.index < 0 && state.form [ from.base ] == isa::held::ENTRY )
			isa::table_at ( out, state.where [ from.base ], state.size [ from.base ], 0, isa::POINTER_TABLE );
		else if ( from.index >= 0 && state.form [ from.index ] == isa::held::ENTRY ) {

			uint64_t anchor = from.address;
			bool known = from.relative || ( from.base >= 0 && isa::holding ( state, from.base, anchor ) );

			if ( known ) {

				isa::table_at ( out, state.where [ from.index ], state.size [ from.index ], 0, isa::POINTER_TABLE );
				out.anchor = from.relative ? from.address : anchor;
				out.sign = true;

			}

		}

		return;

	}

	if ( !second || ( to.base < 0 ) || to.indirect ) {

		if ( second && to.indirect && !to.predecrement && !to.postincrement && to.index < 0 && to.base >= 0 && isa::holding ( state, to.base, value ) )
			isa::refer ( out, value, true );

		if ( count == 1 && first && !from.indirect && from.base >= 0 && !isa::starts ( ins.name, "tst" ) && !isa::starts ( ins.name, "pea" ) )
			isa::forget ( state, from.base );

		return;

	}

	int32_t reg = to.base;

	if ( isa::starts ( ins.name, "lea" ) ) {

		if ( first && ( from.absolute || ( from.relative && from.index < 0 ) ) )
			isa::hold ( state, reg, from.address );
		else
			isa::forget ( state, reg );

		return;

	}

	bool moves = isa::starts ( ins.name, "move" ) || isa::starts ( ins.name, "moveq" );

	if ( moves && !isa::starts ( ins.name, "movem" ) ) {

		if ( first && from.immediate )
			isa::hold ( state, reg, from.address & ( size == 1 && reg >= 8 ? 0xFFFFFFFFull : 0xFFFFFFFFull ) );
		else if ( first && !from.indirect && from.base >= 0 && size == 2 )
			isa::copy_reg ( state, reg, from.base );
		else if ( first && from.absolute && size == 2 ) {

			isa::forget ( state, reg );
			isa::load_from ( out, from.address, reg, 4, false );

		} else if ( first && from.indirect && from.index >= 0 && ( from.relative || ( from.base >= 0 && isa::holding ( state, from.base, value ) ) ) && state.form [ from.index ] != isa::held::KNOWN )
			isa::entry_of ( state, reg, from.relative ? from.address : value, static_cast < uint8_t > ( size == 1 ? 2 : 4 ) );
		else if ( first && from.indirect && from.index < 0 && from.base >= 0 && !from.predecrement && !from.postincrement && isa::holding ( state, from.base, value ) ) {

			isa::refer ( out, value, false );
			isa::forget ( state, reg );

		} else
			isa::forget ( state, reg );

		return;

	}

	if ( ( isa::starts ( ins.name, "add" ) || isa::starts ( ins.name, "sub" ) ) && first && reg >= 0 ) {

		bool up = ins.name [ 0 ] == 'a';
		uint64_t current = 0;
		uint64_t step = from.address;

		if ( isa::starts ( ins.name, "addq" ) || isa::starts ( ins.name, "subq" ) ) {

			char text [ 16 ] = { };

			isa::operand_narrow ( ins, 0, text, 16 );
			step = static_cast < uint64_t > ( text [ 1 ] - '0' );

		}

		if ( ( from.immediate || isa::starts ( ins.name, "addq" ) || isa::starts ( ins.name, "subq" ) ) && isa::holding ( state, reg, current ) ) {

			isa::hold ( state, reg, ( up ? current + step : current - step ) & 0xFFFFFFFFull );

			return;

		}

	}

	if ( isa::starts ( ins.name, "cmp" ) || isa::starts ( ins.name, "tst" ) || isa::starts ( ins.name, "btst" ) )
		return;

	isa::forget ( state, reg );

}

bool cpus::m68k::opens ( const isa::description& cpu, const uint8_t* bytes, size_t size ) {

	if ( size < 4 )
		return false;

	if ( bytes [ 0 ] == 0x4E && ( bytes [ 1 ] & 0xF8 ) == 0x50 && ( bytes [ 2 ] & 0x80 ) )
		return true;

	return bytes [ 0 ] == 0x48 && bytes [ 1 ] == 0xE7;

}
