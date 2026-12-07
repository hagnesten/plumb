#include "plugins/vpk/tools/gltf/gltf.h"
#include "assets/gltf/gltf.h"
#include "assets/vmat/vmat.h"
#include "render/png/png.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

bool vpk::browser::assets_texture_png ( const wchar_t* texture, int32_t kind, base::list < uint8_t >& png ) {

	png.clear ( );

	if ( !texture || !*texture )
		return false;

	int32_t entry = assets_find_entry ( base::writer ( ).add ( texture ).add ( base::ends_with_folded ( texture, L"_c" ) ? L"" : L"_c" ).text ( ) );
	base::list < uint8_t > bytes;
	assets::vtex_layout layout;
	assets::texture_image image;
	base::text problem;

	if ( entry < 0 || !assets::extract_asset ( assets_archive, entry, bytes ) || !assets::read_vtex_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) )
		return false;

	int32_t mip = 0;

	while ( mip + 1 < layout.info.mips && assets::vtex_level_width ( layout, mip ) > gltf_texture_limit )
		mip++;

	if ( !assets::decode_vtex_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, mip, 0, image, problem ) )
		return false;

	base::list < uint8_t > bgra;

	assets::texture_display ( image, assets::channel_red | assets::channel_green | assets::channel_blue | assets::channel_alpha, 0.0f, bgra );

	if ( bgra.count ( ) < static_cast < size_t > ( image.width ) * static_cast < size_t > ( image.height ) * 4 )
		return false;

	if ( kind == gltf_map_metal_rough ) {

		for ( size_t i = 0; i + 3 < bgra.count ( ); i += 4 ) {

			uint8_t rough = bgra [ i + 2 ];
			uint8_t metal = bgra [ i + 1 ];

			bgra [ i + 0 ] = metal;
			bgra [ i + 1 ] = rough;
			bgra [ i + 2 ] = 0;
			bgra [ i + 3 ] = 255;

		}

	} else if ( kind == gltf_map_normal ) {

		for ( size_t i = 0; i + 3 < bgra.count ( ); i += 4 )
			bgra [ i + 3 ] = 255;

	}

	render::encode_png ( bgra.data ( ), image.width, image.height, png );

	return !png.empty ( );

}

void vpk::browser::assets_export_gltf ( ) {

	if ( !assets_has_model ) {

		assets_note.set ( L"Open a model first." );

		return;

	}

	if ( !assets_folder.length ) {

		assets_note.set ( L"Type the folder to export into first." );

		return;

	}

	assets::gltf_input input;
	base::list < base::text > material_paths;
	uint32_t lod_bit = 1u << base::clamp ( assets_model_lod, 0, 31 );
	const wchar_t* path = assets_pick >= 0 ? assets_archive.entries [ static_cast < size_t > ( assets_pick ) ].path.get ( ) : L"model";
	const wchar_t* leaf = path;
	base::writer stem;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'/' ? at + 1 : leaf;

	for ( const wchar_t* at = leaf; *at && *at != L'.'; at++ )
		stem.add ( *at );

	input.model = &assets_model;
	input.name.set ( stem.text ( ) );

	for ( int32_t p = 0; p < assets_model.parts.count ( ); p++ ) {

		const assets::model_part& part = assets_model.parts [ static_cast < size_t > ( p ) ];

		if ( !( part.lod_mask & lod_bit ) || !( part.group_mask & assets_model_groups ) || !part.index_count )
			continue;

		const wchar_t* material = assets_part_material ( part );
		int32_t found = -1;

		for ( int32_t m = 0; m < material_paths.count ( ) && found < 0; m++ )
			found = !base::compare_folded ( material_paths [ static_cast < size_t > ( m ) ].get ( ), material ) ? m : -1;

		if ( found < 0 ) {

			material_paths.push ( base::text ( material ) );
			found = material_paths.count ( ) - 1;

		}

		input.parts.push ( p );
		input.part_materials.push ( found );

	}

	for ( const base::text& material : material_paths ) {

		assets::gltf_material& made = input.materials.emplace ( );
		const wchar_t* name = material.get ( );
		const wchar_t* short_name = name;

		for ( const wchar_t* at = name; at && *at; at++ )
			short_name = *at == L'/' ? at + 1 : short_name;

		made.name.set ( short_name ? short_name : L"material" );

		int32_t entry = assets_find_entry ( base::writer ( ).add ( name ).add ( base::ends_with_folded ( name, L"_c" ) ? L"" : L"_c" ).text ( ) );
		base::list < uint8_t > bytes;

		if ( entry < 0 || !assets::extract_asset ( assets_archive, entry, bytes ) )
			continue;

		base::text color;
		assets::material_info info;
		const wchar_t* normal = nullptr;
		const wchar_t* metal = nullptr;
		bool rough_only = false;

		assets::material_texture ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), color );

		if ( assets::read_material ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), info ) ) {

			for ( const assets::material_param& param : info.params ) {

				if ( base::same_text ( param.name.get ( ), L"g_tNormal" ) )
					normal = param.value.get ( );
				else if ( base::same_text ( param.name.get ( ), L"g_tMetalness" ) )
					metal = param.value.get ( );
				else if ( !metal && base::same_text ( param.name.get ( ), L"g_tRoughness" ) ) {

					metal = param.value.get ( );
					rough_only = true;

				}

			}

		}

		auto add_image = [ & ] ( const wchar_t* texture, int32_t kind ) -> int32_t {

			assets::gltf_image image;

			if ( !assets_texture_png ( texture, kind, image.png ) )
				return -1;

			input.images.push ( static_cast < assets::gltf_image&& > ( image ) );

			return input.images.count ( ) - 1;

		};

		made.color = add_image ( color.get ( ), gltf_map_color );
		made.normal = add_image ( normal, gltf_map_normal );
		made.metal_rough = add_image ( metal, gltf_map_metal_rough );
		made.metal = made.metal_rough >= 0 && !rough_only ? 1.0f : 0.0f;
		made.rough = 1.0f;

	}

	for ( const assets::anim_clip& clip : assets_anims.clips ) {

		if ( clip.delta || clip.frames <= 0 || assets_model.bones.empty ( ) )
			continue;

		assets::gltf_clip& made = input.clips.emplace ( );
		base::list < assets::bone_pose > pose;

		made.name.set ( clip.name.get ( ) );
		made.fps = clip.fps;
		made.frames = clip.frames;

		for ( int32_t f = 0; f < clip.frames; f++ ) {

			assets::sample_clip ( assets_anims, clip, f, assets_model, pose );

			for ( const assets::bone_pose& item : pose )
				made.poses.push ( item );

		}

	}

	base::list < uint8_t > glb;
	base::writer target;

	target.add ( assets_folder.text ).add ( L"\\" ).add ( stem.text ( ) ).add ( L".glb" );

	bool written = assets::build_glb ( input, glb ) && files::write ( target.text ( ), reinterpret_cast < const char* > ( glb.data ( ) ), static_cast < int32_t > ( glb.count ( ) ) );

	assets_note.set ( written ? base::writer ( ).add ( L"Saved " ).add ( target.text ( ) ).add ( L" (" ).number ( input.parts.count ( ) ).add ( L" parts, " ).number ( input.images.count ( ) ).add ( L" textures, " ).number ( input.clips.count ( ) ).add ( L" animations)" ).text ( ) : L"The glTF file could not be written. Check that the folder exists." );

}