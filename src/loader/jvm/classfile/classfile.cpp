#include "loader/jvm/classfile/classfile.h"
#include "base/sort/sort.h"

uint16_t loader::jvm::model::u16 ( uint64_t offset ) const {

	if ( offset + 2 > size )
		return 0;

	return static_cast < uint16_t > ( ( data [ offset ] << 8 ) | data [ offset + 1 ] );

}

uint32_t loader::jvm::model::u32 ( uint64_t offset ) const {

	return ( static_cast < uint32_t > ( u16 ( offset ) ) << 16 ) | u16 ( offset + 2 );

}

const loader::jvm::pool_entry* loader::jvm::model::entry ( int32_t owner, uint32_t index ) const {

	if ( owner < 0 || owner >= classes.count ( ) )
		return nullptr;

	const class_info& item = classes [ static_cast < size_t > ( owner ) ];

	if ( !index || index >= item.pool_count )
		return nullptr;

	return &pool [ static_cast < size_t > ( item.first_pool ) + index ];

}

bool loader::jvm::model::utf8 ( int32_t owner, uint32_t index, const uint8_t*& at, uint32_t& length ) const {

	const pool_entry* item = entry ( owner, index );

	at = nullptr;
	length = 0;

	if ( !item || item->tag != POOL_UTF8 || item->offset + 3 + item->a > size )
		return false;

	at = data + item->offset + 3;
	length = item->a;

	return true;

}

bool loader::jvm::model::class_name ( int32_t owner, uint32_t index, const uint8_t*& at, uint32_t& length ) const {

	const pool_entry* item = entry ( owner, index );

	if ( !item || item->tag != POOL_CLASS ) {

		at = nullptr;
		length = 0;

		return false;

	}

	return utf8 ( owner, item->a, at, length );

}

bool loader::jvm::model::same ( int32_t owner, uint32_t index, const char* text ) const {

	const uint8_t* at = nullptr;
	uint32_t length = 0;

	if ( !utf8 ( owner, index, at, length ) )
		return false;

	for ( uint32_t i = 0; i < length; i++ ) {

		if ( !text [ i ] || static_cast < uint8_t > ( text [ i ] ) != at [ i ] )
			return false;

	}

	return text [ length ] == 0;

}

bool loader::jvm::model::skip_attributes ( int32_t owner, uint64_t& at, uint64_t end, method_info* method, class_info* type ) {

	if ( at + 2 > end )
		return false;

	uint32_t count = u16 ( at );

	at += 2;

	for ( uint32_t i = 0; i < count; i++ ) {

		if ( at + 6 > end )
			return false;

		uint32_t name = u16 ( at );
		uint32_t length = u32 ( at + 2 );
		uint64_t body = at + 6;

		if ( length > end - body )
			return false;

		if ( method && length >= 12 && same ( owner, name, "Code" ) ) {

			uint32_t code_length = u32 ( body + 4 );

			if ( static_cast < uint64_t > ( code_length ) + 10 <= length ) {

				method->max_stack = u16 ( body );
				method->max_locals = u16 ( body + 2 );
				method->code = body + 8;
				method->code_size = code_length;
				method->handler_count = u16 ( body + 8 + code_length );
				method->handlers = body + 10 + code_length;
				method->body = code_length > 0 && static_cast < uint64_t > ( method->handler_count ) * 8 + code_length + 10 <= length;

			}

		}

		if ( type && length >= 2 && same ( owner, name, "SourceFile" ) )
			type->source_file = u16 ( body );

		at = body + length;

	}

	return true;

}

