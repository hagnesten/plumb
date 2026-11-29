#include "loader/clr/metadata/metadata.h"
#include "loader/binary/binary.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"

const loader::clr::coded_family loader::clr::families [ 13 ] = {
	{ 2, 3, { 0x02, 0x01, 0x1B } },
	{ 2, 3, { 0x04, 0x08, 0x17 } },
	{ 5, 22, { 0x06, 0x04, 0x01, 0x02, 0x08, 0x09, 0x0A, 0x00, 0x0E, 0x17, 0x14, 0x11, 0x1A, 0x1B, 0x20, 0x23, 0x26, 0x27, 0x28, 0x2A, 0x2C, 0x2B } },
	{ 1, 2, { 0x04, 0x08 } },
	{ 2, 3, { 0x02, 0x06, 0x20 } },
	{ 3, 5, { 0x02, 0x01, 0x1A, 0x06, 0x1B } },
	{ 1, 2, { 0x14, 0x17 } },
	{ 1, 2, { 0x06, 0x0A } },
	{ 1, 2, { 0x04, 0x06 } },
	{ 2, 3, { 0x26, 0x23, 0x27 } },
	{ 3, 5, { 0xFF, 0xFF, 0x06, 0x0A, 0xFF } },
	{ 2, 4, { 0x00, 0x1A, 0x23, 0x01 } },
	{ 1, 2, { 0x02, 0x06 } },
};

const uint8_t loader::clr::schema [ table_count ] [ 10 ] = {
	{ HALF, NAME, GUIDS, GUIDS, GUIDS },
	{ CODED | 11, NAME, NAME },
	{ FULL, NAME, NAME, CODED | 0, INDEX | 0x04, INDEX | 0x06 },
	{ INDEX | 0x04 },
	{ HALF, NAME, BLOBS },
	{ INDEX | 0x06 },
	{ FULL, HALF, HALF, NAME, BLOBS, INDEX | 0x08 },
	{ INDEX | 0x08 },
	{ HALF, HALF, NAME },
	{ INDEX | 0x02, CODED | 0 },
	{ CODED | 5, NAME, BLOBS },
	{ HALF, CODED | 1, BLOBS },
	{ CODED | 2, CODED | 10, BLOBS },
	{ CODED | 3, BLOBS },
	{ HALF, CODED | 4, BLOBS },
	{ HALF, FULL, INDEX | 0x02 },
	{ FULL, INDEX | 0x04 },
	{ BLOBS },
	{ INDEX | 0x02, INDEX | 0x14 },
	{ INDEX | 0x14 },
	{ HALF, NAME, CODED | 0 },
	{ INDEX | 0x02, INDEX | 0x17 },
	{ INDEX | 0x17 },
	{ HALF, NAME, BLOBS },
	{ HALF, INDEX | 0x06, CODED | 6 },
	{ INDEX | 0x02, CODED | 7, CODED | 7 },
	{ NAME },
	{ BLOBS },
	{ HALF, CODED | 8, NAME, INDEX | 0x1A },
	{ FULL, INDEX | 0x04 },
	{ FULL, FULL },
	{ FULL },
	{ FULL, HALF, HALF, HALF, HALF, FULL, BLOBS, NAME, NAME },
	{ FULL },
	{ FULL, FULL, FULL },
	{ HALF, HALF, HALF, HALF, FULL, BLOBS, NAME, NAME, BLOBS },
	{ FULL, INDEX | 0x23 },
	{ FULL, FULL, FULL, INDEX | 0x23 },
	{ FULL, NAME, BLOBS },
	{ FULL, FULL, NAME, NAME, CODED | 9 },
	{ FULL, FULL, NAME, CODED | 9 },
	{ INDEX | 0x02, INDEX | 0x02 },
	{ HALF, HALF, CODED | 12, NAME },
	{ CODED | 7, BLOBS },
	{ INDEX | 0x2A, CODED | 0 },
};

