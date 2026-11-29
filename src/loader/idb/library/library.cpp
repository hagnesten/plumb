#include "loader/idb/library/library.h"
#include "loader/idb/header/header.h"
#include "loader/idb/netnode/netnode.h"
#include "loader/idb/packed/packed.h"
#include "base/sort/sort.h"

uint32_t loader::idb::library_reader::u32 ( ) {

	if ( failed || end - at < 4 ) {

		failed = true;

		return 0;

	}

	uint32_t value = static_cast < uint32_t > ( little ( at, 4 ) );

	at += 4;

	return value;

}

uint8_t loader::idb::library_reader::u8 ( ) {

	if ( failed || at >= end ) {

		failed = true;

		return 0;

	}

	return *at++;

}

const uint8_t* loader::idb::library_reader::text ( uint32_t& length ) {

	length = 0;

	if ( failed )
		return nullptr;

	const uint8_t* start = at;

	while ( at < end && *at )
		at++;

	if ( at >= end ) {

		failed = true;

		return nullptr;

	}

	length = static_cast < uint32_t > ( at - start );
	at++;

	return start;

}

void loader::idb::library_reader::skip ( uint64_t count ) {

	if ( failed || static_cast < uint64_t > ( end - at ) < count ) {

		failed = true;

		return;

	}

	at += count;

}

bool loader::idb::read_bucket_entries ( const uint8_t* data, uint64_t size, uint32_t count, bool keep, database& out ) {

	library_reader in;

	in.at = data;
	in.end = data + size;

	for ( uint32_t i = 0; i < count && !in.failed; i++ ) {

		uint32_t length = 0;

		in.u32 ( );

		const uint8_t* name = in.text ( length );
		uint32_t name_length = length;
		uint32_t ordinal = in.u32 ( );
		uint32_t type_length = 0;
		uint32_t fields_length = 0;
		const uint8_t* type = in.text ( type_length );

		in.text ( length );

		const uint8_t* fields = in.text ( fields_length );

		in.text ( length );
		in.u8 ( );

		if ( in.failed )
			return false;

		if ( !keep )
			continue;

		local_type& item = out.local_types.emplace ( );

		item.ordinal = ordinal;
		utf8_text ( name, name_length, item.name );

		for ( uint32_t k = 0; k < type_length; k++ )
			item.type.push ( type [ k ] );

		for ( uint32_t k = 0; k < fields_length; k++ )
			item.fields.push ( fields [ k ] );

	}

	return !in.failed && in.at == in.end;

}

bool loader::idb::read_bucket ( library_reader& in, uint32_t flags, bool keep, database& out, base::writer& problem ) {

	uint32_t count = in.u32 ( );
	uint32_t size = in.u32 ( );

	if ( in.failed )
		return false;

	if ( !( flags & library_zip ) ) {

		const uint8_t* body = in.at;

		in.skip ( size );

		if ( in.failed )
			return false;

		if ( !read_bucket_entries ( body, size, count, keep, out ) && keep )
			problem.add ( L"A type library bucket didn't parse cleanly. " );

		return true;

	}

	uint32_t packed_size = in.u32 ( );
	const uint8_t* body = in.at;

	in.skip ( packed_size );

	if ( in.failed )
		return false;

	base::list < uint8_t > plain;

	if ( !unpack_section ( body, packed_size, plain ) || plain.size ( ) != size ) {

		problem.add ( L"A compressed type library bucket didn't unpack. " );

		return false;

	}

	if ( !read_bucket_entries ( plain.data ( ), plain.size ( ), count, keep, out ) && keep )
		problem.add ( L"A type library bucket didn't parse cleanly. " );

	return true;

}

bool loader::idb::read_library ( const uint8_t* data, uint64_t size, database& out, base::writer& problem ) {

	library_reader in;

	in.at = data;
	in.end = data + size;

	if ( size < 16 || memcmp ( data, "IDATIL", 6 ) != 0 ) {

		problem.add ( L"The TIL section has no IDATIL signature." );

		return false;

	}

	in.skip ( 6 );

	uint32_t format = in.u32 ( );
	uint32_t flags = in.u32 ( );

	in.skip ( in.u8 ( ) );
	in.skip ( in.u8 ( ) );
	in.skip ( 6 );

	if ( flags & library_extra_sizes )
		in.skip ( 3 );

	if ( flags & library_long_double )
		in.skip ( 1 );

	if ( in.failed || format < 0x10 ) {

		problem.add ( L"The TIL section uses a layout Plumb doesn't know (format " ).number ( format ).add ( L")." );

		return false;

	}

	if ( !read_bucket ( in, flags, false, out, problem ) )
		return false;

	if ( flags & library_ordinals )
		in.u32 ( );

	if ( !read_bucket ( in, flags, true, out, problem ) )
		return false;

	base::sort ( out.local_types.data ( ), out.local_types.count ( ), [ ] ( const local_type& a, const local_type& b ) { return a.ordinal < b.ordinal; } );

	return true;

}
