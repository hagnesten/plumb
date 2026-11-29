#include "typelib/serialize/serialize.h"
#include "base/leb/leb.h"
#include "platform/files/files.h"

uint64_t typelib::library_reader::number ( ) {

	uint64_t value = 0;

	if ( failed || !base::read_unsigned ( data, size, at, value ) ) {

		failed = true;

		return 0;

	}

	return value;

}

int64_t typelib::library_reader::signed_number ( ) {

	int64_t value = 0;

	if ( failed || !base::read_signed ( data, size, at, value ) ) {

		failed = true;

		return 0;

	}

	return value;

}

uint8_t typelib::library_reader::byte ( ) {

	if ( failed || at >= size ) {

		failed = true;

		return 0;

	}

	return data [ at++ ];

}

void typelib::put_unsigned ( base::list < uint8_t >& out, uint64_t value ) {

	do {

		uint8_t part = static_cast < uint8_t > ( value & 0x7F );

		value >>= 7;

		if ( value )
			part |= 0x80;

		out.push ( part );

	} while ( value );

}

void typelib::put_signed ( base::list < uint8_t >& out, int64_t value ) {

	bool more = true;

	while ( more ) {

		uint8_t part = static_cast < uint8_t > ( value & 0x7F );

		value >>= 7;

		if ( ( value == 0 && !( part & 0x40 ) ) || ( value == -1 && ( part & 0x40 ) ) )
			more = false;
		else
			part |= 0x80;

		out.push ( part );

	}

}

void typelib::save_library ( const store& db, base::list < uint8_t >& out ) {

	base::list < int32_t > remap;
	base::list < uint32_t > order;

	remap.fill ( static_cast < size_t > ( db.names.count ( ) ), -1 );
	remap [ 0 ] = 0;
	order.push ( 0 );

	auto use = [ & ] ( uint32_t name ) {

		if ( static_cast < int32_t > ( name ) >= remap.count ( ) )
			return;

		if ( remap [ name ] < 0 ) {

			remap [ name ] = order.count ( );
			order.push ( name );

		}

	};

	for ( const type_entry& entry : db.types )
		use ( entry.name );

	for ( const field_entry& entry : db.fields )
		use ( entry.name );

	for ( const param_entry& entry : db.params )
		use ( entry.name );

	for ( const constant_entry& entry : db.constants )
		use ( entry.name );

	for ( const function_entry& entry : db.functions )
		use ( entry.name );

	auto name = [ & ] ( uint32_t id ) {

		return static_cast < uint64_t > ( static_cast < int32_t > ( id ) < remap.count ( ) && remap [ id ] >= 0 ? remap [ id ] : 0 );

	};

	out.clear ( );
	out.push ( 'P' );
	out.push ( 'T' );
	out.push ( 'L' );
	out.push ( '1' );
	out.push ( static_cast < uint8_t > ( library_version ) );
	out.push ( static_cast < uint8_t > ( db.info.kind ) );
	put_unsigned ( out, static_cast < uint64_t > ( order.count ( ) ) );

	for ( uint32_t id : order ) {

		int32_t length = db.names.length ( id );
		const char* text = db.names.text ( id );

		put_unsigned ( out, static_cast < uint64_t > ( length ) );

		for ( int32_t i = 0; i < length; i++ )
			out.push ( static_cast < uint8_t > ( text [ i ] ) );

	}

	put_unsigned ( out, static_cast < uint64_t > ( db.types.count ( ) ) );
	put_unsigned ( out, static_cast < uint64_t > ( db.fields.count ( ) ) );
	put_unsigned ( out, static_cast < uint64_t > ( db.params.count ( ) ) );
	put_unsigned ( out, static_cast < uint64_t > ( db.constants.count ( ) ) );
	put_unsigned ( out, static_cast < uint64_t > ( db.functions.count ( ) ) );

	for ( const type_entry& entry : db.types ) {

		out.push ( static_cast < uint8_t > ( entry.kind ) );
		out.push ( static_cast < uint8_t > ( entry.primitive ) );
		out.push ( entry.quals );
		out.push ( static_cast < uint8_t > ( entry.call ) );
		put_unsigned ( out, entry.flags );
		put_signed ( out, entry.pack );
		put_unsigned ( out, name ( entry.name ) );
		put_signed ( out, entry.target );
		put_signed ( out, entry.first );
		put_signed ( out, entry.count );
		put_signed ( out, entry.length );
		put_signed ( out, entry.size );
		put_signed ( out, entry.align );
		put_signed ( out, entry.required );
		put_signed ( out, entry.line );

	}

	for ( const field_entry& entry : db.fields ) {

		put_unsigned ( out, name ( entry.name ) );
		put_signed ( out, entry.type );
		put_signed ( out, entry.offset );
		put_signed ( out, entry.bit );
		put_signed ( out, entry.width );
		put_signed ( out, entry.align );
		out.push ( entry.flags );

	}

	for ( const param_entry& entry : db.params ) {

		put_unsigned ( out, name ( entry.name ) );
		put_signed ( out, entry.type );

	}

	for ( const constant_entry& entry : db.constants ) {

		put_unsigned ( out, name ( entry.name ) );
		put_signed ( out, entry.value );
		put_signed ( out, entry.owner );

	}

	for ( const function_entry& entry : db.functions ) {

		put_unsigned ( out, name ( entry.name ) );
		put_signed ( out, entry.type );
		out.push ( entry.flags );

	}

}