uint32_t loader::clr::compressed ( const uint8_t*& at, const uint8_t* end, bool& ok ) {

	if ( at >= end ) {

		ok = false;

		return 0;

	}

	uint8_t first = at [ 0 ];

	if ( !( first & 0x80 ) ) {

		at++;

		return first;

	}

	if ( ( first & 0xC0 ) == 0x80 ) {

		if ( end - at < 2 ) {

			ok = false;

			return 0;

		}

		uint32_t value = ( static_cast < uint32_t > ( first & 0x3F ) << 8 ) | at [ 1 ];

		at += 2;

		return value;

	}

	if ( ( first & 0xE0 ) == 0xC0 && end - at >= 4 ) {

		uint32_t value = ( static_cast < uint32_t > ( first & 0x1F ) << 24 ) | ( static_cast < uint32_t > ( at [ 1 ] ) << 16 ) | ( static_cast < uint32_t > ( at [ 2 ] ) << 8 ) | at [ 3 ];

		at += 4;

		return value;

	}

	ok = false;

	return 0;

}

int32_t loader::clr::compressed_signed ( const uint8_t*& at, const uint8_t* end, bool& ok ) {

	const uint8_t* start = at;
	uint32_t raw = compressed ( at, end, ok );
	int32_t width = at - start == 1 ? 7 : ( at - start == 2 ? 14 : 29 );
	bool negative = raw & 1;

	raw >>= 1;

	if ( negative )
		raw |= ~( ( 1u << ( width - 1 ) ) - 1 );

	return static_cast < int32_t > ( raw );

}

uint32_t loader::clr::model::u16 ( uint64_t offset ) const {

	if ( offset + 2 > size )
		return 0;

	return static_cast < uint32_t > ( data [ offset ] ) | ( static_cast < uint32_t > ( data [ offset + 1 ] ) << 8 );

}

uint32_t loader::clr::model::u32 ( uint64_t offset ) const {

	if ( offset + 4 > size )
		return 0;

	return u16 ( offset ) | ( u16 ( offset + 2 ) << 16 );

}

uint32_t loader::clr::model::rows ( table which ) const {

	uint32_t index = static_cast < uint32_t > ( which );

	return index < static_cast < uint32_t > ( table_count ) ? tables [ index ].rows : 0;

}

uint32_t loader::clr::model::cell ( table which, uint32_t row, int32_t column ) const {

	uint32_t index = static_cast < uint32_t > ( which );

	if ( index >= static_cast < uint32_t > ( table_count ) )
		return 0;

	const table_info& item = tables [ index ];

	if ( !row || row > item.rows || column < 0 || column >= item.count )
		return 0;

	uint64_t at = item.offset + static_cast < uint64_t > ( row - 1 ) * item.row_size + item.starts [ column ];

	return item.widths [ column ] == 4 ? u32 ( at ) : u16 ( at );

}

const char* loader::clr::model::string ( uint32_t index ) const {

	if ( index >= strings.size )
		return "";

	return reinterpret_cast < const char* > ( data + strings.offset + index );

}

bool loader::clr::model::blob ( uint32_t index, const uint8_t*& at, uint32_t& length ) const {

	at = nullptr;
	length = 0;

	if ( index >= blobs.size )
		return false;

	const uint8_t* start = data + blobs.offset + index;
	const uint8_t* end = data + blobs.offset + blobs.size;
	bool ok = true;
	uint32_t count = compressed ( start, end, ok );

	if ( !ok || count > static_cast < uint64_t > ( end - start ) )
		return false;

	at = start;
	length = count;

	return true;

}

bool loader::clr::model::user_string ( uint32_t index, const uint8_t*& chars, uint32_t& count ) const {

	chars = nullptr;
	count = 0;

	if ( !index || index >= user_strings.size )
		return false;

	const uint8_t* start = data + user_strings.offset + index;
	const uint8_t* end = data + user_strings.offset + user_strings.size;
	bool ok = true;
	uint32_t bytes = compressed ( start, end, ok );

	if ( !ok || bytes > static_cast < uint64_t > ( end - start ) )
		return false;

	chars = start;
	count = bytes / 2;

	return true;

}

