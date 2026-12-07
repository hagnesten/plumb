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

	case asset_kind::MATERIAL:
		return L"material";

	case asset_kind::PARTICLE:
		return L"particle";

	case asset_kind::ANIMATION:
		return L"animation";

	case asset_kind::DATA:
		return L"data";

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

	if ( ends_with_folded ( path, L".png" ) || ends_with_folded ( path, L".tga" ) || ends_with_folded ( path, L".dds" ) || ends_with_folded ( path, L".vtf" ) || ends_with_folded ( path, L".bmp" ) || ends_with_folded ( path, L".jpg" ) || ends_with_folded ( path, L".ubulk" ) || ends_with_folded ( path, L".vtex_c" ) )
		return asset_kind::TEXTURE;

	if ( ends_with_folded ( path, L".wav" ) || ends_with_folded ( path, L".ogg" ) || ends_with_folded ( path, L".mp3" ) || ends_with_folded ( path, L".wem" ) || ends_with_folded ( path, L".fsb" ) || ends_with_folded ( path, L".vsnd_c" ) )
		return asset_kind::SOUND;

	if ( ends_with_folded ( path, L".obj" ) || ends_with_folded ( path, L".stl" ) || ends_with_folded ( path, L".mdl" ) || ends_with_folded ( path, L".vvd" ) || ends_with_folded ( path, L".fbx" ) || ends_with_folded ( path, L".vmdl_c" ) || ends_with_folded ( path, L".vmesh_c" ) || ends_with_folded ( path, L".phy" ) || ends_with_folded ( path, L".vtx" ) )
		return asset_kind::MESH;

	if ( ends_with_folded ( path, L".vmat_c" ) || ends_with_folded ( path, L".vcompmat_c" ) )
		return asset_kind::MATERIAL;

	if ( ends_with_folded ( path, L".vpcf_c" ) )
		return asset_kind::PARTICLE;

	if ( ends_with_folded ( path, L".vnmclip_c" ) || ends_with_folded ( path, L".vnmgraph_c" ) || ends_with_folded ( path, L".vnmskel_c" ) || ends_with_folded ( path, L".vanim_c" ) || ends_with_folded ( path, L".vagrp_c" ) || ends_with_folded ( path, L".vseq_c" ) )
		return asset_kind::ANIMATION;

	if ( ends_with_folded ( path, L".vdata_c" ) || ends_with_folded ( path, L".vsndevts_c" ) || ends_with_folded ( path, L".vpost_c" ) || ends_with_folded ( path, L".vrman_c" ) || ends_with_folded ( path, L".vsmart_c" ) || ends_with_folded ( path, L".vsnap_c" ) || ends_with_folded ( path, L".vmix_c" ) || ends_with_folded ( path, L".vpulse_c" ) || ends_with_folded ( path, L".vrr_c" ) || ends_with_folded ( path, L".vsndstck_c" ) || ends_with_folded ( path, L".vsurf_c" ) || ends_with_folded ( path, L".vdsp_c" ) || ends_with_folded ( path, L".vts_c" ) )
		return asset_kind::DATA;

	if ( ends_with_folded ( path, L".vxml_c" ) || ends_with_folded ( path, L".vcss_c" ) || ends_with_folded ( path, L".vjs_c" ) || ends_with_folded ( path, L".vsvg_c" ) )
		return asset_kind::TEXT;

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

int32_t assets::compare_segment ( const wchar_t* a, int32_t a_length, const wchar_t* b, int32_t b_length ) {

	int32_t shared = a_length < b_length ? a_length : b_length;

	for ( int32_t i = 0; i < shared; i++ ) {

		wchar_t x = base::fold_case ( a [ i ] );
		wchar_t y = base::fold_case ( b [ i ] );

		if ( x != y )
			return x < y ? -1 : 1;

	}

	return a_length == b_length ? 0 : ( a_length < b_length ? -1 : 1 );

}

int32_t assets::compare_entries ( const asset_entry& a, const asset_entry& b, const sort_options& options ) {

	const wchar_t* left = a.path.get ( );
	const wchar_t* right = b.path.get ( );
	int32_t flip = options.descending ? -1 : 1;

	while ( true ) {

		const wchar_t* left_end = left;
		const wchar_t* right_end = right;

		while ( *left_end && *left_end != L'/' )
			left_end++;

		while ( *right_end && *right_end != L'/' )
			right_end++;

		bool left_folder = *left_end == L'/';
		bool right_folder = *right_end == L'/';
		int32_t names = compare_segment ( left, static_cast < int32_t > ( left_end - left ), right, static_cast < int32_t > ( right_end - right ) );

		if ( left_folder && right_folder && !names ) {

			left = left_end + 1;
			right = right_end + 1;

			continue;

		}

		if ( options.folders_first && left_folder != right_folder )
			return ( left_folder ? -1 : 1 ) * flip;

		if ( left_folder || right_folder || options.key == sort_key::NAME )
			return names ? names * ( options.key == sort_key::NAME ? flip : 1 ) : ( left_folder == right_folder ? 0 : ( left_folder ? -1 : 1 ) );

		int32_t keyed = 0;

		if ( options.key == sort_key::TYPE )
			keyed = static_cast < int32_t > ( a.kind ) == static_cast < int32_t > ( b.kind ) ? 0 : ( static_cast < int32_t > ( a.kind ) < static_cast < int32_t > ( b.kind ) ? -1 : 1 );
		else
			keyed = a.size == b.size ? 0 : ( a.size < b.size ? -1 : 1 );

		return keyed ? keyed * flip : names;

	}

}

