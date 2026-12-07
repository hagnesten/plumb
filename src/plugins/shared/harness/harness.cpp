#include "plugins/shared/harness/harness.h"
#include "platform/files/files.h"
#include "base/utf8/utf8.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

plugin::host* harness::bound = nullptr;

void harness::bind ( plugin::host& owner ) {

	bound = &owner;

}

const wchar_t* harness::argument ( const wchar_t* name ) {

	return bound ? bound->argument ( name ) : nullptr;

}

uint64_t harness::number_argument ( const wchar_t* name, uint64_t fallback ) {

	const wchar_t* text = argument ( name );

	if ( !text || !*text )
		return fallback;

	uint64_t value = 0;
	bool hex = text [ 0 ] == L'0' && ( text [ 1 ] == L'x' || text [ 1 ] == L'X' );
	int32_t digits = 0;

	for ( const wchar_t* at = text + ( hex ? 2 : 0 ); *at; at++ ) {

		wchar_t c = *at;
		uint32_t digit = 0;

		if ( c >= L'0' && c <= L'9' )
			digit = static_cast < uint32_t > ( c - L'0' );
		else if ( hex && c >= L'a' && c <= L'f' )
			digit = static_cast < uint32_t > ( c - L'a' + 10 );
		else if ( hex && c >= L'A' && c <= L'F' )
			digit = static_cast < uint32_t > ( c - L'A' + 10 );
		else
			return fallback;

		value = value * ( hex ? 16u : 10u ) + digit;
		digits++;

	}

	return digits ? value : fallback;

}

void harness::append ( base::list < char >& out, const base::writer& line ) {

	char utf8 [ 4200 ];
	int32_t length = base::utf8_from_wide ( line.text ( ), line.size ( ), utf8, 4199 );

	for ( int32_t i = 0; i < length; i++ )
		out.push ( utf8 [ i ] );

	out.push ( '\n' );

}

void harness::write_text ( const wchar_t* path, const base::list < char >& out ) {

	int64_t handle = platform::open_write ( path );

	if ( handle == platform::no_file )
		return;

	platform::write ( handle, out.data ( ), static_cast < uint64_t > ( out.size ( ) ) );
	platform::close ( handle );

}

void harness::map_archive_parts ( const wchar_t* path, assets::asset_archive& archive ) {

	int32_t length = base::text_length ( path );

	for ( int32_t part = 0; part < 1000 && assets::ends_with_folded ( path, L"_dir.vpk" ); part++ ) {

		base::writer sibling;
		platform::mapping part_map;
		assets::data_view& view = archive.part_views.emplace ( );

		for ( int32_t i = 0; i < length - 8; i++ )
			sibling.add ( path [ i ] );

		sibling.add ( L"_" ).add ( part < 100 ? L"0" : L"" ).add ( part < 10 ? L"0" : L"" ).number ( part ).add ( L".vpk" );

		if ( platform::exists ( sibling.text ( ) ) && platform::map_file ( sibling.text ( ), false, part_map ) && part_map.data ) {

			view.data = part_map.data;
			view.size = part_map.size;

		}

	}

}