uint64_t loader::clr::model::user_string_address ( uint32_t index ) const {

	const uint8_t* chars = nullptr;
	uint32_t count = 0;
	uint64_t address = 0;

	if ( !file || !user_string ( index, chars, count ) || !file->address_of ( static_cast < uint64_t > ( chars - data ), address ) )
		return 0;

	return address;

}

uint32_t loader::clr::model::decode_coded ( coded kind, uint32_t value ) const {

	const coded_family& family = families [ static_cast < uint32_t > ( kind ) ];
	uint32_t tag = value & ( ( 1u << family.bits ) - 1 );
	uint32_t row = value >> family.bits;

	if ( tag >= family.count || family.tables [ tag ] == 0xFF || !row )
		return 0;

	return ( static_cast < uint32_t > ( family.tables [ tag ] ) << 24 ) | row;

}

int32_t loader::clr::model::method_row ( uint32_t row ) const {

	return row && row <= static_cast < uint32_t > ( methods.count ( ) ) ? static_cast < int32_t > ( row - 1 ) : -1;

}

int32_t loader::clr::model::method_token ( uint32_t token ) const {

	if ( ( token >> 24 ) == static_cast < uint32_t > ( table::METHOD_DEF ) )
		return method_row ( token & 0xFFFFFF );

	if ( ( token >> 24 ) == static_cast < uint32_t > ( table::METHOD_SPEC ) )
		return method_token ( decode_coded ( coded::METHOD_DEF_OR_REF, cell ( table::METHOD_SPEC, token & 0xFFFFFF, 0 ) ) );

	return -1;

}

int32_t loader::clr::model::method_at ( uint64_t address ) const {

	int32_t low = 0;
	int32_t high = by_code.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const method_info& item = methods [ static_cast < size_t > ( by_code [ static_cast < size_t > ( middle ) ] ) ];

		if ( address < item.code )
			high = middle - 1;
		else if ( address >= item.code + base::max ( item.code_size, 1u ) )
			low = middle + 1;
		else
			return by_code [ static_cast < size_t > ( middle ) ];

	}

	return -1;

}

uint64_t loader::clr::model::field_address ( uint32_t row ) const {

	int32_t low = 0;
	int32_t high = field_rvas.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint32_t value = field_rvas [ static_cast < size_t > ( middle ) ].field;

		if ( value == row )
			return field_rvas [ static_cast < size_t > ( middle ) ].rva ? image_base + field_rvas [ static_cast < size_t > ( middle ) ].rva : 0;

		if ( value < row )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return 0;

}

uint32_t loader::clr::model::list_target ( table pointer, uint32_t index ) const {

	return rows ( pointer ) ? cell ( pointer, index, 0 ) : index;

}

