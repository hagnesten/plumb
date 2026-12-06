#include "fitting/snapshots/snapshots.h"
#include "fitting/guess/guess.h"

bool fitting::take_snapshot ( snapshot_timeline& line, const gauge::source& from, uint64_t address, int32_t length, int32_t class_index, const wchar_t* label, double time ) {

	if ( !from.read || length <= 0 || length > snapshot_bytes_limit || line.items.count ( ) >= snapshot_limit )
		return false;

	snapshot_item item;

	item.bytes.resize ( static_cast < size_t > ( length ) );

	if ( !from.read ( from.context, address, item.bytes.data ( ), static_cast < size_t > ( length ) ) )
		return false;

	item.address = address;
	item.class_index = class_index;
	item.time = time;
	item.label.set ( label );
	line.items.push ( item );

	return true;

}

uint32_t fitting::read_word ( const base::list < uint8_t >& bytes, int32_t offset ) {

	uint32_t value = 0;

	for ( int32_t i = 0; i < 4; i++ )
		value |= static_cast < uint32_t > ( bytes [ static_cast < size_t > ( offset + i ) ] ) << ( i * 8 );

	return value;

}

uint64_t fitting::read_quad ( const base::list < uint8_t >& bytes, int32_t offset ) {

	return static_cast < uint64_t > ( read_word ( bytes, offset ) ) | ( static_cast < uint64_t > ( read_word ( bytes, offset + 4 ) ) << 32 );

}

float fitting::float_from_bits ( uint32_t bits ) {

	float value;

	__builtin_memcpy ( &value, &bits, 4 );

	return value;

}

bool fitting::float_pair ( uint32_t a, uint32_t b ) {

	return ( a || b ) && ( !a || plausible_float ( a ) ) && ( !b || plausible_float ( b ) );

}

bool fitting::plausible_pointer ( uint64_t value ) {

	return value >= 0x100000000ull && value < 0x00007FFFFFFFFFFFull && ( value & 3 ) == 0;

}

int32_t fitting::bit_count ( uint32_t value ) {

	int32_t bits = 0;

	for ( ; value; value &= value - 1 )
		bits++;

	return bits;

}

void fitting::name_change ( field_change& item ) {

	base::writer name;
	const wchar_t* stem = L"value";

	if ( item.type == kind::FLOAT )
		stem = L"float";
	else if ( item.type == kind::POINTER )
		stem = L"pointer";
	else if ( item.type == kind::HEX32 )
		stem = L"flags";
	else if ( item.downs && !item.ups )
		stem = L"count_down";
	else if ( item.ups && !item.downs )
		stem = L"count_up";

	name.add ( stem ).add ( L"_" ).hex ( static_cast < uint64_t > ( item.offset ) );
	item.name.set ( name.text ( ) );

}

