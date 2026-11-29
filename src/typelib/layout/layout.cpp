#include "typelib/layout/layout.h"

int64_t typelib::round_up ( int64_t value, int64_t step ) {

	if ( step <= 1 )
		return value;

	int64_t left = value % step;

	return left ? value + step - left : value;

}

int32_t typelib::member_alignment ( const store& db, const field_entry& item, int32_t pack, bool packed ) {

	int32_t natural = db.align_of ( item.type );
	int32_t effective = natural;

	if ( packed || ( item.flags & FIELD_PACKED ) )
		effective = 1;
	else if ( pack > 0 && pack < natural )
		effective = pack;

	if ( db.info.msvc ) {

		int32_t required = db.required_of ( item.type );

		if ( required > effective )
			effective = required;

	}

	if ( item.align > effective )
		effective = item.align;

	return effective > 0 ? effective : 1;

}

void typelib::layout_field_msvc ( const store& db, field_entry& item, layout_state& state, int32_t pack, bool packed, bool unified ) {

	int64_t size = db.size_of ( item.type );
	int32_t align = member_alignment ( db, item, pack, packed );

	if ( !( item.flags & FIELD_BITFIELD ) ) {

		if ( state.unit_open ) {

			state.bits = ( state.unit_start + state.unit_size ) * 8;
			state.unit_open = false;

		}

		if ( unified ) {

			int32_t shape = db.strip ( item.type );

			if ( size == 0 && shape >= 0 && db.types [ static_cast < size_t > ( shape ) ].kind == type_kind::ARRAY && db.types [ static_cast < size_t > ( shape ) ].length <= 0 )
				size = db.size_of ( db.types [ static_cast < size_t > ( shape ) ].target );

			item.offset = 0;

			if ( size > state.size )
				state.size = size;

		} else {

			int64_t offset = round_up ( ( state.bits + 7 ) / 8, align );

			item.offset = offset;
			state.bits = ( offset + size ) * 8;

		}

		if ( align > state.align )
			state.align = align;

		return;

	}

	int32_t width = item.width;

	if ( width > size * 8 )
		width = static_cast < int32_t > ( size * 8 );

	if ( width <= 0 ) {

		if ( state.unit_open ) {

			state.bits = ( state.unit_start + state.unit_size ) * 8;
			state.unit_open = false;

		}

		item.offset = ( state.bits + 7 ) / 8;
		item.bit = 0;

		return;

	}

	if ( unified ) {

		item.offset = 0;
		item.bit = 0;

		if ( size > state.size )
			state.size = size;

		if ( align > state.align )
			state.align = align;

		return;

	}

	if ( state.unit_open && state.unit_size == size && state.unit_used + width <= size * 8 ) {

		item.offset = state.unit_start;
		item.bit = state.unit_used;
		state.unit_used += width;

	} else {

		if ( state.unit_open )
			state.bits = ( state.unit_start + state.unit_size ) * 8;

		int64_t offset = round_up ( ( state.bits + 7 ) / 8, align );

		state.unit_open = true;
		state.unit_start = offset;
		state.unit_size = size;
		state.unit_used = width;
		item.offset = offset;
		item.bit = 0;
		state.bits = ( offset + size ) * 8;

	}

	if ( align > state.align )
		state.align = align;

}

void typelib::layout_field_sysv ( const store& db, field_entry& item, layout_state& state, int32_t pack, bool packed, bool unified ) {

	int64_t size = db.size_of ( item.type );
	int32_t align = member_alignment ( db, item, pack, packed );

	if ( !( item.flags & FIELD_BITFIELD ) ) {

		if ( unified ) {

			item.offset = 0;

			if ( size > state.size )
				state.size = size;

		} else {

			int64_t offset = round_up ( ( state.bits + 7 ) / 8, align );

			item.offset = offset;
			state.bits = ( offset + size ) * 8;

		}

		if ( align > state.align )
			state.align = align;

		return;

	}

	int32_t width = item.width;

	if ( width > size * 8 )
		width = static_cast < int32_t > ( size * 8 );

	if ( width <= 0 ) {

		int32_t natural = db.align_of ( item.type );

		if ( pack > 0 && pack < natural )
			natural = pack;

		state.bits = round_up ( state.bits, static_cast < int64_t > ( natural ) * 8 );
		item.offset = state.bits / 8;
		item.bit = 0;

		return;

	}

	if ( unified ) {

		item.offset = 0;
		item.bit = 0;

		if ( size > state.size )
			state.size = size;

		if ( item.name && align > state.align )
			state.align = align;

		return;

	}

	if ( !packed && !( item.flags & FIELD_PACKED ) ) {

		int64_t unit_bits = static_cast < int64_t > ( align ) * 8;

		if ( ( state.bits % unit_bits ) + width > size * 8 )
			state.bits = round_up ( state.bits, unit_bits );

	}

	int64_t unit_start = size > 0 ? ( state.bits / ( size * 8 ) ) * size : state.bits / 8;

	if ( state.bits + width > ( unit_start + size ) * 8 )
		unit_start = state.bits / 8;

	item.offset = unit_start;
	item.bit = static_cast < int32_t > ( state.bits - unit_start * 8 );
	state.bits += width;

	if ( item.name && align > state.align )
		state.align = align;

}