bool loader::clr::model::read_tables ( uint64_t at, uint32_t length, bool uncompressed ) {

	if ( length < 24 || at + length > size )
		return false;

	heap_sizes = data [ at + 6 ];

	uint64_t valid = static_cast < uint64_t > ( u32 ( at + 8 ) ) | ( static_cast < uint64_t > ( u32 ( at + 12 ) ) << 32 );
	uint64_t position = at + 24;

	for ( int32_t i = 0; i < 64; i++ ) {

		if ( !( ( valid >> i ) & 1 ) )
			continue;

		if ( position + 4 > at + length )
			return false;

		if ( i < table_count )
			tables [ i ].rows = u32 ( position );

		position += 4;

	}

	if ( uncompressed && ( heap_sizes & 0x40 ) )
		position += 4;

	for ( int32_t i = 0; i < table_count; i++ ) {

		table_info& item = tables [ i ];
		uint32_t offset = 0;

		item.count = 0;

		for ( int32_t c = 0; c < 10 && schema [ i ] [ c ]; c++ ) {

			uint8_t kind = schema [ i ] [ c ];
			uint8_t width = 2;

			if ( kind == FULL )
				width = 4;
			else if ( kind == NAME )
				width = ( heap_sizes & 1 ) ? 4 : 2;
			else if ( kind == GUIDS )
				width = ( heap_sizes & 2 ) ? 4 : 2;
			else if ( kind == BLOBS )
				width = ( heap_sizes & 4 ) ? 4 : 2;
			else if ( kind & CODED ) {

				const coded_family& family = families [ kind & 0x3F ];
				uint32_t most = 0;

				for ( int32_t k = 0; k < family.count; k++ ) {

					if ( family.tables [ k ] < table_count )
						most = base::max ( most, tables [ family.tables [ k ] ].rows );

				}

				width = most >= ( 1u << ( 16 - family.bits ) ) ? 4 : 2;

			} else if ( kind & INDEX )
				width = tables [ kind & 0x3F ].rows > 0xFFFF ? 4 : 2;

			item.widths [ c ] = width;
			item.starts [ c ] = static_cast < uint8_t > ( offset );
			item.count++;
			offset += width;

		}

		item.row_size = offset;

	}

	for ( int32_t i = 0; i < table_count; i++ ) {

		table_info& item = tables [ i ];

		item.offset = position;
		position += static_cast < uint64_t > ( item.rows ) * item.row_size;

	}

	return position <= at + length;

}

void loader::clr::model::read_types ( ) {

	uint32_t type_rows = rows ( table::TYPE_DEF );
	uint32_t method_rows = rows ( table::METHOD_DEF );
	uint32_t method_list = rows ( table::METHOD_PTR ) ? rows ( table::METHOD_PTR ) : method_rows;
	uint32_t field_list = rows ( table::FIELD_PTR ) ? rows ( table::FIELD_PTR ) : rows ( table::FIELD );

	types.resize ( type_rows );
	methods.resize ( method_rows );

	for ( uint32_t r = 1; r <= method_rows; r++ ) {

		method_info& item = methods [ r - 1 ];

		item.row = r;
		item.rva = cell ( table::METHOD_DEF, r, 0 );
		item.impl_flags = cell ( table::METHOD_DEF, r, 1 );
		item.flags = cell ( table::METHOD_DEF, r, 2 );
		item.name = cell ( table::METHOD_DEF, r, 3 );
		item.signature = cell ( table::METHOD_DEF, r, 4 );

	}

	for ( uint32_t r = 1; r <= type_rows; r++ ) {

		type_info& item = types [ r - 1 ];

		item.flags = cell ( table::TYPE_DEF, r, 0 );
		item.name = cell ( table::TYPE_DEF, r, 1 );
		item.space = cell ( table::TYPE_DEF, r, 2 );
		item.extends = cell ( table::TYPE_DEF, r, 3 );
		item.first_field = cell ( table::TYPE_DEF, r, 4 );
		item.first_method = cell ( table::TYPE_DEF, r, 5 );
		item.field_end = r < type_rows ? cell ( table::TYPE_DEF, r + 1, 4 ) : field_list + 1;
		item.method_end = r < type_rows ? cell ( table::TYPE_DEF, r + 1, 5 ) : method_list + 1;

		for ( uint32_t k = item.first_method; k && k < item.method_end && k <= method_list; k++ ) {

			int32_t index = method_row ( list_target ( table::METHOD_PTR, k ) );

			if ( index >= 0 )
				methods [ static_cast < size_t > ( index ) ].owner = static_cast < int32_t > ( r - 1 );

		}

	}

	for ( uint32_t r = 1; r <= rows ( table::NESTED_CLASS ); r++ ) {

		uint32_t nested = cell ( table::NESTED_CLASS, r, 0 );
		uint32_t enclosing = cell ( table::NESTED_CLASS, r, 1 );

		if ( nested && nested <= type_rows && enclosing && enclosing <= type_rows && nested != enclosing )
			types [ nested - 1 ].enclosing = static_cast < int32_t > ( enclosing - 1 );

	}

	for ( uint32_t r = 1; r <= rows ( table::FIELD_RVA ); r++ ) {

		field_data& item = field_rvas.emplace ( );

		item.rva = cell ( table::FIELD_RVA, r, 0 );
		item.field = cell ( table::FIELD_RVA, r, 1 );

	}

	base::sort ( field_rvas.data ( ), field_rvas.count ( ), [ ] ( const field_data& a, const field_data& b ) { return a.field < b.field; } );

}

