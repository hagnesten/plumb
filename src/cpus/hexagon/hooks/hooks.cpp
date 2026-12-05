#include "cpus/hexagon/hooks/hooks.h"
#include "cpus/hexagon/table/table.h"
#include "isa/matcher/matcher.h"
#include "isa/printer/printer.h"

const isa::description* cpus::hexagon::sub_table ( int32_t group ) {

	const isa::description* groups [ 5 ] = { &sub_l1, &sub_l2, &sub_a, &sub_s1, &sub_s2 };

	return groups [ group ];

}

bool cpus::hexagon::sub_text ( const isa::description& table, uint32_t bits, uint64_t address, isa::instruction& ins, char* out, int32_t room ) {

	uint8_t pair [ 2 ] = { static_cast < uint8_t > ( bits & 0xFF ), static_cast < uint8_t > ( ( bits >> 8 ) & 0x1F ) };
	wchar_t wide [ 128 ];

	if ( !isa::decode ( table, pair, 2, address, ins ) )
		return false;

	isa::format_text ( ins, wide, 128 );

	int32_t n = 0;

	for ( int32_t i = 0; wide [ i ] && n < room - 1; i++ )
		out [ n++ ] = static_cast < char > ( wide [ i ] );

	out [ n ] = 0;

	return n > 0;

}

bool cpus::hexagon::duplex ( isa::instruction& out ) {

	static const uint8_t lows [ 15 ] = { 0, 1, 1, 2, 0, 1, 3, 4, 3, 3, 3, 4, 4, 4, 4 };
	static const uint8_t highs [ 15 ] = { 0, 0, 1, 2, 2, 2, 2, 2, 0, 1, 3, 3, 0, 1, 4 };

	uint32_t word = out.units [ 0 ];
	uint32_t kind = ( ( word >> 28 ) & 0xE ) | ( ( word >> 13 ) & 1 );

	if ( kind > 14 )
		return false;

	isa::instruction high;
	isa::instruction low;
	char high_text [ 96 ];
	char low_text [ 96 ];

	if ( !sub_text ( *sub_table ( highs [ kind ] ), ( word >> 16 ) & 0x1FFF, out.address, high, high_text, 96 ) )
		return false;

	if ( !sub_text ( *sub_table ( lows [ kind ] ), word & 0x1FFF, out.address, low, low_text, 96 ) )
		return false;

	int32_t cut = 0;

	while ( high_text [ cut ] && high_text [ cut ] != ' ' && high_text [ cut ] != '(' && cut < isa::name_room - 1 )
		cut++;

	char name [ isa::name_room ] = { };
	char rest [ isa::syntax_room ] = { };
	int32_t n = 0;

	for ( int32_t i = 0; i < cut; i++ )
		name [ i ] = high_text [ i ];

	for ( int32_t i = cut; high_text [ i ] && n < isa::syntax_room - 1; i++ )
		rest [ n++ ] = high_text [ i ];

	for ( const char* at = "; "; *at && n < isa::syntax_room - 1; at++ )
		rest [ n++ ] = *at;

	for ( int32_t i = 0; low_text [ i ] && n < isa::syntax_room - 1; i++ )
		rest [ n++ ] = low_text [ i ];

	rest [ n ] = 0;

	if ( !name [ 0 ] )
		return false;

	isa::set_text ( out.name, isa::name_room, name );
	isa::set_text ( out.syntax, isa::syntax_room, rest );
	out.fields = 0;

	const isa::instruction& moving = low.control != isa::flow::NONE ? low : high;

	out.control = moving.control;
	out.conditional = moving.conditional;
	out.writes = high.writes || low.writes;

	return true;

}

