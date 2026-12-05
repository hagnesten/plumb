#include "cpus/tricore/hooks/hooks.h"
#include "cpus/tricore/table/table.h"
#include "isa/words/words.h"

const char* cpus::tricore::core_register_name ( int64_t address ) {

	int32_t low = 0;
	int32_t high = core_register_count - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		int64_t at = core_registers [ middle ].address;

		if ( at == address )
			return core_registers [ middle ].name;

		if ( at < address )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}

bool cpus::tricore::hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	uint64_t pc = out.address;
	int64_t p = 0;
	int64_t q = 0;
	int64_t r = 0;
	int64_t s = 0;
	int32_t width = 0;

	if ( isa::field ( out, 'p', p, width ) && isa::field ( out, 'q', q, width ) && isa::field ( out, 'r', r, width ) ) {

		if ( isa::field ( out, 's', s, width ) ) {

			int64_t offset = ( s << 14 ) | ( q << 10 ) | ( p << 6 ) | r;

			isa::set_field ( out, 'o', offset, 18 );
			isa::set_field ( out, 'x', ( offset & 0x3FFF ) | ( ( offset & 0x3C000 ) << 14 ), 64 );

		} else
			isa::set_field ( out, 'o', ( q << 10 ) | ( p << 6 ) | r, 16 );

	}

	int64_t low = 0;
	int64_t high = 0;

	if ( isa::field ( out, 'y', low, width ) && isa::field ( out, 'z', high, width ) ) {

		int64_t value = ( high << 16 ) | low;
		int32_t length = 0;

		while ( out.name [ length ] )
			length++;

		bool absolute = length > 1 && out.name [ length - 1 ] == 'a' && ( out.name [ 0 ] == 'j' || out.name [ 0 ] == 'c' || out.name [ 0 ] == 'f' );

		uint64_t target = absolute ? static_cast < uint64_t > ( ( ( value & 0xFFFFF ) << 1 ) | ( ( value & 0xF00000 ) << 8 ) ) : pc + static_cast < uint64_t > ( isa::sign_extend ( value, 24 ) * 2 );

		isa::set_field ( out, 'w', static_cast < int64_t > ( target & 0xFFFFFFFFull ), 64 );

	}

	int64_t bit = 0;
	int64_t part = 0;

	if ( isa::field ( out, 'n', bit, width ) ) {

		if ( isa::field ( out, 'm', part, width ) )
			isa::set_field ( out, 'k', ( bit << 4 ) | part, 5 );

		if ( isa::field ( out, 'v', part, width ) )
			isa::set_field ( out, 'w', static_cast < int64_t > ( ( pc + static_cast < uint64_t > ( ( part + bit * 16 ) * 2 ) ) & 0xFFFFFFFFull ), 64 );

	}

	int64_t displacement = 0;

	if ( isa::field ( out, 't', displacement, width ) ) {

		int64_t offset = width == 4 ? displacement : isa::sign_extend ( displacement, width );

		isa::set_field ( out, 'w', static_cast < int64_t > ( ( pc + static_cast < uint64_t > ( offset * 2 ) ) & 0xFFFFFFFFull ), 64 );

	}

	if ( isa::field ( out, 'u', displacement, width ) )
		isa::set_field ( out, 'w', static_cast < int64_t > ( ( pc + static_cast < uint64_t > ( ( displacement - 16 ) * 2 ) ) & 0xFFFFFFFFull ), 64 );

	return true;

}

bool cpus::tricore::print ( const isa::description& cpu, const isa::instruction& ins, int32_t variant, int64_t value, isa::text_line& out ) {

	if ( variant != 0 )
		return false;

	const char* name = core_register_name ( value );

	if ( name ) {

		out.put ( name );

		return true;

	}

	static const char digits [ ] = "0123456789abcdef";

	out.put ( L"$0x" );

	for ( int32_t shift = 12; shift >= 0; shift -= 4 )
		out.put ( static_cast < wchar_t > ( digits [ ( value >> shift ) & 15 ] ) );

	return true;

}