void loader::clr::model::read_members ( ) {

	uint32_t field_rows = rows ( table::FIELD );
	uint32_t field_list = rows ( table::FIELD_PTR ) ? rows ( table::FIELD_PTR ) : field_rows;

	fields.resize ( field_rows );

	for ( uint32_t r = 1; r <= field_rows; r++ ) {

		field_info& item = fields [ r - 1 ];

		item.row = r;
		item.flags = cell ( table::FIELD, r, 0 );
		item.name = cell ( table::FIELD, r, 1 );
		item.signature = cell ( table::FIELD, r, 2 );

	}

	for ( int32_t t = 0; t < types.count ( ); t++ ) {

		const type_info& owner = types [ static_cast < size_t > ( t ) ];

		for ( uint32_t k = owner.first_field; k && k < owner.field_end && k <= field_list; k++ ) {

			uint32_t row = list_target ( table::FIELD_PTR, k );

			if ( row && row <= field_rows )
				fields [ row - 1 ].owner = t;

		}

	}

	uint32_t property_rows = rows ( table::PROPERTY );
	uint32_t event_rows = rows ( table::EVENT );

	properties.resize ( property_rows );
	events.resize ( event_rows );

	for ( uint32_t r = 1; r <= property_rows; r++ ) {

		property_info& item = properties [ r - 1 ];

		item.row = r;
		item.flags = cell ( table::PROPERTY, r, 0 );
		item.name = cell ( table::PROPERTY, r, 1 );
		item.signature = cell ( table::PROPERTY, r, 2 );

	}

	for ( uint32_t r = 1; r <= event_rows; r++ ) {

		event_info& item = events [ r - 1 ];

		item.row = r;
		item.flags = cell ( table::EVENT, r, 0 );
		item.name = cell ( table::EVENT, r, 1 );
		item.type = decode_coded ( coded::TYPE_DEF_OR_REF, cell ( table::EVENT, r, 2 ) );

	}

	auto spread = [ & ] ( table map, table pointer, uint32_t total, bool property ) {

		uint32_t count = rows ( map );
		uint32_t listed = rows ( pointer ) ? rows ( pointer ) : total;

		for ( uint32_t r = 1; r <= count; r++ ) {

			uint32_t parent = cell ( map, r, 0 );
			uint32_t first = cell ( map, r, 1 );
			uint32_t end = r < count ? cell ( map, r + 1, 1 ) : listed + 1;

			if ( !parent || parent > static_cast < uint32_t > ( types.count ( ) ) || !first || end < first )
				continue;

			type_info& owner = types [ parent - 1 ];
			int32_t used = 0;

			for ( uint32_t k = first; k < end && k <= listed; k++ ) {

				uint32_t row = list_target ( pointer, k );

				if ( !row || row > total )
					continue;

				if ( property )
					properties [ row - 1 ].owner = static_cast < int32_t > ( parent - 1 );
				else
					events [ row - 1 ].owner = static_cast < int32_t > ( parent - 1 );

				used++;

			}

			if ( property ) {

				owner.first_property = static_cast < int32_t > ( list_target ( pointer, first ) ) - 1;
				owner.property_count = used;

			} else {

				owner.first_event = static_cast < int32_t > ( list_target ( pointer, first ) ) - 1;
				owner.event_count = used;

			}

		}

	};

	spread ( table::PROPERTY_MAP, table::PROPERTY_PTR, property_rows, true );
	spread ( table::EVENT_MAP, table::EVENT_PTR, event_rows, false );

	for ( uint32_t r = 1; r <= rows ( table::METHOD_SEMANTICS ); r++ ) {

		uint32_t semantics = cell ( table::METHOD_SEMANTICS, r, 0 );
		int32_t method = method_row ( cell ( table::METHOD_SEMANTICS, r, 1 ) );
		uint32_t target = decode_coded ( coded::HAS_SEMANTICS, cell ( table::METHOD_SEMANTICS, r, 2 ) );
		uint32_t row = target & 0xFFFFFF;

		if ( method < 0 || !row )
			continue;

		if ( ( target >> 24 ) == static_cast < uint32_t > ( table::PROPERTY ) && row <= property_rows ) {

			if ( semantics & 2 )
				properties [ row - 1 ].getter = method;
			else if ( semantics & 1 )
				properties [ row - 1 ].setter = method;

		} else if ( ( target >> 24 ) == static_cast < uint32_t > ( table::EVENT ) && row <= event_rows ) {

			if ( semantics & 8 )
				events [ row - 1 ].adder = method;
			else if ( semantics & 0x10 )
				events [ row - 1 ].remover = method;

		}

	}

}

