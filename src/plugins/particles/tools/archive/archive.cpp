#include "plugins/particles/tools/archive/archive.h"
#include "plugins/shared/harness/harness.h"
#include "assets/texture/texture.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

particles::local_archive::~local_archive ( ) {

	if ( ready )
		assets::release_archive ( files );

}

bool particles::local_archive::open ( const wchar_t* path ) {

	if ( ready )
		assets::release_archive ( files );

	ready = platform::map_file ( path, false, map ) && assets::open_archive_view ( map.data, map.size, L"local", files );

	if ( ready )
		harness::map_archive_parts ( path, files );

	return ready;

}

const assets::asset_archive* particles::local_archive::archive ( ) const {

	return ready ? &files : nullptr;

}

int32_t particles::local_archive::find ( const wchar_t* path ) {

	for ( int32_t i = 0; ready && path && i < files.entries.count ( ); i++ )
		if ( !base::compare_folded ( files.entries [ static_cast < size_t > ( i ) ].path.get ( ), path ) )
			return i;

	return -1;

}

bool particles::local_archive::extract ( int32_t entry, base::list < uint8_t >& out ) {

	return ready && entry >= 0 && entry < files.entries.count ( ) && !assets::entry_missing ( files, files.entries [ static_cast < size_t > ( entry ) ] ) && assets::extract_asset ( files, entry, out );

}

int32_t particles::local_archive::picked ( ) const {

	return -1;

}

bool particles::local_archive::read_bytes ( const wchar_t* path, base::list < uint8_t >& out ) {

	return extract ( find ( path ), out );

}

bool particles::local_archive::read_map ( const wchar_t* texture, stage::model_map& out ) {

	out = stage::model_map ( );

	base::writer compiled;
	base::list < uint8_t > bytes;
	assets::vtex_layout layout;
	assets::texture_image image;
	base::text problem;

	compiled.add ( texture ).add ( base::ends_with_folded ( texture, L"_c" ) ? L"" : L"_c" );

	if ( !read_bytes ( compiled.text ( ), bytes ) || !assets::read_vtex_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) )
		return false;

	int32_t mip = 0;

	while ( mip + 1 < layout.info.mips && assets::vtex_level_width ( layout, mip ) > local_texture_limit )
		mip++;

	if ( !assets::decode_vtex_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, mip, 0, image, problem ) )
		return false;

	assets::texture_display ( image, assets::channel_red | assets::channel_green | assets::channel_blue | assets::channel_alpha, 0.0f, out.pixels );
	out.width = image.width;
	out.height = image.height;
	out.format = 9;

	return !out.pixels.empty ( );

}