void typelib::layout_record ( store& db, int32_t type ) {

	if ( type < 0 || type >= db.types.count ( ) )
		return;

	type_entry& entry = db.types [ static_cast < size_t > ( type ) ];
	bool unified = entry.kind == type_kind::UNIFIED;
	bool packed = ( entry.flags & TYPE_PACKED ) != 0;
	int32_t pack = entry.pack;
	layout_state state;

	for ( int32_t i = 0; i < entry.count; i++ ) {

		field_entry& item = db.fields [ static_cast < size_t > ( entry.first + i ) ];
		int32_t base = db.strip ( item.type );

		if ( base >= 0 && db.types [ static_cast < size_t > ( base ) ].kind == type_kind::ARRAY && db.types [ static_cast < size_t > ( base ) ].length <= 0 )
			state.flexible = true;

		if ( db.info.msvc )
			layout_field_msvc ( db, item, state, pack, packed, unified );
		else
			layout_field_sysv ( db, item, state, pack, packed, unified );

	}

	if ( state.unit_open )
		state.bits = ( state.unit_start + state.unit_size ) * 8;

	int64_t size = unified ? state.size : ( state.bits + 7 ) / 8;
	int32_t align = state.align;

	if ( entry.required > align )
		align = entry.required;

	entry.size = round_up ( size, align );
	entry.align = align;

	if ( state.flexible )
		entry.flags |= TYPE_FLEXIBLE;

}

void typelib::layout_enum ( store& db, int32_t type, int64_t low, int64_t high, bool packed ) {

	if ( type < 0 || type >= db.types.count ( ) )
		return;

	int32_t chosen = -1;

	if ( db.types [ static_cast < size_t > ( type ) ].flags & TYPE_FIXED_ENUM )
		chosen = db.types [ static_cast < size_t > ( type ) ].target;
	else if ( db.info.msvc )
		chosen = db.builtin ( basic::PLAIN_INT );
	else if ( packed ) {

		if ( low >= 0 && high <= 0xFF )
			chosen = db.builtin ( basic::UNSIGNED_CHAR );
		else if ( low >= -128 && high <= 127 )
			chosen = db.builtin ( basic::SIGNED_CHAR );
		else if ( low >= 0 && high <= 0xFFFF )
			chosen = db.builtin ( basic::UNSIGNED_SHORT );
		else if ( low >= -32768 && high <= 32767 )
			chosen = db.builtin ( basic::SHORT_INT );
		else if ( low >= 0 && high <= 0xFFFFFFFFll )
			chosen = db.builtin ( basic::UNSIGNED_INT );
		else if ( low >= -0x80000000ll && high <= 0x7FFFFFFFll )
			chosen = db.builtin ( basic::PLAIN_INT );
		else
			chosen = db.builtin ( low >= 0 ? basic::UNSIGNED_LONG : basic::LONG_INT );

	} else if ( low < 0 )
		chosen = db.builtin ( low >= -0x80000000ll && high <= 0x7FFFFFFFll ? basic::PLAIN_INT : basic::LONG_INT );
	else
		chosen = db.builtin ( high <= 0xFFFFFFFFll ? basic::UNSIGNED_INT : basic::UNSIGNED_LONG );

	type_entry& entry = db.types [ static_cast < size_t > ( type ) ];

	entry.target = chosen;
	entry.size = db.size_of ( chosen );
	entry.align = db.align_of ( chosen );
	entry.flags |= TYPE_COMPLETE;

}