bool cpus::hexagon::hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	uint32_t word = out.units [ 0 ];

	if ( ( ( word >> 14 ) & 3 ) == 0 )
		return out.row == cpu.count - 1 && duplex ( out );

	int64_t raw = 0;
	int32_t width = 0;
	bool extended = false;
	int64_t extension = 0;

	if ( cpu.mode > 0 ) {

		uint32_t prior = bytes [ -4 ] | ( bytes [ -3 ] << 8 ) | ( bytes [ -2 ] << 16 ) | ( static_cast < uint32_t > ( bytes [ -1 ] ) << 24 );

		if ( ( prior >> 28 ) == 0 && ( ( prior >> 14 ) & 3 ) != 0 ) {

			extended = true;
			extension = static_cast < int64_t > ( ( ( ( prior >> 16 ) & 0xFFFull ) << 20 ) | ( ( prior & 0x3FFFull ) << 6 ) );
			extend ( out, extension );

		}

	}

	int64_t fresh = 0;
	int32_t fresh_width = 0;

	if ( isa::field ( out, 'n', fresh, fresh_width ) ) {

		int64_t producer = fresh;
		int32_t distance = static_cast < int32_t > ( ( fresh >> 1 ) & 3 );
		int32_t seen = 0;

		for ( int32_t k = 1; distance && k <= static_cast < int32_t > ( cpu.mode ); k++ ) {

			const uint8_t* at = bytes - 4 * k;
			uint32_t word_back = at [ 0 ] | ( at [ 1 ] << 8 ) | ( at [ 2 ] << 16 ) | ( static_cast < uint32_t > ( at [ 3 ] ) << 24 );

			if ( ( word_back >> 28 ) == 0 )
				continue;

			if ( ++seen == distance ) {

				producer = word_back & 31;

				break;

			}

		}

		isa::set_field ( out, 'y', producer, 5 );

	}

	if ( isa::field ( out, 't', raw, width ) ) {

		uint64_t start = out.address - 4ull * cpu.mode;
		int64_t offset = extended ? isa::sign_extend ( extension | ( ( raw << 2 ) & 0x3F ), 32 ) : isa::sign_extend ( raw, width ) * 4;
		uint64_t target = ( start + static_cast < uint64_t > ( offset ) ) & 0xFFFFFFFFull;

		isa::set_field ( out, 'w', static_cast < int64_t > ( target ), 64 );

	}

	uint32_t group = word >> 21;

	if ( ( group == 0x294 || group == 0x29A || group == 0x29B ) && ( ( word >> 16 ) & 31 ) == 31 )
		out.control = isa::flow::RETURN;

	return true;

}

void cpus::hexagon::extend ( isa::instruction& out, int64_t extension ) {

	int64_t raw = 0;
	int32_t width = 0;

	if ( !isa::field ( out, 'e', raw, width ) )
		return;

	char* text = out.syntax;
	int32_t at = -1;
	int32_t end = -1;

	for ( int32_t i = 0; text [ i ]; i++ ) {

		if ( text [ i ] != '%' || ( text [ i + 1 ] != 'i' && text [ i + 1 ] != 'u' ) )
			continue;

		int32_t k = i + 2;

		while ( text [ k ] >= '0' && text [ k ] <= '9' )
			k++;

		if ( text [ k ] == 'e' ) {

			at = i;
			end = k + 1;

			break;

		}

	}

	if ( at < 0 )
		return;

	int32_t start = at;
	const char* replacement = "#%ie";

	if ( start >= 4 && text [ start - 4 ] == 'g' && text [ start - 3 ] == 'p' && text [ start - 2 ] == '+' && text [ start - 1 ] == '#' ) {

		start -= 4;
		replacement = "##%ie";

	}

	char rebuilt [ isa::syntax_room ] = { };
	int32_t n = 0;

	for ( int32_t i = 0; i < start && n < isa::syntax_room - 1; i++ )
		rebuilt [ n++ ] = text [ i ];

	for ( const char* piece = replacement; *piece && n < isa::syntax_room - 1; piece++ )
		rebuilt [ n++ ] = *piece;

	for ( int32_t i = end; text [ i ] && n < isa::syntax_room - 1; i++ )
		rebuilt [ n++ ] = text [ i ];

	isa::set_text ( out.syntax, isa::syntax_room, rebuilt );
	isa::set_field ( out, 'e', isa::sign_extend ( extension | ( raw & 0x3F ), 32 ), 32 );

}

bool cpus::hexagon::take ( const char*& at, const char* text ) {

	const char* p = at;

	while ( *text ) {

		if ( *p != *text )
			return false;

		p++;
		text++;

	}

	at = p;

	return true;

}

int32_t cpus::hexagon::take_register ( const char*& at ) {

	if ( at [ 0 ] != 'r' || at [ 1 ] < '0' || at [ 1 ] > '9' )
		return -1;

	int32_t number = 0;
	const char* p = at + 1;

	while ( *p >= '0' && *p <= '9' )
		number = number * 10 + ( *p++ - '0' );

	if ( *p == ':' || number > 31 )
		return -1;

	at = p;

	return number;

}

bool cpus::hexagon::take_number ( const char*& at, int64_t& value ) {

	const char* p = at;
	bool negative = false;

	while ( *p == '#' )
		p++;

	if ( *p == '-' ) {

		negative = true;
		p++;

	}

	if ( *p < '0' || *p > '9' )
		return false;

	int64_t number = 0;

	while ( *p >= '0' && *p <= '9' )
		number = number * 10 + ( *p++ - '0' );

	value = negative ? -number : number;
	at = p;

	return true;

}