bool loader::jvm::model::add_class ( uint64_t offset, uint32_t length ) {

	uint64_t end = offset + length;

	if ( length < 24 || end > size || u32 ( offset ) != 0xCAFEBABEu )
		return false;

	int32_t owner = classes.count ( );
	int32_t pool_mark = pool.count ( );
	int32_t method_mark = methods.count ( );
	int32_t field_mark = fields.count ( );
	class_info& made = classes.emplace ( );

	made.offset = offset;
	made.size = length;
	made.minor = u16 ( offset + 4 );
	made.major = u16 ( offset + 6 );
	made.first_pool = pool_mark;
	made.pool_count = u16 ( offset + 8 );

	auto fail = [ & ] ( ) {

		classes.resize ( static_cast < size_t > ( owner ) );
		pool.resize ( static_cast < size_t > ( pool_mark ) );
		methods.resize ( static_cast < size_t > ( method_mark ) );
		fields.resize ( static_cast < size_t > ( field_mark ) );
		skipped++;

		return false;

	};

	uint64_t at = offset + 10;
	uint32_t count = made.pool_count;

	pool.emplace ( );

	for ( uint32_t i = 1; i < count; i++ ) {

		if ( at >= end )
			return fail ( );

		pool_entry item;

		item.tag = data [ at ];
		item.offset = at;

		switch ( item.tag ) {

			case POOL_UTF8:
				item.a = u16 ( at + 1 );
				at += 3 + static_cast < uint64_t > ( item.a );
				break;

			case POOL_INTEGER:
			case POOL_FLOAT:
				at += 5;
				break;

			case POOL_LONG:
			case POOL_DOUBLE:
				at += 9;
				break;

			case POOL_CLASS:
			case POOL_STRING:
			case POOL_METHOD_TYPE:
			case POOL_MODULE:
			case POOL_PACKAGE:
				item.a = u16 ( at + 1 );
				at += 3;
				break;

			case POOL_FIELD:
			case POOL_METHOD:
			case POOL_INTERFACE_METHOD:
			case POOL_NAME_TYPE:
			case POOL_DYNAMIC:
			case POOL_INVOKE_DYNAMIC:
				item.a = u16 ( at + 1 );
				item.b = u16 ( at + 3 );
				at += 5;
				break;

			case POOL_HANDLE:
				item.a = data [ at + 1 ];
				item.b = u16 ( at + 2 );
				at += 4;
				break;

			default:
				return fail ( );

		}

		pool.push ( item );

		if ( item.tag == POOL_LONG || item.tag == POOL_DOUBLE ) {

			pool.emplace ( );
			i++;

		}

	}

	while ( pool.count ( ) < pool_mark + static_cast < int32_t > ( count ) )
		pool.emplace ( );

	if ( at + 8 > end )
		return fail ( );

	classes [ static_cast < size_t > ( owner ) ].access = u16 ( at );
	classes [ static_cast < size_t > ( owner ) ].this_class = u16 ( at + 2 );
	classes [ static_cast < size_t > ( owner ) ].super_class = u16 ( at + 4 );
	classes [ static_cast < size_t > ( owner ) ].interface_count = u16 ( at + 6 );
	classes [ static_cast < size_t > ( owner ) ].interfaces = at + 8;
	at += 8 + static_cast < uint64_t > ( classes [ static_cast < size_t > ( owner ) ].interface_count ) * 2;

	if ( at + 2 > end )
		return fail ( );

	uint32_t field_count = u16 ( at );

	at += 2;
	classes [ static_cast < size_t > ( owner ) ].first_field = fields.count ( );

	for ( uint32_t i = 0; i < field_count; i++ ) {

		if ( at + 6 > end )
			return fail ( );

		field_info& item = fields.emplace ( );

		item.owner = owner;
		item.access = u16 ( at );
		item.name = u16 ( at + 2 );
		item.descriptor = u16 ( at + 4 );
		at += 6;

		if ( !skip_attributes ( owner, at, end, nullptr, nullptr ) )
			return fail ( );

	}

	classes [ static_cast < size_t > ( owner ) ].field_count = static_cast < int32_t > ( field_count );

	if ( at + 2 > end )
		return fail ( );

	uint32_t method_count = u16 ( at );

	at += 2;
	classes [ static_cast < size_t > ( owner ) ].first_method = methods.count ( );

	for ( uint32_t i = 0; i < method_count; i++ ) {

		if ( at + 6 > end )
			return fail ( );

		method_info item;

		item.owner = owner;
		item.access = u16 ( at );
		item.name = u16 ( at + 2 );
		item.descriptor = u16 ( at + 4 );
		at += 6;

		if ( !skip_attributes ( owner, at, end, &item, nullptr ) )
			return fail ( );

		methods.push ( item );

	}

	classes [ static_cast < size_t > ( owner ) ].method_count = static_cast < int32_t > ( method_count );

	class_info shape = classes [ static_cast < size_t > ( owner ) ];

	if ( !skip_attributes ( owner, at, end, nullptr, &shape ) )
		return fail ( );

	classes [ static_cast < size_t > ( owner ) ].source_file = shape.source_file;

	return true;

}

