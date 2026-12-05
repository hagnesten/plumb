#include "analysis/classes/itanium/itanium.h"
#include "demangle/demangle/demangle.h"
#include "base/strings/strings.h"

bool analysis::itanium_type_name ( const char* raw, wchar_t* out, int32_t room ) {

	if ( !raw || !( ( raw [ 0 ] >= '1' && raw [ 0 ] <= '9' ) || raw [ 0 ] == 'N' || raw [ 0 ] == 'S' ) )
		return false;

	char mangled [ 520 ] = { '_', 'Z', 'T', 'S' };
	int32_t length = 4;

	for ( const char* at = raw; *at; at++ ) {

		char c = *at;

		if ( !( ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || ( c >= '0' && c <= '9' ) || c == '_' || c == '$' || c == '.' ) || length >= 519 )
			return false;

		mangled [ length++ ] = c;

	}

	mangled [ length ] = 0;

	wchar_t text [ 600 ];

	if ( !demangle::demangle ( mangled, text, 600 ) )
		return false;

	const wchar_t* lead = L"typeinfo name for ";
	int32_t skip = 0;

	while ( lead [ skip ] && text [ skip ] == lead [ skip ] )
		skip++;

	if ( lead [ skip ] || !text [ skip ] )
		return false;

	base::copy_text ( text + skip, out, room );

	return true;

}

bool analysis::itanium_type_info ( const class_reader& reader, uint64_t typeinfo, wchar_t* out, int32_t room ) {

	uint64_t name = 0;
	char raw [ 512 ];

	if ( !reader.read_pointer ( typeinfo + reader.pointer, name ) || !name || !reader.data_address ( name ) )
		return false;

	return reader.read_text ( name, raw, 512 ) && itanium_type_name ( raw, out, room );

}

void analysis::itanium_bases ( const class_reader& reader, uint64_t typeinfo, database& db, class_info& item ) {

	uint32_t pointer = reader.pointer;
	uint64_t single = 0;
	wchar_t name [ 512 ];

	if ( reader.read_pointer ( typeinfo + pointer * 2, single ) && single && reader.data_address ( single ) && itanium_type_info ( reader, single, name, 512 ) ) {

		db.class_bases.push ( base::text ( name ) );
		item.base_count++;

		return;

	}

	uint32_t flags = 0;
	uint32_t count = 0;
	uint64_t list = typeinfo + pointer * 2;

	if ( !reader.read_u32 ( list, flags ) || !reader.read_u32 ( list + 4, count ) || flags > 3 || !count || count > 64 )
		return;

	for ( uint32_t b = 0; b < count; b++ ) {

		uint64_t entry = 0;

		if ( !reader.read_pointer ( list + 8 + static_cast < uint64_t > ( b ) * pointer * 2, entry ) || !entry || !reader.data_address ( entry ) || !itanium_type_info ( reader, entry, name, 512 ) )
			break;

		db.class_bases.push ( base::text ( name ) );
		item.base_count++;

	}

}

void analysis::find_itanium_classes ( database& db, const class_reader& reader ) {

	if ( !reader.image )
		return;

	const loader::binary& image = *reader.image;
	uint32_t pointer = reader.pointer;
	wchar_t name [ 512 ];

	for ( int32_t s = 1; s < image.sections.count ( ); s++ ) {

		const loader::section& section = image.sections [ static_cast < size_t > ( s ) ];

		if ( section.type == loader::kind::CODE || !section.raw )
			continue;

		uint64_t raw = base::min ( section.raw, image.size - section.offset );

		for ( uint64_t p = pointer * 2; p + pointer <= raw; p += pointer ) {

			uint64_t point = section.address + p;
			uint64_t first = 0;
			uint64_t typeinfo = 0;
			uint64_t top = 0;

			if ( !reader.code_pointer ( point, first ) )
				continue;

			if ( !reader.read_pointer ( point - pointer, typeinfo ) || !typeinfo || !reader.data_address ( typeinfo ) )
				continue;

			reader.read_pointer ( point - pointer * 2, top );

			int64_t signed_top = pointer == 8 ? static_cast < int64_t > ( top ) : static_cast < int64_t > ( static_cast < int32_t > ( top ) );

			if ( signed_top > 0 || signed_top < -0x100000 || signed_top % pointer )
				continue;

			if ( !itanium_type_info ( reader, typeinfo, name, 512 ) || db.class_at_vtable ( point ) >= 0 )
				continue;

			class_info& item = db.classes.emplace ( );

			item.name.set ( name );
			item.locator = typeinfo;
			item.vtable = point;
			item.offset = static_cast < int32_t > ( -signed_top );
			item.source = class_source::ITANIUM_RTTI;
			item.first_base = db.class_bases.count ( );

			for ( int32_t k = 0; k < 4096; k++ ) {

				uint64_t slot = point + static_cast < uint64_t > ( k ) * pointer;
				uint64_t entry = 0;

				if ( !reader.code_pointer ( slot, entry ) || image.section_at ( slot ) != s )
					break;

				if ( k > 0 ) {

					int32_t first_ref = 0;
					int32_t ref_count = 0;

					db.refs_to ( slot, first_ref, ref_count );

					if ( ref_count )
						break;

				}

				item.methods++;

			}

			itanium_bases ( reader, typeinfo, db, item );

		}

	}

}
