#include "loader/idb/locate/locate.h"
#include "loader/idb/header/header.h"
#include "base/inflate/inflate.h"
#include "base/strings/strings.h"
#include "platform/files/files.h"

const wchar_t* const loader::idb::input_extensions [ 10 ] = { L"", L".exe", L".dll", L".sys", L".elf", L".so", L".bin", L".efi", L".ocx", L".o" };

int32_t loader::idb::input_match ( const database& data, const wchar_t* path ) {

	if ( !path || !path [ 0 ] || !platform::exists ( path ) || platform::is_folder ( path ) || is_database_file ( path ) )
		return -1;

	platform::mapping view;

	if ( !platform::map_file ( path, false, view ) )
		return -1;

	int32_t result = 0;

	if ( !data.input_size || view.size == data.input_size ) {

		result = 1;

		if ( data.input_crc && base::crc32 ( view.data, view.size ) == data.input_crc )
			result = 2;
		else if ( data.input_crc )
			result = 0;

	}

	platform::unmap_file ( view );

	return result;

}

bool loader::idb::find_input ( const database& data, const wchar_t* database_path, base::writer& found, base::writer& report ) {

	base::writer candidates [ 16 ];
	int32_t count = 0;
	const wchar_t* stored = data.input_path.get ( );
	const wchar_t* leaf = stored;

	for ( const wchar_t* at = stored; *at; at++ ) {

		if ( *at == L'\\' || *at == L'/' )
			leaf = at + 1;

	}

	int32_t cut = -1;

	for ( int32_t i = 0; database_path [ i ]; i++ ) {

		if ( database_path [ i ] == L'\\' || database_path [ i ] == L'/' )
			cut = i;

	}

	if ( stored [ 0 ] )
		candidates [ count++ ].add ( stored );

	if ( leaf [ 0 ] ) {

		for ( int32_t i = 0; i <= cut; i++ )
			candidates [ count ].add ( database_path [ i ] );

		candidates [ count++ ].add ( leaf );

	}

	int32_t length = base::text_length ( database_path );

	if ( length > 4 && database_path [ length - 4 ] == L'.' ) {

		for ( const wchar_t* extension : input_extensions ) {

			if ( count >= 16 )
				break;

			for ( int32_t i = 0; i < length - 4; i++ )
				candidates [ count ].add ( database_path [ i ] );

			candidates [ count++ ].add ( extension );

		}

	}

	int32_t best = -1;
	int32_t best_score = -1;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t score = input_match ( data, candidates [ i ].text ( ) );

		if ( score > best_score ) {

			best = i;
			best_score = score;

		}

		if ( score == 2 )
			break;

	}

	if ( best < 0 || best_score < 0 ) {

		report.add ( L"Couldn't find the analyzed file" );

		if ( stored [ 0 ] )
			report.add ( L" " ).add ( stored );

		report.add ( L" at its stored path or next to the database." );

		return false;

	}

	found.add ( candidates [ best ].text ( ) );

	if ( best_score == 0 )
		report.add ( L"The file " ).add ( found.text ( ) ).add ( L" differs from the one IDA analyzed (size or CRC32), so names and comments may land on the wrong code." );
	else if ( best_score == 1 )
		report.add ( L"Matched " ).add ( found.text ( ) ).add ( L" by size; the database stores no CRC32 to confirm it." );
	else
		report.add ( L"Matched " ).add ( found.text ( ) ).add ( L" by size and CRC32." );

	return true;

}
