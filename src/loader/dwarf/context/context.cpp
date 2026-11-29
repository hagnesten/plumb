#include "loader/dwarf/context/context.h"
#include "base/utf8/utf8.h"

int32_t loader::dwarf::unit_of ( const context& state, int32_t die ) {

	int32_t low = 0;
	int32_t high = state.units.count ( );

	while ( low < high ) {

		int32_t middle = low + ( high - low ) / 2;

		if ( state.units [ static_cast < size_t > ( middle ) ].first_die <= die )
			low = middle + 1;
		else
			high = middle;

	}

	if ( !low )
		return -1;

	const unit& owner = state.units [ static_cast < size_t > ( low - 1 ) ];

	return die >= owner.first_die && die < owner.first_die + owner.die_count ? low - 1 : -1;

}

int32_t loader::dwarf::die_at ( const context& state, uint64_t key ) {

	size_t low = 0;
	size_t high = state.die_keys.size ( );

	while ( low < high ) {

		size_t middle = low + ( high - low ) / 2;

		if ( state.die_keys [ middle ] < key )
			low = middle + 1;
		else
			high = middle;

	}

	if ( low < state.die_keys.size ( ) && state.die_keys [ low ] == key )
		return static_cast < int32_t > ( low );

	return -1;

}

uint32_t loader::dwarf::tag_of ( const context& state, int32_t die ) {

	if ( die < 0 || die >= state.die_abbrevs.count ( ) )
		return 0;

	return state.abbrevs [ state.die_abbrevs [ static_cast < size_t > ( die ) ] ].tag;

}

int32_t loader::dwarf::parent_of ( const context& state, int32_t die ) {

	if ( die < 0 || die >= state.die_parents.count ( ) )
		return -1;

	return state.die_parents [ static_cast < size_t > ( die ) ];

}

int32_t loader::dwarf::child_after ( const context& state, int32_t parent, int32_t after ) {

	if ( parent < 0 || after < parent )
		return -1;

	int32_t total = state.die_parents.count ( );

	for ( int32_t j = after + 1; j < total; j++ ) {

		int32_t owner = state.die_parents [ static_cast < size_t > ( j ) ];

		if ( owner < parent )
			return -1;

		if ( owner == parent )
			return j;

	}

	return -1;

}

void loader::dwarf::append_text ( base::list < wchar_t >& out, const wchar_t* text ) {

	for ( ; text && *text; text++ )
		out.push ( *text );

}

void loader::dwarf::append_utf8 ( base::list < wchar_t >& out, const uint8_t* text, uint64_t length ) {

	if ( !text || !length )
		return;

	if ( length > string_limit )
		length = string_limit;

	bool plain = true;

	for ( uint64_t i = 0; i < length && plain; i++ )
		plain = text [ i ] < 0x80;

	if ( plain ) {

		size_t start = out.size ( );

		out.resize ( start + static_cast < size_t > ( length ) );

		for ( uint64_t i = 0; i < length; i++ )
			out [ start + static_cast < size_t > ( i ) ] = static_cast < wchar_t > ( text [ i ] );

		return;

	}

	size_t start = out.size ( );
	int32_t count = static_cast < int32_t > ( length );

	out.resize ( start + static_cast < size_t > ( length ) * 2 );

	int32_t made = base::wide_from_utf8 ( reinterpret_cast < const char* > ( text ), count, out.data ( ) + start, count * 2 );

	out.resize ( start + static_cast < size_t > ( made ) );

}

void loader::dwarf::append_number ( base::list < wchar_t >& out, uint64_t value ) {

	wchar_t digits [ 24 ];
	int32_t count = 0;

	do {

		digits [ count++ ] = static_cast < wchar_t > ( L'0' + value % 10 );
		value /= 10;

	} while ( value );

	while ( count )
		out.push ( digits [ --count ] );

}

void loader::dwarf::finish_text ( base::list < wchar_t >& buffer, base::text& out ) {

	buffer.push ( 0 );
	out.set ( buffer.data ( ) );
	buffer.pop ( );

}

void loader::dwarf::make_text ( context& state, const uint8_t* text, uint64_t length, base::text& out ) {

	state.scratch.clear ( );
	append_utf8 ( state.scratch, text, length );
	finish_text ( state.scratch, out );

}

void loader::dwarf::problem ( context& state, const wchar_t* text, uint64_t offset ) {

	if ( !state.out || state.out->problems.count ( ) >= state.settings.problem_limit )
		return;

	base::list < wchar_t > line;
	wchar_t digits [ 20 ];
	int32_t count = 0;

	append_text ( line, text );
	append_text ( line, L" at 0x" );

	do {

		uint32_t nibble = static_cast < uint32_t > ( offset & 15 );

		digits [ count++ ] = static_cast < wchar_t > ( nibble < 10 ? L'0' + nibble : L'a' + nibble - 10 );
		offset >>= 4;

	} while ( offset && count < 16 );

	while ( count )
		line.push ( digits [ --count ] );

	base::text& made = state.out->problems.emplace ( );

	finish_text ( line, made );

}

bool loader::dwarf::tombstone ( const context& state, const unit& owner, uint64_t address ) {

	uint64_t mask = owner.shape.address_size >= 8 ? ~0ull : ( 1ull << ( owner.shape.address_size * 8 ) ) - 1;

	if ( address >= mask - 1 )
		return true;

	return address == 0 && state.settings.dead_zero;

}
