#include "plugins/vpk/tools/model/model.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

int32_t vpk::browser::assets_find_entry ( const wchar_t* path ) {

	for ( int32_t i = 0; i < assets_archive.entries.count ( ); i++ ) {

		if ( !base::compare_folded ( assets_archive.entries [ static_cast < size_t > ( i ) ].path.get ( ), path ) )
			return i;

	}

	return -1;

}

void vpk::browser::assets_capture_entry ( const wchar_t* path, const wchar_t* entry ) {

	base::copy_text ( path, assets_path.text, 256 );
	assets_path.length = base::text_length ( assets_path.text );
	assets_open ( path );
	assets_select ( assets_find_entry ( entry ) );

}

void vpk::browser::assets_capture_skin ( const wchar_t* name ) {

	for ( int32_t i = 0; i < assets_skins.count ( ); i++ ) {

		if ( base::contains_folded ( assets_archive.entries [ static_cast < size_t > ( assets_skins [ static_cast < size_t > ( i ) ] ) ].path.get ( ), name ) ) {

			assets_pick_skin ( i );

			return;

		}

	}

}

void vpk::browser::assets_frame_model ( ) {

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

bool vpk::browser::assets_read_material ( const wchar_t* material, model_texture& out ) {

	out = model_texture ( );
	out.material.set ( material ? material : L"" );

	if ( !material || !*material )
		return false;

	int32_t material_entry = assets_find_entry ( base::writer ( ).add ( material ).add ( base::ends_with_folded ( material, L"_c" ) ? L"" : L"_c" ).text ( ) );
	base::list < uint8_t > bytes;
	base::text texture;

	if ( material_entry < 0 || !assets::extract_asset ( assets_archive, material_entry, bytes ) )
		return false;

	assets::material_info info;

	if ( assets::read_material ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), info ) ) {

		const wchar_t* names [ 3 ] [ 2 ] = { { L"g_tNormal", L"g_tNormalRoughness" }, { L"g_tMetalness", L"g_tRoughness" }, { L"g_tAmbientOcclusion", L"g_tAmbientOcclusion" } };
		const int32_t bits [ 3 ] = { plugin::scene_flag_normal, plugin::scene_flag_material, plugin::scene_flag_occlusion };

		for ( int32_t m = 0; m < 3; m++ ) {

			for ( const assets::material_param& param : info.params ) {

				bool first = base::same_text ( param.name.get ( ), names [ m ] [ 0 ] );
				bool second = base::same_text ( param.name.get ( ), names [ m ] [ 1 ] );

				if ( ( !first && !second ) || !assets_read_map ( param.value.get ( ), out.maps [ m ] ) )
					continue;

				out.flags |= bits [ m ];

				if ( m == 0 && out.maps [ m ].hemi )
					out.flags |= plugin::scene_flag_hemi;

				if ( m == 0 && out.maps [ m ].format == 5 )
					out.flags |= plugin::scene_flag_two_channel;

				if ( m == 1 && ( second || out.maps [ m ].format == 4 ) )
					out.flags |= plugin::scene_flag_rough_only;

				break;

			}

		}

	}

	if ( !assets::material_texture ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), texture ) )
		return false;

	model_map color;

	if ( !assets_read_map ( texture.get ( ), color ) )
		return false;

	out.pixels = base::move ( color.pixels );
	out.width = color.width;
	out.height = color.height;
	out.format = color.format;

	return true;

}

bool vpk::browser::assets_read_map ( const wchar_t* texture, model_map& out ) {

	out = model_map ( );

	if ( !texture || !*texture )
		return false;

	int32_t texture_entry = assets_find_entry ( base::writer ( ).add ( texture ).add ( base::ends_with_folded ( texture, L"_c" ) ? L"" : L"_c" ).text ( ) );
	assets::vtex_layout layout;
	base::text problem;
	base::list < uint8_t > bytes;

	if ( texture_entry < 0 || !assets::extract_asset ( assets_archive, texture_entry, bytes ) || !assets::read_vtex_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) )
		return false;

	int32_t mip = 0;

	while ( mip + 1 < layout.info.mips && assets::vtex_level_width ( layout, mip ) > assets_model_texture_limit )
		mip++;

	int32_t format = layout.info.format;
	int32_t gpu_format = format == assets::vtex_dxt1 ? 1 : ( format == assets::vtex_dxt5 ? 3 : ( format == assets::vtex_ati1n ? 4 : ( format == assets::vtex_ati2n ? 5 : ( format == assets::vtex_bc6h ? 6 : ( format == assets::vtex_bc7 ? 7 : ( format == assets::vtex_rgba8888 ? 8 : ( format == assets::vtex_bgra8888 ? 9 : 0 ) ) ) ) ) ) );

	out.width = assets::vtex_level_width ( layout, mip );
	out.height = assets::vtex_level_height ( layout, mip );

	if ( gpu_format && layout.faces == 1 && layout.depth == 1 && !layout.ycocg && assets::vtex_mip_bytes_at ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, mip, out.pixels, problem ) ) {

		out.format = gpu_format;
		out.hemi = layout.hemi_normal;

		return true;

	}

	assets::texture_image image;

	if ( !assets::decode_vtex_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, mip, 0, image, problem ) )
		return false;

	assets::texture_display ( image, assets::channel_red | assets::channel_green | assets::channel_blue | assets::channel_alpha, 0.0f, out.pixels );
	out.width = image.width;
	out.height = image.height;
	out.format = 9;

	return true;

}

