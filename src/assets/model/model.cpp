#include "assets/model/model.h"
#include "assets/vpk/vpk.h"
#include "assets/pak/pak.h"
#include "assets/iostore/iostore.h"
#include "assets/unity/unity.h"
#include "base/strings/strings.h"
#include "base/inflate/inflate.h"

const wchar_t* assets::format_name ( archive_format format ) {

	switch ( format ) {

	case archive_format::VPK:
		return L"Source VPK";

	case archive_format::PAK:
		return L"Unreal .pak";

	case archive_format::IOSTORE:
		return L"Unreal IoStore";

	case archive_format::UNITY_BUNDLE:
		return L"Unity bundle";

	case archive_format::UNITY_SERIALIZED:
		return L"Unity assets file";

	case archive_format::NONE:
		break;

	}

	return L"unknown";

}

const wchar_t* assets::kind_name ( asset_kind kind ) {

	switch ( kind ) {

	case asset_kind::TEXT:
		return L"text";

	case asset_kind::TEXTURE:
		return L"texture";

	case asset_kind::MESH:
		return L"mesh";

	case asset_kind::SOUND:
		return L"sound";

	case asset_kind::OTHER:
		break;

	}

	return L"other";

}

bool assets::ends_with_folded ( const wchar_t* text, const wchar_t* suffix ) {

	int32_t length = base::text_length ( text );
	int32_t tail = base::text_length ( suffix );

	return length >= tail && base::compare_folded ( text + length - tail, suffix ) == 0;

}

assets::asset_kind assets::classify_asset ( const wchar_t* path, const uint8_t* head, int32_t size ) {

	if ( ends_with_folded ( path, L".png" ) || ends_with_folded ( path, L".tga" ) || ends_with_folded ( path, L".dds" ) || ends_with_folded ( path, L".vtf" ) || ends_with_folded ( path, L".bmp" ) || ends_with_folded ( path, L".jpg" ) || ends_with_folded ( path, L".ubulk" ) )
		return asset_kind::TEXTURE;

	if ( ends_with_folded ( path, L".wav" ) || ends_with_folded ( path, L".ogg" ) || ends_with_folded ( path, L".mp3" ) || ends_with_folded ( path, L".wem" ) || ends_with_folded ( path, L".fsb" ) )
		return asset_kind::SOUND;

	if ( ends_with_folded ( path, L".obj" ) || ends_with_folded ( path, L".stl" ) || ends_with_folded ( path, L".mdl" ) || ends_with_folded ( path, L".vvd" ) || ends_with_folded ( path, L".fbx" ) )
		return asset_kind::MESH;

	if ( ends_with_folded ( path, L".txt" ) || ends_with_folded ( path, L".cfg" ) || ends_with_folded ( path, L".json" ) || ends_with_folded ( path, L".ini" ) || ends_with_folded ( path, L".xml" ) || ends_with_folded ( path, L".lua" ) || ends_with_folded ( path, L".nut" ) || ends_with_folded ( path, L".res" ) || ends_with_folded ( path, L".vmt" ) || ends_with_folded ( path, L".csv" ) )
		return asset_kind::TEXT;

	if ( size >= 4 && head [ 0 ] == 0x89 && head [ 1 ] == 'P' && head [ 2 ] == 'N' && head [ 3 ] == 'G' )
		return asset_kind::TEXTURE;

	if ( size >= 4 && head [ 0 ] == 'R' && head [ 1 ] == 'I' && head [ 2 ] == 'F' && head [ 3 ] == 'F' )
		return asset_kind::SOUND;

	if ( size >= 3 && head [ 0 ] == 'D' && head [ 1 ] == 'D' && head [ 2 ] == 'S' )
		return asset_kind::TEXTURE;

	int32_t printable = 0;
	int32_t limit = size < 64 ? size : 64;

	for ( int32_t i = 0; i < limit; i++ )
		printable += ( head [ i ] >= 32 && head [ i ] < 127 ) || head [ i ] == 10 || head [ i ] == 13 || head [ i ] == 9 ? 1 : 0;

	return limit >= 8 && printable * 10 >= limit * 9 ? asset_kind::TEXT : asset_kind::OTHER;

}

void assets::widen_ascii ( const char* text, int32_t length, base::text& out ) {

	base::writer made;

	for ( int32_t i = 0; i < length && text [ i ]; i++ )
		made.add ( static_cast < wchar_t > ( static_cast < uint8_t > ( text [ i ] ) ) );

	out.set ( made.text ( ) );

}

uint32_t assets::read_u16 ( const uint8_t* data ) {

	return static_cast < uint32_t > ( data [ 0 ] ) | ( static_cast < uint32_t > ( data [ 1 ] ) << 8 );

}

uint32_t assets::read_u32 ( const uint8_t* data ) {

	return read_u16 ( data ) | ( read_u16 ( data + 2 ) << 16 );

}

uint64_t assets::read_u64 ( const uint8_t* data ) {

	return static_cast < uint64_t > ( read_u32 ( data ) ) | ( static_cast < uint64_t > ( read_u32 ( data + 4 ) ) << 32 );

}

uint32_t assets::read_u32_big ( const uint8_t* data ) {

	return ( static_cast < uint32_t > ( data [ 0 ] ) << 24 ) | ( static_cast < uint32_t > ( data [ 1 ] ) << 16 ) | ( static_cast < uint32_t > ( data [ 2 ] ) << 8 ) | data [ 3 ];

}

bool assets::extract_asset ( const asset_archive& archive, int32_t index, base::list < uint8_t >& out ) {

	out.clear ( );

	if ( index < 0 || index >= archive.entries.count ( ) )
		return false;

	const asset_entry& entry = archive.entries [ static_cast < size_t > ( index ) ];

	switch ( archive.format ) {

	case archive_format::VPK:
		return extract_vpk ( archive, entry, out );

	case archive_format::PAK:
		return extract_pak ( archive, entry, out );

	case archive_format::IOSTORE:
		return extract_iostore ( archive, entry, out );

	case archive_format::UNITY_BUNDLE:
	case archive_format::UNITY_SERIALIZED:
		return extract_unity ( archive, entry, out );

	case archive_format::NONE:
		break;

	}

	return false;

}

void assets::classify_entries ( asset_archive& archive ) {

	for ( int32_t i = 0; i < archive.entries.count ( ) && i < 5000; i++ ) {

		asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];
		base::list < uint8_t > head;

		if ( entry.kind == asset_kind::OTHER && entry.size <= 1048576 && extract_asset ( archive, i, head ) )
			entry.kind = classify_asset ( entry.path.get ( ), head.data ( ), head.count ( ) );

	}

}

bool assets::open_archive ( const uint8_t* data, uint64_t size, const wchar_t* name, asset_archive& out ) {

	out = asset_archive ( );
	out.name.set ( name );

	for ( uint64_t i = 0; i < size; i++ )
		out.data.push ( data [ i ] );

	if ( open_vpk ( out.data.data ( ), size, out ) || open_pak ( out.data.data ( ), size, out ) || open_iostore ( out.data.data ( ), size, out ) || open_unity ( out.data.data ( ), size, out ) ) {

		if ( out.format != archive_format::IOSTORE )
			classify_entries ( out );

		return true;

	}

	out = asset_archive ( );

	return false;

}