bool loader::clr::model::read_body ( method_info& item ) {

	uint64_t offset = 0;

	if ( !file->offset_of ( image_base + item.rva, offset ) || offset >= size )
		return false;

	uint8_t first = data [ offset ];
	uint32_t header = 0;
	uint32_t code_size = 0;
	uint32_t more = 0;

	if ( ( first & 3 ) == 2 ) {

		header = 1;
		code_size = first >> 2;
		item.max_stack = 8;

	} else if ( ( first & 3 ) == 3 ) {

		uint32_t bits = u16 ( offset );

		header = ( bits >> 12 ) * 4;

		if ( header < 12 )
			return false;

		more = bits & 8;
		item.fat = true;
		item.max_stack = static_cast < uint16_t > ( u16 ( offset + 2 ) );
		code_size = u32 ( offset + 4 );
		item.locals = u32 ( offset + 8 );

	} else
		return false;

	if ( offset + header + static_cast < uint64_t > ( code_size ) > size )
		return false;

	item.header = image_base + item.rva;
	item.code = item.header + header;
	item.code_size = code_size;
	item.header_size = static_cast < uint8_t > ( header );
	item.first_clause = clauses.count ( );
	item.body = true;

	uint64_t at = ( offset + header + code_size + 3 ) & ~3ull;

	for ( int32_t guard = 0; more && guard < 16; guard++ ) {

		if ( at + 4 > size )
			break;

		uint8_t kind = data [ at ];
		bool wide = ( kind & 0x40 ) != 0;
		uint32_t length = wide ? ( u32 ( at ) >> 8 ) : data [ at + 1 ];

		if ( length < 4 || at + length > size )
			break;

		if ( kind & 1 ) {

			uint32_t step = wide ? 24 : 12;
			uint32_t count = ( length - 4 ) / step;

			for ( uint32_t i = 0; i < count; i++ ) {

				uint64_t entry = at + 4 + static_cast < uint64_t > ( i ) * step;
				clause& part = clauses.emplace ( );

				if ( wide ) {

					part.flags = u32 ( entry );
					part.try_offset = u32 ( entry + 4 );
					part.try_length = u32 ( entry + 8 );
					part.handler_offset = u32 ( entry + 12 );
					part.handler_length = u32 ( entry + 16 );
					part.extra = u32 ( entry + 20 );

				} else {

					part.flags = u16 ( entry );
					part.try_offset = u16 ( entry + 2 );
					part.try_length = data [ entry + 4 ];
					part.handler_offset = u16 ( entry + 5 );
					part.handler_length = data [ entry + 7 ];
					part.extra = u32 ( entry + 8 );

				}

			}

		}

		more = kind & 0x80;
		at = ( at + length + 3 ) & ~3ull;

	}

	item.clause_count = clauses.count ( ) - item.first_clause;

	return true;

}