uint64_t loader::jvm::model::key ( const uint8_t* owner, uint32_t owner_length, const uint8_t* name, uint32_t name_length, const uint8_t* shape, uint32_t shape_length ) const {

	uint64_t hash = 0xCBF29CE484222325ull;

	auto mix = [ & ] ( const uint8_t* at, uint32_t length, uint8_t tail ) {

		for ( uint32_t i = 0; i < length; i++ )
			hash = ( hash ^ at [ i ] ) * 0x100000001B3ull;

		hash = ( hash ^ tail ) * 0x100000001B3ull;

	};

	mix ( owner, owner_length, '.' );
	mix ( name, name_length, ':' );
	mix ( shape, shape_length, 0 );

	return hash;

}

void loader::jvm::model::finish ( ) {

	by_code.clear ( );
	keys.clear ( );
	bodies = 0;

	for ( int32_t i = 0; i < methods.count ( ); i++ ) {

		const method_info& item = methods [ static_cast < size_t > ( i ) ];
		const uint8_t* owner = nullptr;
		const uint8_t* name = nullptr;
		const uint8_t* shape = nullptr;
		uint32_t owner_length = 0;
		uint32_t name_length = 0;
		uint32_t shape_length = 0;

		if ( item.body ) {

			by_code.push ( i );
			bodies++;

		}

		if ( class_name ( item.owner, classes [ static_cast < size_t > ( item.owner ) ].this_class, owner, owner_length ) && utf8 ( item.owner, item.name, name, name_length ) && utf8 ( item.owner, item.descriptor, shape, shape_length ) ) {

			method_key& made = keys.emplace ( );

			made.hash = key ( owner, owner_length, name, name_length, shape, shape_length );
			made.method = i;

		}

	}

	base::sort ( by_code.data ( ), by_code.count ( ), [ this ] ( int32_t a, int32_t b ) { return methods [ static_cast < size_t > ( a ) ].code < methods [ static_cast < size_t > ( b ) ].code; } );
	base::sort ( keys.data ( ), keys.count ( ), [ ] ( const method_key& a, const method_key& b ) { return a.hash < b.hash; } );

}

int32_t loader::jvm::model::method_at ( uint64_t offset ) const {

	int32_t low = 0;
	int32_t high = by_code.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const method_info& item = methods [ static_cast < size_t > ( by_code [ static_cast < size_t > ( middle ) ] ) ];

		if ( offset < item.code )
			high = middle - 1;
		else if ( offset >= item.code + item.code_size )
			low = middle + 1;
		else
			return by_code [ static_cast < size_t > ( middle ) ];

	}

	return -1;

}

int32_t loader::jvm::model::resolve ( int32_t owner, uint32_t index ) const {

	const pool_entry* item = entry ( owner, index );

	if ( !item || ( item->tag != POOL_METHOD && item->tag != POOL_INTERFACE_METHOD ) )
		return -1;

	const pool_entry* pair = entry ( owner, item->b );
	const uint8_t* type = nullptr;
	const uint8_t* name = nullptr;
	const uint8_t* shape = nullptr;
	uint32_t type_length = 0;
	uint32_t name_length = 0;
	uint32_t shape_length = 0;

	if ( !pair || pair->tag != POOL_NAME_TYPE || !class_name ( owner, item->a, type, type_length ) || !utf8 ( owner, pair->a, name, name_length ) || !utf8 ( owner, pair->b, shape, shape_length ) )
		return -1;

	uint64_t wanted = key ( type, type_length, name, name_length, shape, shape_length );
	int32_t low = 0;
	int32_t high = keys.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint64_t value = keys [ static_cast < size_t > ( middle ) ].hash;

		if ( value == wanted )
			return keys [ static_cast < size_t > ( middle ) ].method;

		if ( value < wanted )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return -1;

}

loader::jvm::handler loader::jvm::model::handler_at ( int32_t method, uint32_t index ) const {

	handler result;

	if ( method < 0 || method >= methods.count ( ) )
		return result;

	const method_info& item = methods [ static_cast < size_t > ( method ) ];

	if ( index >= item.handler_count )
		return result;

	uint64_t at = item.handlers + static_cast < uint64_t > ( index ) * 8;

	result.start = u16 ( at );
	result.end = u16 ( at + 2 );
	result.target = u16 ( at + 4 );
	result.type = u16 ( at + 6 );

	return result;

}