bool typelib::load_library ( const uint8_t* data, uint64_t size, store& db, base::writer& problem ) {

	if ( size < 6 || data [ 0 ] != 'P' || data [ 1 ] != 'T' || data [ 2 ] != 'L' || data [ 3 ] != '1' ) {

		problem.add ( L"Not a Plumb type library." );

		return false;

	}

	if ( data [ 4 ] != library_version || data [ 5 ] >= static_cast < uint8_t > ( target_kind::COUNT ) ) {

		problem.add ( L"Unsupported type library version or target." );

		return false;

	}

	library_reader reader;

	reader.data = data;
	reader.size = size;
	reader.at = 6;

	target_kind kind = static_cast < target_kind > ( data [ 5 ] );
	uint64_t string_count = reader.number ( );

	if ( reader.failed || string_count == 0 || string_count > size ) {

		problem.add ( L"The type library's string table is damaged." );

		return false;

	}

	db.info = target_details ( kind );
	db.names.reset ( );

	base::list < uint32_t > ids;

	for ( uint64_t i = 0; i < string_count && !reader.failed; i++ ) {

		uint64_t length = reader.number ( );

		if ( reader.failed || length > size - reader.at ) {

			reader.failed = true;

			break;

		}

		ids.push ( db.names.intern ( reinterpret_cast < const char* > ( data + reader.at ), static_cast < int32_t > ( length ) ) );
		reader.at += length;

	}

	uint64_t type_count = reader.number ( );
	uint64_t field_count = reader.number ( );
	uint64_t param_count = reader.number ( );
	uint64_t constant_count = reader.number ( );
	uint64_t function_count = reader.number ( );

	if ( reader.failed || type_count > size || field_count > size || param_count > size || constant_count > size || function_count > size || type_count < static_cast < uint64_t > ( basic::COUNT ) ) {

		problem.add ( L"The type library's header is damaged." );
		db.set_target ( kind );

		return false;

	}

	auto name = [ & ] ( uint64_t index ) -> uint32_t {

		if ( index >= static_cast < uint64_t > ( ids.count ( ) ) ) {

			reader.failed = true;

			return 0;

		}

		return ids [ static_cast < size_t > ( index ) ];

	};

	auto small = [ & ] ( int64_t value, int64_t low, int64_t high ) -> int32_t {

		if ( value < low || value > high ) {

			reader.failed = true;

			return 0;

		}

		return static_cast < int32_t > ( value );

	};

	int64_t types_high = static_cast < int64_t > ( type_count ) - 1;

	db.types.clear ( );
	db.fields.clear ( );
	db.params.clear ( );
	db.constants.clear ( );
	db.functions.clear ( );

	for ( uint64_t i = 0; i < type_count && !reader.failed; i++ ) {

		type_entry& entry = db.types.emplace ( );
		uint8_t kind_byte = reader.byte ( );
		uint8_t primitive = reader.byte ( );

		if ( kind_byte >= static_cast < uint8_t > ( type_kind::COUNT ) || primitive >= static_cast < uint8_t > ( basic::COUNT ) )
			reader.failed = true;

		entry.kind = static_cast < type_kind > ( kind_byte );
		entry.primitive = static_cast < basic > ( primitive );
		entry.quals = reader.byte ( );

		uint8_t call = reader.byte ( );

		if ( call >= static_cast < uint8_t > ( convention::COUNT ) )
			reader.failed = true;

		entry.call = static_cast < convention > ( call );
		entry.flags = static_cast < uint16_t > ( reader.number ( ) );
		entry.pack = static_cast < int16_t > ( small ( reader.signed_number ( ), 0, 64 ) );
		entry.name = name ( reader.number ( ) );
		entry.target = small ( reader.signed_number ( ), -1, types_high );
		entry.first = small ( reader.signed_number ( ), 0, 0x7FFFFFFF );
		entry.count = small ( reader.signed_number ( ), 0, 0x7FFFFFFF );
		entry.length = reader.signed_number ( );
		entry.size = reader.signed_number ( );
		entry.align = small ( reader.signed_number ( ), 0, 1 << 20 );
		entry.required = small ( reader.signed_number ( ), 0, 1 << 20 );
		entry.line = small ( reader.signed_number ( ), 0, 0x7FFFFFFF );

	}

	for ( uint64_t i = 0; i < field_count && !reader.failed; i++ ) {

		field_entry& entry = db.fields.emplace ( );

		entry.name = name ( reader.number ( ) );
		entry.type = small ( reader.signed_number ( ), 0, types_high );
		entry.offset = reader.signed_number ( );
		entry.bit = small ( reader.signed_number ( ), 0, 1 << 20 );
		entry.width = small ( reader.signed_number ( ), 0, 1 << 20 );
		entry.align = small ( reader.signed_number ( ), 0, 1 << 20 );
		entry.flags = reader.byte ( );

	}

	for ( uint64_t i = 0; i < param_count && !reader.failed; i++ ) {

		param_entry& entry = db.params.emplace ( );

		entry.name = name ( reader.number ( ) );
		entry.type = small ( reader.signed_number ( ), 0, types_high );

	}

	for ( uint64_t i = 0; i < constant_count && !reader.failed; i++ ) {

		constant_entry& entry = db.constants.emplace ( );

		entry.name = name ( reader.number ( ) );
		entry.value = reader.signed_number ( );
		entry.owner = small ( reader.signed_number ( ), -1, types_high );

	}

	for ( uint64_t i = 0; i < function_count && !reader.failed; i++ ) {

		function_entry& entry = db.functions.emplace ( );

		entry.name = name ( reader.number ( ) );
		entry.type = small ( reader.signed_number ( ), 0, types_high );
		entry.flags = reader.byte ( );

	}

	for ( int32_t i = 0; i < db.types.count ( ) && !reader.failed; i++ ) {

		const type_entry& entry = db.types [ static_cast < size_t > ( i ) ];
		int64_t end = static_cast < int64_t > ( entry.first ) + entry.count;

		if ( ( entry.kind == type_kind::STRUCTURE || entry.kind == type_kind::UNIFIED ) && end > db.fields.count ( ) )
			reader.failed = true;

		if ( entry.kind == type_kind::FUNCTION && end > db.params.count ( ) )
			reader.failed = true;

		if ( entry.kind == type_kind::ENUMERATED && end > db.constants.count ( ) )
			reader.failed = true;

		if ( i < static_cast < int32_t > ( basic::COUNT ) && ( entry.kind != type_kind::BUILTIN || static_cast < int32_t > ( entry.primitive ) != i ) )
			reader.failed = true;

		if ( entry.target >= i )
			reader.failed = true;

	}

	if ( reader.failed ) {

		problem.add ( L"The type library is damaged." );
		db.set_target ( kind );

		return false;

	}

	db.rebuild_names ( );

	return true;

}