void cpus::hexagon::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	if ( ins.control == isa::flow::CALL ) {

		for ( int32_t r = 0; r < 16; r++ )
			isa::forget ( state, r );

		isa::forget ( state, 28 );
		isa::forget ( state, 31 );

		return;

	}

	wchar_t wide [ 128 ];
	char text [ 128 ] = { };

	isa::format_text ( ins, wide, 128 );

	for ( int32_t i = 0; i < 127 && wide [ i ]; i++ )
		text [ i ] = static_cast < char > ( wide [ i ] );

	const char* at = text;

	if ( take ( at, "jumpr " ) ) {

		int32_t reg = take_register ( at );

		if ( reg >= 0 && state.form [ reg ] == isa::held::ENTRY ) {

			isa::table_at ( out, state.where [ reg ], state.size [ reg ], 0, isa::POINTER_TABLE );

			if ( state.value [ reg ] ) {

				out.anchor = state.value [ reg ];
				out.sign = true;

			}

		}

		return;

	}

	int32_t target = take_register ( at );

	if ( target < 0 ) {

		if ( text [ 0 ] == 'r' && text [ 1 ] >= '0' && text [ 1 ] <= '9' ) {

			int32_t high = 0;
			const char* p = text + 1;

			while ( *p >= '0' && *p <= '9' )
				high = high * 10 + ( *p++ - '0' );

			if ( high < 32 ) {

				isa::forget ( state, high );
				isa::forget ( state, high - 1 );

			}

		}

		return;

	}

	if ( !take ( at, " = " ) ) {

		isa::forget ( state, target );

		return;

	}

	int64_t number = 0;
	const char* rest = at;

	if ( *rest == '#' && take_number ( rest, number ) && !*rest ) {

		isa::hold ( state, target, static_cast < uint64_t > ( number ) & 0xFFFFFFFFull );

		return;

	}

	rest = at;

	if ( take ( rest, "add(pc,##" ) && take_number ( rest, number ) && take ( rest, ")" ) ) {

		uint64_t packet = ins.address - 4ull * cpu.mode;

		isa::hold ( state, target, ( packet + static_cast < uint64_t > ( number ) ) & 0xFFFFFFFFull );

		return;

	}

	rest = at;

	if ( take ( rest, "memw(" ) ) {

		int32_t base_reg = take_register ( rest );
		uint64_t base = 0;

		if ( base_reg >= 0 && take ( rest, "+" ) && take_register ( rest ) >= 0 && take ( rest, "<<#2)" ) && isa::holding ( state, base_reg, base ) ) {

			isa::entry_of ( state, target, base, 4 );

			return;

		}

	}

	rest = at;

	if ( take ( rest, "add(" ) ) {

		int32_t one = take_register ( rest );
		int32_t two = take ( rest, "," ) ? take_register ( rest ) : -1;
		uint64_t anchor = 0;

		if ( one >= 0 && two >= 0 && take ( rest, ")" ) ) {

			int32_t entry = state.form [ one ] == isa::held::ENTRY ? one : ( state.form [ two ] == isa::held::ENTRY ? two : -1 );
			int32_t other = entry == one ? two : one;

			if ( entry >= 0 && isa::holding ( state, other, anchor ) ) {

				uint64_t where = state.where [ entry ];
				uint8_t size = state.size [ entry ];

				isa::entry_of ( state, target, where, size );
				state.value [ target ] = anchor;

				return;

			}

		}

	}

	isa::forget ( state, target );

}

bool cpus::hexagon::opens ( const isa::description& cpu, const uint8_t* bytes, size_t size ) {

	if ( size < 4 )
		return false;

	uint32_t word = bytes [ 0 ] | ( bytes [ 1 ] << 8 ) | ( bytes [ 2 ] << 16 ) | ( static_cast < uint32_t > ( bytes [ 3 ] ) << 24 );

	return ( word & 0xFFFF3800 ) == 0xA09D0000 && ( word & 0xC000 );

}

const isa::description* cpus::hexagon::variant ( const isa::description& cpu, uint8_t state ) {

	const isa::description* slots [ 4 ] = { &hexagon::cpu, &second, &third, &fourth };

	return slots [ state & 3 ];

}

uint8_t cpus::hexagon::advance ( const isa::description& cpu, const isa::instruction& ins, uint8_t state ) {

	if ( ( ( ins.units [ 0 ] >> 14 ) & 3 ) == 3 )
		return 0;

	return static_cast < uint8_t > ( ( state & 3 ) < 3 ? ( state & 3 ) + 1 : 3 );

}