int32_t vpk::browser::assets_material_slot ( const wchar_t* material ) {

	for ( int32_t i = 0; i < assets_model_textures.count ( ); i++ ) {

		if ( !base::compare_folded ( assets_model_textures [ static_cast < size_t > ( i ) ].material.get ( ), material ) )
			return i;

	}

	if ( assets_model_textures.count ( ) >= assets_model_slot_limit )
		return -1;

	model_texture& made = assets_model_textures.emplace ( );

	assets_read_material ( material, made );
	assets_textures_revision++;

	return assets_model_textures.count ( ) - 1;

}

const wchar_t* vpk::browser::assets_part_material ( const assets::model_part& part ) const {

	const wchar_t* material = part.material.get ( );

	if ( assets_material_group <= 0 || assets_material_group >= assets_model.material_groups.count ( ) || assets_model.material_groups.empty ( ) )
		return material;

	const assets::material_group& base_group = assets_model.material_groups [ 0 ];
	const assets::material_group& chosen = assets_model.material_groups [ static_cast < size_t > ( assets_material_group ) ];

	for ( int32_t k = 0; k < base_group.materials.count ( ) && k < chosen.materials.count ( ); k++ ) {

		if ( !base::compare_folded ( base_group.materials [ static_cast < size_t > ( k ) ].get ( ), material ) )
			return chosen.materials [ static_cast < size_t > ( k ) ].get ( );

	}

	return material;

}

void vpk::browser::assets_parse_body_groups ( ) {

	assets_body_names.clear ( );
	assets_group_body.clear ( );
	assets_group_choice.clear ( );

	for ( const base::text& group : assets_model.mesh_groups ) {

		const wchar_t* name = group.get ( );
		int32_t at = base::find_folded ( name, L"_@" );
		int32_t choice_at = base::find_folded ( name, L"#&" );
		base::writer body;
		int32_t body_index = -1;

		for ( int32_t i = 0; name [ i ] && ( at < 0 || i < at ); i++ )
			body.add ( name [ i ] );

		for ( int32_t i = 0; i < assets_body_names.count ( ); i++ ) {

			if ( at >= 0 && base::same_text ( assets_body_names [ static_cast < size_t > ( i ) ].get ( ), body.text ( ) ) )
				body_index = i;

		}

		if ( body_index < 0 ) {

			assets_body_names.push ( base::text ( at >= 0 ? body.text ( ) : name ) );
			body_index = assets_body_names.count ( ) - 1;

		}

		assets_group_body.push ( at >= 0 ? body_index : -1 - body_index );
		assets_group_choice.push ( base::text ( choice_at >= 0 ? name + choice_at + 2 : name ) );

	}

}

void vpk::browser::assets_build_overlay ( base::list < float >& lines ) {

	lines.clear ( );

	if ( !assets_show_bones )
		return;

	render::color tint = ink ( tone::ACCENT );
	bool posed = assets_pose_world.count ( ) == assets_model.bones.count ( ) * 16;

	for ( int32_t b = 0; b < assets_model.bones.count ( ); b++ ) {

		const assets::model_bone& bone = assets_model.bones [ static_cast < size_t > ( b ) ];

		if ( bone.parent < 0 || bone.parent >= assets_model.bones.count ( ) )
			continue;

		const float* from = posed ? assets_pose_world.data ( ) + static_cast < size_t > ( bone.parent ) * 16 : assets_model.bones [ static_cast < size_t > ( bone.parent ) ].world;
		const float* to = posed ? assets_pose_world.data ( ) + static_cast < size_t > ( b ) * 16 : bone.world;
		const float* points [ 2 ] = { from + 12, to + 12 };

		for ( const float* point : points ) {

			lines.push ( point [ 0 ] );
			lines.push ( point [ 1 ] );
			lines.push ( point [ 2 ] );
			lines.push ( tint.r );
			lines.push ( tint.g );
			lines.push ( tint.b );
			lines.push ( 0.0f );
			lines.push ( 0.0f );

		}

	}

}

