#include "ui/tools/assets/model/model.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

int32_t ui::app::assets_find_entry ( const wchar_t* path ) {

	for ( int32_t i = 0; i < assets_archive.entries.count ( ); i++ ) {

		if ( !base::compare_folded ( assets_archive.entries [ static_cast < size_t > ( i ) ].path.get ( ), path ) )
			return i;

	}

	return -1;

}

void ui::app::assets_capture_entry ( const wchar_t* path, const wchar_t* entry ) {

	base::copy_text ( path, assets_path.text, 256 );
	assets_path.length = base::text_length ( assets_path.text );
	assets_open ( path );
	assets_select ( assets_find_entry ( entry ) );

}

void ui::app::assets_capture_skin ( const wchar_t* name ) {

	for ( int32_t i = 0; i < assets_skins.count ( ); i++ ) {

		if ( base::contains_folded ( assets_archive.entries [ static_cast < size_t > ( assets_skins [ static_cast < size_t > ( i ) ] ) ].path.get ( ), name ) ) {

			assets_pick_skin ( i );

			return;

		}

	}

}

void ui::app::assets_frame_model ( ) {

	float half [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		half [ i ] = ( assets_model.high [ i ] - assets_model.low [ i ] ) * 0.5f;
		assets_camera.center [ i ] = ( assets_model.high [ i ] + assets_model.low [ i ] ) * 0.5f;

	}

	float sine = 0.0f;
	float cosine = 1.0f;

	math::sin_cos ( assets_camera.field * 0.5f, sine, cosine );

	float vertical = cosine > 0.0f ? sine / cosine : 1.0f;
	float horizontal = vertical * base::max ( assets_view_aspect, 0.2f );
	float across = math::sqrt ( half [ 0 ] * half [ 0 ] + half [ 2 ] * half [ 2 ] );

	assets_camera.distance = base::max ( base::max ( across / horizontal, half [ 1 ] / vertical ), 1.0f ) * assets_frame_margin;
	assets_camera.yaw = 0.6f;
	assets_camera.pitch = 0.3f;

}

bool ui::app::assets_load_texture ( const wchar_t* material ) {

	assets_skin_pixels.clear ( );
	assets_skin_info = assets::vtex_info ( );
	assets_skin_revision++;

	if ( !material || !*material )
		return false;

	int32_t material_entry = assets_find_entry ( base::writer ( ).add ( material ).add ( base::ends_with_folded ( material, L"_c" ) ? L"" : L"_c" ).text ( ) );
	base::list < uint8_t > bytes;
	base::text texture;

	if ( material_entry < 0 || !assets::extract_asset ( assets_archive, material_entry, bytes ) )
		return false;

	if ( !assets::material_texture ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), texture ) )
		return false;

	int32_t texture_entry = assets_find_entry ( texture.get ( ) );
	base::text problem;

	bytes.clear ( );

	if ( texture_entry < 0 || !assets::extract_asset ( assets_archive, texture_entry, bytes ) )
		return false;

	return assets::vtex_top_level ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), assets_skin_info, assets_skin_pixels, problem );

}

void ui::app::assets_pick_skin ( int32_t skin ) {

	assets_skin = skin >= 0 && skin < assets_skins.count ( ) ? skin : -1;

	if ( assets_skin < 0 ) {

		assets_load_texture ( assets_model.parts.empty ( ) ? nullptr : assets_model.parts [ 0 ].material.get ( ) );

		return;

	}

	if ( !assets_load_texture ( assets_archive.entries [ static_cast < size_t > ( assets_skins [ static_cast < size_t > ( assets_skin ) ] ) ].path.get ( ) ) )
		assets_note.set ( L"That skin has no colour texture this viewer can show." );

}

void ui::app::assets_load_model ( int32_t index ) {

	assets_has_model = assets::load_vmdl ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_model, assets_problem );
	assets_model_revision++;
	assets_skins.clear ( );
	assets_skin = -1;

	if ( !assets_has_model )
		return;

	assets_vertices = assets_model.vertices.count ( );
	assets_faces = assets_model.indices.count ( ) / 3;
	assets_frame_model ( );
	assets_frame_pending = true;

	const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( );
	int32_t start = base::find_folded ( path, L"weapons/models/" );
	base::writer suffix;

	if ( start >= 0 ) {

		suffix.add ( L"_" );

		for ( const wchar_t* at = path + start + 15; *at && *at != L'/'; at++ )
			suffix.add ( *at );

		suffix.add ( L".vmat_c" );

		for ( int32_t i = 0; i < assets_archive.entries.count ( ) && assets_skins.count ( ) < assets_skin_limit; i++ ) {

			const wchar_t* candidate = assets_archive.entries [ static_cast < size_t > ( i ) ].path.get ( );

			if ( base::contains_folded ( candidate, L"customization/paints/vmats/" ) && base::ends_with_folded ( candidate, suffix.text ( ) ) )
				assets_skins.push ( i );

		}

	}

	assets_pick_skin ( -1 );

}