void loader::clr::model::read_bodies ( ) {

	for ( method_info& item : methods ) {

		if ( !item.rva || ( item.impl_flags & 3 ) != 0 )
			continue;

		if ( read_body ( item ) )
			bodies++;
		else
			bad_bodies++;

	}

	for ( int32_t i = 0; i < methods.count ( ); i++ ) {

		if ( methods [ static_cast < size_t > ( i ) ].body )
			by_code.push ( i );

	}

	base::sort ( by_code.data ( ), by_code.count ( ), [ this ] ( int32_t a, int32_t b ) {

		const method_info& left = methods [ static_cast < size_t > ( a ) ];
		const method_info& right = methods [ static_cast < size_t > ( b ) ];

		return left.code < right.code || ( left.code == right.code && a < b );

	} );

}

bool loader::clr::model::parse ( const binary& source, uint32_t header_rva, uint32_t header_size ) {

	file = &source;
	data = source.data;
	size = source.size;
	image_base = source.base;

	uint64_t at = 0;

	if ( header_size < 72 || !source.offset_of ( source.base + header_rva, at ) || at + 72 > size )
		return false;

	major = static_cast < uint16_t > ( u16 ( at + 4 ) );
	minor = static_cast < uint16_t > ( u16 ( at + 6 ) );

	uint32_t metadata_rva = u32 ( at + 8 );
	uint32_t metadata_size = u32 ( at + 12 );

	flags = u32 ( at + 16 );
	entry_token = u32 ( at + 20 );

	uint64_t root = 0;

	if ( !metadata_rva || !source.offset_of ( source.base + metadata_rva, root ) || root + 20 > size || u32 ( root ) != 0x424A5342u )
		return false;

	uint32_t version_length = u32 ( root + 12 );

	if ( version_length > 256 || root + 20 + version_length > size )
		return false;

	wchar_t text [ 257 ];
	int32_t count = 0;

	for ( uint32_t i = 0; i < version_length && data [ root + 16 + i ]; i++ )
		text [ count++ ] = static_cast < wchar_t > ( data [ root + 16 + i ] );

	text [ count ] = 0;
	version.set ( text );

	uint32_t streams = u16 ( root + 18 + version_length );
	uint64_t cursor = root + 20 + version_length;
	uint64_t tables_at = 0;
	uint32_t tables_size = 0;
	bool uncompressed = false;

	for ( uint32_t s = 0; s < streams && s < 16; s++ ) {

		if ( cursor + 8 > size )
			return false;

		uint32_t offset = u32 ( cursor );
		uint32_t length = u32 ( cursor + 4 );
		char name [ 33 ] = { };
		int32_t used = 0;

		cursor += 8;

		while ( used < 32 && cursor + static_cast < uint64_t > ( used ) < size && data [ cursor + used ] ) {

			name [ used ] = static_cast < char > ( data [ cursor + used ] );
			used++;

		}

		cursor += static_cast < uint64_t > ( ( used + 4 ) & ~3 );

		if ( offset > metadata_size || length > metadata_size - offset || root + offset + length > size )
			continue;

		heap item = { root + offset, length };

		if ( base::same_text ( name, "#Strings" ) )
			strings = item;
		else if ( base::same_text ( name, "#US" ) )
			user_strings = item;
		else if ( base::same_text ( name, "#Blob" ) )
			blobs = item;
		else if ( base::same_text ( name, "#GUID" ) )
			guids = item;
		else if ( base::same_text ( name, "#~" ) || base::same_text ( name, "#-" ) ) {

			tables_at = root + offset;
			tables_size = length;
			uncompressed = name [ 1 ] == '-';

		}

	}

	if ( !tables_at || !read_tables ( tables_at, tables_size, uncompressed ) )
		return false;

	tables_ok = true;
	read_types ( );
	read_members ( );
	read_bodies ( );

	return true;

}