bool typelib::save_library_file ( const store& db, const wchar_t* path ) {

	base::list < uint8_t > bytes;

	save_library ( db, bytes );

	int64_t handle = platform::open_write ( path );

	if ( handle == platform::no_file )
		return false;

	int64_t done = platform::write ( handle, bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ) );
	bool ok = done == bytes.count ( ) && platform::flush ( handle );

	platform::close ( handle );

	return ok;

}

bool typelib::load_library_file ( const wchar_t* path, store& db, base::writer& problem ) {

	int64_t handle = platform::open_read ( path );

	if ( handle == platform::no_file ) {

		problem.add ( L"Couldn't open " ).add ( path ).add ( L"." );

		return false;

	}

	int64_t size = platform::file_size ( handle );

	if ( size < 0 || size > 512ll * 1024 * 1024 ) {

		platform::close ( handle );
		problem.add ( L"That type library is too large." );

		return false;

	}

	base::list < uint8_t > bytes;

	bytes.resize ( static_cast < size_t > ( size ) + 1 );

	int64_t done = size ? platform::read ( handle, bytes.data ( ), static_cast < uint64_t > ( size ) ) : 0;

	platform::close ( handle );

	if ( done != size ) {

		problem.add ( L"Couldn't read the whole type library." );

		return false;

	}

	return load_library ( bytes.data ( ), static_cast < uint64_t > ( size ), db, problem );

}