int32_t cpus::tricore::take_register ( const char*& at ) {

	if ( isa::take_text ( at, "%sp" ) )
		return 26;

	int32_t number = isa::take_reg ( at, "%d", 16 );

	if ( number >= 0 )
		return number;

	number = isa::take_reg ( at, "%a", 16 );

	return number >= 0 ? 16 + number : -1;

}

void cpus::tricore::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	if ( ins.control == isa::flow::CALL ) {

		for ( int32_t r = 0; r < 8; r++ )
			isa::forget ( state, r );

		for ( int32_t r = 18; r < 24; r++ )
			isa::forget ( state, r );

		return;

	}

	char text [ 160 ];

	isa::instruction_text ( ins, text, 160 );

	const char* at = text;

	while ( *at && *at != ' ' )
		at++;

	while ( *at == ' ' )
		at++;

	const char* operands = at;
	int32_t first = take_register ( at );
	uint64_t value = 0;
	int64_t number = 0;

	if ( isa::named ( ins, "ji" ) ) {

		if ( first >= 0 && state.form [ first ] == isa::held::ENTRY )
			isa::table_at ( out, state.where [ first ], state.size [ first ], 0, isa::POINTER_TABLE );
		else if ( first >= 0 && state.form [ first ] == isa::held::BASED )
			isa::table_at ( out, state.where [ first ], state.size [ first ] ? state.size [ first ] : 4, 0, isa::STUB_TABLE );

		return;

	}

	if ( first < 0 || !isa::take_text ( at, ", " ) )
		return;

	if ( isa::named ( ins, "movh.a" ) || isa::named ( ins, "movh" ) ) {

		if ( isa::take_value ( at, number ) )
			isa::hold ( state, first, ( static_cast < uint64_t > ( number ) << 16 ) & 0xFFFFFFFFull );
		else
			isa::forget ( state, first );

		return;

	}

	if ( isa::named ( ins, "lea" ) ) {

		const char* p = at;
		int32_t base_reg = -1;

		if ( isa::take_text ( p, "[" ) && ( base_reg = take_register ( p ) ) >= 0 && isa::take_text ( p, "]" ) && isa::holding ( state, base_reg, value ) ) {

			if ( !isa::take_value ( p, number ) )
				number = 0;

			isa::hold ( state, first, ( value + static_cast < uint64_t > ( number ) ) & 0xFFFFFFFFull );

		} else if ( isa::take_value ( at, number ) )
			isa::hold ( state, first, static_cast < uint64_t > ( number ) & 0xFFFFFFFFull );
		else
			isa::forget ( state, first );

		return;

	}

	if ( isa::named ( ins, "mov.aa" ) ) {

		int32_t from = take_register ( at );

		if ( from >= 0 )
			isa::copy_reg ( state, first, from );
		else
			isa::forget ( state, first );

		return;

	}

	if ( isa::named ( ins, "addsc.a" ) ) {

		int32_t base_reg = take_register ( at );

		if ( base_reg >= 0 && isa::holding ( state, base_reg, value ) ) {

			const char* p = at;

			while ( *p && *p != ',' )
				p++;

			p++;

			while ( *p && *p != ',' )
				p++;

			if ( *p == ',' )
				p += 2;

			isa::base_of ( state, first, value );
			state.size [ first ] = static_cast < uint8_t > ( isa::take_value ( p, number ) && number >= 0 && number < 4 ? 1 << number : 4 );

			return;

		}

		isa::forget ( state, first );

		return;

	}

	if ( isa::named ( ins, "ld.a" ) || isa::named ( ins, "ld.w" ) ) {

		const char* p = at;
		int32_t base_reg = -1;

		if ( isa::take_text ( p, "[" ) && ( base_reg = take_register ( p ) ) >= 0 && isa::take_text ( p, "]" ) && state.form [ base_reg ] == isa::held::BASED && ( !*p || *p == '0' ) ) {

			isa::entry_of ( state, first, state.where [ base_reg ], 4 );

			return;

		}

	}

	if ( operands [ 0 ] != '[' )
		isa::forget ( state, first );

}

bool cpus::tricore::opens ( const isa::description& cpu, const uint8_t* bytes, size_t size ) {

	return false;

}