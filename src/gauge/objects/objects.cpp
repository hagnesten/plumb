#include "gauge/objects/objects.h"
#include "analysis/rtti/rtti.h"
#include "analysis/classes/itanium/itanium.h"

bool gauge::read_ascii ( const source& from, uint64_t address, char* out, int32_t room ) {

	int32_t length = 0;

	while ( length < room - 1 ) {

		char chunk [ 32 ];

		if ( !from.read ( from.context, address + static_cast < uint64_t > ( length ), chunk, 32 ) && !from.read ( from.context, address + static_cast < uint64_t > ( length ), chunk, 1 ) )
			return false;

		for ( int32_t i = 0; i < 32 && length < room - 1; i++ ) {

			char c = chunk [ i ];

			if ( !c ) {

				out [ length ] = 0;

				return length > 0;

			}

			if ( c < 0x20 || c > 0x7E )
				return false;

			out [ length++ ] = c;

		}

	}

	return false;

}

bool gauge::msvc_object ( const source& from, uint64_t vtable, object_type& out ) {

	uint64_t pointer = static_cast < uint64_t > ( from.pointer_size );
	bool wide = pointer == 8;
	uint64_t locator = 0;
	uint32_t words [ 6 ] = { };

	if ( !read_pointer ( from, vtable - pointer, locator ) || !locator || !from.read ( from.context, locator, words, sizeof ( words ) ) )
		return false;

	if ( words [ 0 ] != ( wide ? 1u : 0u ) )
		return false;

	uint64_t image = wide ? locator - words [ 5 ] : 0;

	if ( wide && ( !words [ 5 ] || ( image & 0xFFFF ) ) )
		return false;

	uint64_t type = image + words [ 3 ];
	uint64_t hierarchy = image + words [ 4 ];
	char mangled [ 512 ];
	wchar_t name [ 512 ];

	if ( !read_ascii ( from, type + pointer * 2, mangled, 512 ) || mangled [ 0 ] != '.' || mangled [ 1 ] != '?' || mangled [ 2 ] != 'A' )
		return false;

	analysis::demangle ( mangled, name, 512 );
	out = object_type ( );
	out.name.set ( name );
	out.vtable = vtable;
	out.locator = locator;
	out.offset = static_cast < int64_t > ( words [ 1 ] );

	uint32_t shape [ 4 ] = { };

	if ( !from.read ( from.context, hierarchy, shape, sizeof ( shape ) ) || shape [ 2 ] > 64 )
		return true;

	uint64_t array = image + shape [ 3 ];

	for ( uint32_t b = 1; b < shape [ 2 ]; b++ ) {

		uint32_t descriptor = 0;
		uint32_t base_type = 0;

		if ( !from.read ( from.context, array + b * 4, &descriptor, 4 ) || !from.read ( from.context, image + descriptor, &base_type, 4 ) )
			break;

		if ( !read_ascii ( from, image + base_type + pointer * 2, mangled, 512 ) )
			break;

		analysis::demangle ( mangled, name, 512 );
		out.bases.emplace ( ).set ( name );

	}

	return true;

}

bool gauge::itanium_name ( const source& from, uint64_t typeinfo, wchar_t* out, int32_t room ) {

	uint64_t text = 0;
	char raw [ 512 ];

	return read_pointer ( from, typeinfo + static_cast < uint64_t > ( from.pointer_size ), text ) && text && read_ascii ( from, text, raw, 512 ) && analysis::itanium_type_name ( raw, out, room );

}

bool gauge::itanium_object ( const source& from, uint64_t vtable, object_type& out ) {

	uint64_t pointer = static_cast < uint64_t > ( from.pointer_size );
	uint64_t typeinfo = 0;
	uint64_t top = 0;
	wchar_t name [ 512 ];

	if ( !read_pointer ( from, vtable - pointer, typeinfo ) || !typeinfo || !read_pointer ( from, vtable - pointer * 2, top ) )
		return false;

	int64_t signed_top = pointer == 8 ? static_cast < int64_t > ( top ) : static_cast < int64_t > ( static_cast < int32_t > ( top ) );

	if ( signed_top > 0 || signed_top < -0x100000 || signed_top % static_cast < int64_t > ( pointer ) || !itanium_name ( from, typeinfo, name, 512 ) )
		return false;

	out = object_type ( );
	out.name.set ( name );
	out.vtable = vtable;
	out.locator = typeinfo;
	out.offset = -signed_top;
	out.itanium = true;

	uint64_t single = 0;

	if ( read_pointer ( from, typeinfo + pointer * 2, single ) && single && itanium_name ( from, single, name, 512 ) ) {

		out.bases.emplace ( ).set ( name );

		return true;

	}

	uint32_t head [ 2 ] = { };

	if ( !from.read ( from.context, typeinfo + pointer * 2, head, sizeof ( head ) ) || head [ 0 ] > 3 || !head [ 1 ] || head [ 1 ] > 64 )
		return true;

	for ( uint32_t b = 0; b < head [ 1 ]; b++ ) {

		uint64_t entry = 0;

		if ( !read_pointer ( from, typeinfo + pointer * 2 + 8 + b * pointer * 2, entry ) || !entry || !itanium_name ( from, entry, name, 512 ) )
			break;

		out.bases.emplace ( ).set ( name );

	}

	return true;

}

bool gauge::identify_object ( const source& from, uint64_t object, object_type& out ) {

	uint64_t vtable = 0;
	uint64_t first = 0;

	if ( !source_ready ( from ) || !read_pointer ( from, object, vtable ) || vtable < 0x10000 || !read_pointer ( from, vtable, first ) || !first )
		return false;

	return msvc_object ( from, vtable, out ) || itanium_object ( from, vtable, out );

}