void vpk::browser::assets_model_parts ( base::list < int32_t >& triples ) {

	triples.clear ( );

	uint32_t lod_bit = 1u << base::clamp ( assets_model_lod, 0, 31 );
	bool painted = assets_skin >= 0 && !assets_skin_pixels.empty ( ) && !assets_paint_folder.empty ( );

	for ( const assets::model_part& part : assets_model.parts ) {

		if ( !( part.lod_mask & lod_bit ) || !( part.group_mask & assets_model_groups ) || !part.index_count )
			continue;

		const wchar_t* material = assets_part_material ( part );
		int32_t slot = painted && base::contains_folded ( material, assets_paint_folder.get ( ) ) ? assets_paint_slot : assets_material_slot ( material );

		triples.push ( static_cast < int32_t > ( part.first_index ) );
		triples.push ( static_cast < int32_t > ( part.index_count ) );
		triples.push ( slot );

	}

}

bool vpk::browser::assets_load_texture ( const wchar_t* material ) {

	model_texture loaded;
	bool ok = assets_read_material ( material, loaded );

	assets_skin_pixels = base::move ( loaded.pixels );
	assets_skin_info = assets::vtex_info ( );
	assets_skin_info.width = loaded.width;
	assets_skin_info.height = loaded.height;
	assets_skin_info.format = loaded.format;
	assets_skin_revision++;

	return ok && !assets_skin_pixels.empty ( );

}

void vpk::browser::assets_pick_skin ( int32_t skin ) {

	assets_skin = skin >= 0 && skin < assets_skins.count ( ) ? skin : -1;

	if ( assets_skin < 0 ) {

		assets_skin_pixels.clear ( );
		assets_skin_revision++;

		return;

	}

	const assets::asset_entry& entry = assets_archive.entries [ static_cast < size_t > ( assets_skins [ static_cast < size_t > ( assets_skin ) ] ) ];

	if ( assets::entry_missing ( assets_archive, entry ) )
		assets_note.set ( L"This skin's files are in a VPK part that is not downloaded." );
	else if ( !assets_load_texture ( entry.path.get ( ) ) )
		assets_note.set ( L"This skin's pattern texture is in a VPK part that is not downloaded." );

}

void vpk::browser::assets_step_animation ( ) {

	double now = clock;
	double elapsed = assets_anim_clock > 0.0 ? now - assets_anim_clock : 0.0;

	assets_anim_clock = now;

	if ( assets_anim < 0 || assets_anim >= assets_anims.clips.count ( ) || !assets_model.skinned ) {

		if ( assets_anim_frame != -1 ) {

			assets_anim_frame = -1;
			assets_pose_world.clear ( );
			assets_model_uploaded = -1;
			assets_overlay_revision++;

		}

		return;

	}

	const assets::anim_clip& clip = assets_anims.clips [ static_cast < size_t > ( assets_anim ) ];

	if ( assets_anim_playing ) {

		assets_anim_time += elapsed * static_cast < double > ( assets_anim_speed );
		redraw ( 2 );

	}

	int32_t frame = static_cast < int32_t > ( assets_anim_time * static_cast < double > ( clip.fps ) );

	frame = clip.frames > 0 ? ( ( frame % clip.frames ) + clip.frames ) % clip.frames : 0;

	if ( frame == assets_anim_frame )
		return;

	base::list < assets::bone_pose > pose;
	base::list < float > packed;

	assets::sample_clip ( assets_anims, clip, frame, assets_model, pose );
	assets::pose_matrices ( assets_model, pose, assets_pose_world );
	assets::skin_vertices ( assets_model, assets_pose_world, packed );
	gpu->scene_update_vertices ( packed.data ( ), assets_model.vertices.count ( ) );
	assets_anim_frame = frame;

	if ( assets_show_bones )
		assets_overlay_revision++;

}

void vpk::browser::assets_load_catalog ( ) {

	if ( assets_catalog_tried )
		return;

	assets_catalog_tried = true;

	int32_t items = assets_find_entry ( L"scripts/items/items_game.txt" );
	int32_t english = assets_find_entry ( L"resource/csgo_english.txt" );
	base::list < uint8_t > items_bytes;
	base::list < uint8_t > english_bytes;

	if ( items < 0 || !assets::extract_asset ( assets_archive, items, items_bytes ) )
		return;

	if ( english >= 0 )
		assets::extract_asset ( assets_archive, english, english_bytes );

	assets::load_catalog ( items_bytes.data ( ), static_cast < uint64_t > ( items_bytes.count ( ) ), english_bytes.data ( ), static_cast < uint64_t > ( english_bytes.count ( ) ), assets_catalog );

}

