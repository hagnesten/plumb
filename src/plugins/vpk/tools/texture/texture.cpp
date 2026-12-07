#include "plugins/vpk/tools/texture/texture.h"
#include "assets/exr/exr.h"
#include "render/png/png.h"
#include "base/files/files.h"

void vpk::browser::assets_load_texture_view ( ) {

	assets_is_texture = false;
	assets_tex_vtex = assets::read_vtex_layout ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_vtex );
	assets_tex_surface = 0;
	assets_tex_mip = 0;
	assets_tex_channels = assets::channel_red | assets::channel_green | assets::channel_blue;
	assets_tex_zoom = 0.0f;
	assets_tex_center = math::vec2 ( 0.5f, 0.5f );

	if ( !assets_tex_vtex ) {

		assets_tex_problem.set ( L"Not a compiled Source 2 texture." );
		assets_is_texture = true;
		assets_tex_image = assets::texture_image ( );
		assets_tex_revision++;

		return;

	}

	while ( assets_tex_mip + 1 < assets_vtex.info.mips && assets::vtex_level_width ( assets_vtex, assets_tex_mip ) > assets_texture_start )
		assets_tex_mip++;

	assets_is_texture = true;
	assets_decode_texture ( );

}

void vpk::browser::assets_picture_texture ( const loader::picture& picture ) {

	assets_is_texture = true;
	assets_tex_vtex = false;
	assets_tex_mip = 0;
	assets_tex_surface = 0;
	assets_tex_zoom = 0.0f;
	assets_tex_center = math::vec2 ( 0.5f, 0.5f );
	assets_tex_problem.set ( L"" );
	assets_tex_image = assets::texture_image ( );
	assets_tex_image.width = picture.width;
	assets_tex_image.height = picture.height;
	assets_tex_image.rgba.resize_raw ( static_cast < size_t > ( picture.width ) * picture.height * 4 );

	for ( int32_t i = 0; i < picture.width * picture.height; i++ ) {

		assets_tex_image.rgba [ static_cast < size_t > ( i * 4 ) ] = picture.bgra [ static_cast < size_t > ( i * 4 + 2 ) ];
		assets_tex_image.rgba [ static_cast < size_t > ( i * 4 + 1 ) ] = picture.bgra [ static_cast < size_t > ( i * 4 + 1 ) ];
		assets_tex_image.rgba [ static_cast < size_t > ( i * 4 + 2 ) ] = picture.bgra [ static_cast < size_t > ( i * 4 ) ];
		assets_tex_image.rgba [ static_cast < size_t > ( i * 4 + 3 ) ] = picture.bgra [ static_cast < size_t > ( i * 4 + 3 ) ];

	}

	assets_texture_display ( );

}

void vpk::browser::assets_decode_texture ( ) {

	assets_tex_problem.set ( L"" );

	if ( !assets::decode_vtex_image ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_vtex, assets_tex_mip, assets_tex_surface, assets_tex_image, assets_tex_problem ) )
		assets_tex_image = assets::texture_image ( );

	assets_texture_display ( );

}

void vpk::browser::assets_texture_display ( ) {

	assets_tex_bgra.clear ( );

	if ( assets_tex_image.width > 0 && assets_tex_image.height > 0 )
		assets::texture_display ( assets_tex_image, assets_tex_channels, assets_tex_exposure, assets_tex_bgra );

	assets_tex_revision++;
	redraw ( 2 );

}

void vpk::browser::assets_export_texture ( ) {

	if ( assets_pick < 0 || assets_pick >= assets_archive.entries.count ( ) || !assets_tex_image.width ) {

		assets_note.set ( L"There is no decoded texture to export." );

		return;

	}

	if ( !assets_folder.length ) {

		assets_note.set ( L"Type the folder to export into first." );

		return;

	}

	const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( assets_pick ) ].path.get ( );
	const wchar_t* leaf = path;
	base::writer target;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'/' ? at + 1 : leaf;

	target.add ( assets_folder.text ).add ( L"\\" );

	for ( const wchar_t* at = leaf; *at && *at != L'.'; at++ )
		target.add ( *at );

	if ( assets_tex_mip > 0 )
		target.add ( L"_mip" ).number ( assets_tex_mip );

	if ( assets_tex_surface > 0 )
		target.add ( L"_" ).number ( assets_tex_surface );

	bool written = false;

	if ( assets_tex_image.hdr ) {

		base::list < uint8_t > exr;

		target.add ( L".exr" );
		written = assets::build_exr ( assets_tex_image.rgbaf.data ( ), assets_tex_image.width, assets_tex_image.height, exr ) && files::write ( target.text ( ), reinterpret_cast < const char* > ( exr.data ( ) ), exr.count ( ) );

	} else {

		base::list < uint8_t > bgra;

		target.add ( L".png" );
		assets::texture_display ( assets_tex_image, assets_tex_channels, 0.0f, bgra );
		written = render::write_png ( target.text ( ), bgra.data ( ), assets_tex_image.width, assets_tex_image.height );

	}

	assets_note.set ( written ? base::writer ( ).add ( L"Saved " ).add ( target.text ( ) ).text ( ) : L"The texture could not be written. Check that the folder exists." );

}