void fitting::diff_timeline ( const snapshot_timeline& line, int32_t first, int32_t last, base::list < field_change >& out ) {

	out.clear ( );

	if ( first < 0 || last >= line.items.count ( ) || first >= last )
		return;

	const snapshot_item& start = line.items [ static_cast < size_t > ( first ) ];
	const snapshot_item& end = line.items [ static_cast < size_t > ( last ) ];
	int32_t length = start.bytes.count ( ) < end.bytes.count ( ) ? start.bytes.count ( ) : end.bytes.count ( );

	for ( int32_t offset = 0; offset + 4 <= length; offset += 4 ) {

		field_change item;
		uint32_t flip_union = 0;
		int32_t flip_widest = 0;
		uint32_t first_after = 0;
		bool large = false;

		item.offset = offset;

		for ( int32_t s = first + 1; s <= last; s++ ) {

			uint32_t a = read_word ( line.items [ static_cast < size_t > ( s - 1 ) ].bytes, offset );
			uint32_t b = read_word ( line.items [ static_cast < size_t > ( s ) ].bytes, offset );

			if ( a == b )
				continue;

			if ( !item.steps )
				first_after = b;

			item.steps++;
			flip_union |= a ^ b;
			flip_widest = flip_widest > bit_count ( a ^ b ) ? flip_widest : bit_count ( a ^ b );
			large = large || a > 0xFF || b > 0xFF;

			bool rises = float_pair ( a, b ) ? float_from_bits ( b ) > float_from_bits ( a ) : static_cast < int32_t > ( b ) > static_cast < int32_t > ( a );

			if ( rises )
				item.ups++;
			else
				item.downs++;

		}

		if ( !item.steps )
			continue;

		uint32_t a = read_word ( start.bytes, offset );
		uint32_t b = read_word ( end.bytes, offset );
		bool eight = ( offset & 7 ) == 0 && offset + 8 <= length;
		uint64_t qa = eight ? read_quad ( start.bytes, offset ) : 0;
		uint64_t qb = eight ? read_quad ( end.bytes, offset ) : 0;

		if ( eight && plausible_pointer ( qa ) && plausible_pointer ( qb ) ) {

			item.size = 8;
			item.type = kind::POINTER;
			item.before = qa;
			item.after = qb;
			item.hint.set ( L"changes to another address, so it points at something that moves" );
			name_change ( item );
			out.push ( item );

			offset += 4;

			continue;

		}

		item.before = a;
		item.after = a == b ? first_after : b;

		if ( float_pair ( a, b ) ) {

			item.type = kind::FLOAT;
			item.hint.set ( item.ups && !item.downs ? L"float that only grows, like a position, timer or score" : ( item.downs && !item.ups ? L"float that only shrinks, like a cooldown or health bar" : L"float that moves both ways, like a position or velocity" ) );

		} else if ( flip_widest <= 2 && flip_union > 0xF && large ) {

			item.type = kind::HEX32;
			item.hint.set ( L"a few bits flip, which looks like flags" );

		} else {

			item.type = kind::INT32;

			if ( item.downs && !item.ups )
				item.hint.set ( static_cast < int32_t > ( b ) >= 0 && static_cast < int32_t > ( a ) < 100000 ? L"counts down, like health, ammo or a timer" : L"only decreases" );
			else if ( item.ups && !item.downs )
				item.hint.set ( L"counts up, like gold, score, experience or a frame counter" );
			else
				item.hint.set ( L"goes up and down, like a state or an index" );

		}

		name_change ( item );
		out.push ( item );

	}

}

void fitting::describe_change ( const field_change& item, base::writer& before, base::writer& after, base::writer& delta ) {

	if ( item.type == kind::FLOAT ) {

		float a = float_from_bits ( static_cast < uint32_t > ( item.before ) );
		float b = float_from_bits ( static_cast < uint32_t > ( item.after ) );

		before.fixed ( a, 3 );
		after.fixed ( b, 3 );

		if ( b - a >= 0.0f )
			delta.add ( L"+" );

		delta.fixed ( b - a, 3 );

	} else if ( item.type == kind::POINTER ) {

		before.add ( L"0x" ).hex ( item.before );
		after.add ( L"0x" ).hex ( item.after );

	} else if ( item.type == kind::HEX32 ) {

		before.add ( L"0x" ).hex ( item.before, 8 );
		after.add ( L"0x" ).hex ( item.after, 8 );
		delta.add ( L"^ 0x" ).hex ( ( item.before ^ item.after ) & 0xFFFFFFFFull );

	} else {

		int32_t a = static_cast < int32_t > ( static_cast < uint32_t > ( item.before ) );
		int32_t b = static_cast < int32_t > ( static_cast < uint32_t > ( item.after ) );

		before.number ( a );
		after.number ( b );

		if ( b >= a )
			delta.add ( L"+" );

		delta.number ( b - a );

	}

}

bool fitting::apply_changes ( model& m, int32_t class_index, const base::list < field_change >& changes, int32_t pointer_size ) {

	if ( class_index < 0 || class_index >= m.classes.count ( ) )
		return false;

	bool any = false;

	for ( const field_change& item : changes ) {

		int32_t at = node_at_offset ( m, class_index, item.offset, pointer_size );

		if ( at < 0 || !retype ( m, class_index, at, item.type, pointer_size ) )
			continue;

		int32_t placed = node_at_offset ( m, class_index, item.offset, pointer_size );

		if ( placed < 0 || node_offset ( m, class_index, placed, pointer_size ) != item.offset )
			continue;

		klass& owner = m.classes [ static_cast < size_t > ( class_index ) ];

		owner.nodes [ static_cast < size_t > ( placed ) ].name.set ( item.name.get ( ) );
		owner.nodes [ static_cast < size_t > ( placed ) ].comment.set ( item.hint.get ( ) );
		any = true;

	}

	return any;

}