void vpk::browser::assets_collect_skins ( int32_t index ) {

	assets_load_catalog ( );

	if ( !assets_catalog.ready )
		return;

	const wchar_t* weapon = assets::catalog_weapon_for_model ( assets_catalog, assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ) );
	base::list < int32_t > kits;

	if ( !weapon )
		return;

	assets::catalog_kits_for_weapon ( assets_catalog, weapon, kits );

	base::list < int32_t > composites;

	for ( int32_t i = 0; i < assets_archive.entries.count ( ); i++ )
		if ( base::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( i ) ].path.get ( ), L".vcompmat_c" ) )
			composites.push ( i );

	for ( int32_t pass = 7; pass >= 0; pass-- ) {

		for ( int32_t kit : kits ) {

			const assets::paint_kit& item = assets_catalog.kits [ static_cast < size_t > ( kit ) ];

			if ( assets::rarity_rank ( item.rarity.get ( ) ) != pass )
				continue;

			int32_t entry = assets_find_entry ( base::writer ( ).add ( L"materials/models/weapons/customization/paints/vmats/" ).add ( item.name.get ( ) ).add ( L".vmat_c" ).text ( ) );
			base::writer leaf;

			leaf.add ( L"/" ).add ( item.name.get ( ) ).add ( L".vcompmat_c" );

			for ( int32_t k = 0; entry < 0 && k < composites.count ( ); k++ )
				if ( base::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( composites [ static_cast < size_t > ( k ) ] ) ].path.get ( ), leaf.text ( ) ) )
					entry = composites [ static_cast < size_t > ( k ) ];

			if ( entry < 0 )
				continue;

			assets_skins.push ( entry );
			assets_skin_names.push ( item.display );
			assets_skin_rarity.push ( item.rarity );

		}

	}

}

void vpk::browser::assets_load_model ( int32_t index ) {

	assets_has_model = assets::load_vmdl ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_model, assets_problem );
	assets_model_revision++;
	assets_skins.clear ( );
	assets_skin_names.clear ( );
	assets_skin_rarity.clear ( );
	assets_skin = -1;
	assets_model_textures.clear ( );
	assets_textures_revision++;
	assets_model_lod = 0;
	assets_model_groups = assets_model.default_groups;
	assets_material_group = 0;
	assets_paint_folder.set ( L"" );
	assets_overlay_revision++;
	assets_parse_body_groups ( );
	assets_anims = assets::anim_set ( );
	assets_anim = -1;
	assets_anim_time = 0.0;
	assets_anim_frame = -1;
	assets_pose_world.clear ( );

	if ( !assets_has_model )
		return;

	assets::load_animations ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_model, assets_anims );

	assets_vertices = assets_model.vertices.count ( );
	assets_faces = assets_model.indices.count ( ) / 3;
	assets_frame_model ( );
	assets_frame_pending = true;

	const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( );
	int32_t start = base::find_folded ( path, L"weapons/models/" );
	base::writer suffix;

	if ( start >= 0 ) {

		base::writer folder;

		folder.add ( L"weapons/models/" );
		suffix.add ( L"_" );

		for ( const wchar_t* at = path + start + 15; *at && *at != L'/'; at++ ) {

			suffix.add ( *at );
			folder.add ( *at );

		}

		folder.add ( L"/" );
		assets_paint_folder.set ( folder.text ( ) );
		suffix.add ( L".vmat_c" );
		assets_collect_skins ( index );

		bool fallback = assets_skins.empty ( );

		for ( int32_t i = 0; fallback && i < assets_archive.entries.count ( ) && assets_skins.count ( ) < assets_skin_limit; i++ ) {

			const wchar_t* candidate = assets_archive.entries [ static_cast < size_t > ( i ) ].path.get ( );

			if ( !base::contains_folded ( candidate, L"customization/paints/vmats/" ) || !base::ends_with_folded ( candidate, suffix.text ( ) ) )
				continue;

			base::writer label;
			const wchar_t* leaf = candidate;

			for ( const wchar_t* at = candidate; *at; at++ )
				leaf = *at == L'/' ? at + 1 : leaf;

			for ( const wchar_t* at = leaf; *at && *at != L'.'; at++ )
				label.add ( *at );

			assets_skins.push ( i );
			assets_skin_names.push ( base::text ( label.text ( ) ) );
			assets_skin_rarity.push ( base::text ( L"" ) );

		}

	}

	assets_pick_skin ( -1 );

}