void assets::sort_entries ( const asset_archive& archive, const sort_options& options, base::list < int32_t >& order ) {

	int32_t count = archive.entries.count ( );
	base::list < int32_t > scratch;

	order.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		order.push ( i );
		scratch.push ( i );

	}

	for ( int32_t width = 1; width < count; width *= 2 ) {

		for ( int32_t left = 0; left < count; left += 2 * width ) {

			int32_t middle = left + width < count ? left + width : count;
			int32_t right = left + 2 * width < count ? left + 2 * width : count;
			int32_t a = left;
			int32_t b = middle;
			int32_t at = left;

			while ( a < middle && b < right ) {

				bool take_left = compare_entries ( archive.entries [ static_cast < size_t > ( order [ static_cast < size_t > ( a ) ] ) ], archive.entries [ static_cast < size_t > ( order [ static_cast < size_t > ( b ) ] ) ], options ) <= 0;

				scratch [ static_cast < size_t > ( at++ ) ] = take_left ? order [ static_cast < size_t > ( a++ ) ] : order [ static_cast < size_t > ( b++ ) ];

			}

			while ( a < middle )
				scratch [ static_cast < size_t > ( at++ ) ] = order [ static_cast < size_t > ( a++ ) ];

			while ( b < right )
				scratch [ static_cast < size_t > ( at++ ) ] = order [ static_cast < size_t > ( b++ ) ];

		}

		for ( int32_t i = 0; i < count; i++ )
			order [ static_cast < size_t > ( i ) ] = scratch [ static_cast < size_t > ( i ) ];

	}

}

void assets::classify_entries ( asset_archive& archive ) {

	for ( int32_t i = 0; i < archive.entries.count ( ) && i < 5000; i++ ) {

		asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];
		base::list < uint8_t > head;

		if ( entry.kind == asset_kind::OTHER && entry.size <= 1048576 && extract_asset ( archive, i, head ) )
			entry.kind = classify_asset ( entry.path.get ( ), head.data ( ), head.count ( ) );

	}

}

const uint8_t* assets::main_bytes ( const asset_archive& archive, uint64_t& size ) {

	if ( archive.main_view.data ) {

		size = archive.main_view.size;

		return archive.main_view.data;

	}

	size = static_cast < uint64_t > ( archive.data.count ( ) );

	return archive.data.data ( );

}

bool assets::is_archive_path ( const wchar_t* path ) {

	const wchar_t* endings [ 6 ] = { L".vpk", L".pak", L".utoc", L".bundle", L".assets", L".unity3d" };

	for ( int32_t i = 0; i < 6; i++ ) {

		if ( ends_with_folded ( path, endings [ i ] ) )
			return true;

	}

	return false;

}

bool assets::entry_missing ( const asset_archive& archive, const asset_entry& entry ) {

	if ( archive.format != archive_format::VPK || entry.part < 0 || !entry.packed )
		return false;

	uint64_t room = 0;

	return !part_bytes ( archive, entry.part, room ) || entry.offset + entry.packed > room;

}

const uint8_t* assets::part_bytes ( const asset_archive& archive, int32_t index, uint64_t& size ) {

	size = 0;

	if ( index >= 0 && index < archive.part_views.count ( ) && archive.part_views [ static_cast < size_t > ( index ) ].data ) {

		size = archive.part_views [ static_cast < size_t > ( index ) ].size;

		return archive.part_views [ static_cast < size_t > ( index ) ].data;

	}

	if ( index >= 0 && index < archive.parts.count ( ) ) {

		size = static_cast < uint64_t > ( archive.parts [ static_cast < size_t > ( index ) ].count ( ) );

		return archive.parts [ static_cast < size_t > ( index ) ].data ( );

	}

	return nullptr;

}

bool assets::open_archive_view ( const uint8_t* data, uint64_t size, const wchar_t* name, asset_archive& out ) {

	out.name.set ( name );
	out.main_view.data = data;
	out.main_view.size = size;

	if ( open_vpk ( data, size, out ) || open_pak ( data, size, out ) || open_iostore ( data, size, out ) || open_unity ( data, size, out ) ) {

		for ( asset_entry& entry : out.entries )
			entry.kind = classify_asset ( entry.path.get ( ), nullptr, 0 );

		if ( out.format != archive_format::IOSTORE && out.format != archive_format::VPK )
			classify_entries ( out );

		return true;

	}

	return false;

}

void assets::release_archive ( asset_archive& archive ) {

	for ( platform::mapping& item : archive.maps )
		platform::unmap_file ( item );

	archive = asset_archive ( );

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