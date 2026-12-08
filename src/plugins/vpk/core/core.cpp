#include "plugins/vpk/core/core.h"
#include "plugins/vpk/harness/assets_test/assets_test.h"
#include "assets/tests/tests.h"
#include "platform/keys/keys.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

const plugin::about vpk::plugin_about = { L"vpk", L"VPK Browser", L"Browse game archives (Source VPK, Unreal pak and IoStore, Unity bundles): models with materials and animations, textures, sounds, particles, Panorama and KeyValues3, with glTF and file export.", L"1.0", L"Plumb", icons::PACKAGE };

const plugin::command_info vpk::plugin_commands [ plugin_command_count ] = {
	{ L"VPK Browser: browse game archives, models and textures", L"Ctrl+Alt+V", 'V', icons::PACKAGE, true },
	{ L"Open VPK or game archive\x2026", L"", 0, icons::FOLDER_OPEN, false }
};

const plugin::about& vpk::browser::describe ( ) const {

	return plugin_about;

}

void vpk::browser::attach ( plugin::host& owner_host ) {

	bind ( owner_host, "vpk" );
	assets_stage.kit = this;
	assets_stage.source = this;

}

void vpk::browser::detach ( ) {

	assets_sound_stop ( );

	if ( assets_fullscreen )
		ask ( plugin::request::WINDOWED );

	assets_fullscreen = false;
	assets_alone = false;

}

int32_t vpk::browser::command_count ( ) const {

	return plugin_command_count;

}

const plugin::command_info* vpk::browser::command ( int32_t index ) const {

	return index >= 0 && index < plugin_command_count ? &plugin_commands [ index ] : nullptr;

}

void vpk::browser::run ( int32_t index ) {

	sync ( );
	show_assets ( );

	if ( index == command_open )
		ask ( plugin::request::OPEN_FILE, L"Game archives\x0001*.vpk;*.pak;*.utoc;*.unity3d;*.bundle;*.assets\x0001All files\x0001*.*" );

}

void vpk::browser::draw ( math::rect area ) {

	sync ( );
	draw_assets_tool ( area );

}

bool vpk::browser::alone ( ) const {

	return assets_alone && !binary_loaded ( );

}

bool vpk::browser::fullscreen ( ) const {

	return assets_fullscreen;

}

void vpk::browser::draw_fullscreen ( math::rect area ) {

	sync ( );

	if ( !assets_has_model && !assets_has_particles ) {

		assets_fullscreen = false;
		ask ( plugin::request::WINDOWED );

		return;

	}

	if ( assets_has_particles )
		draw_particle_view ( area );
	else
		draw_assets_model ( area );

}

bool vpk::browser::wants_scene ( ) const {

	return scene_wanted;

}

void vpk::browser::lost_device ( ) {

	assets_model_uploaded = -1;
	assets_textures_uploaded = -1;
	assets_skin_uploaded = -1;
	assets_overlay_uploaded = -1;
	assets_stage.uploaded = -1;

}

bool vpk::browser::key ( uint32_t code ) {

	if ( code == keys::ESCAPE && assets_fullscreen ) {

		assets_fullscreen = false;
		ask ( plugin::request::WINDOWED );

		return true;

	}

	return false;

}

double vpk::browser::wake ( double now ) const {

	return owner && ( owner->shown ( *this ) || assets_alone ) ? assets_note.remaining ( now ) : -1.0;

}

bool vpk::browser::claims ( const wchar_t* path ) const {

	return assets::is_archive_path ( path );

}

bool vpk::browser::open ( const wchar_t* path ) {

	sync ( );
	assets_open_picked ( path );

	return true;

}

bool vpk::browser::script ( const wchar_t* word, const wchar_t* rest ) {

	sync ( );

	plugin::words line = { rest };

	if ( base::same_text ( word, L"assets" ) ) {

		wchar_t path [ 400 ];
		wchar_t pick [ 400 ];
		int64_t index = 0;

		line.next ( path, 400 );
		line.next ( pick, 400 );

		const wchar_t* named = owner ? owner->argument ( L"--particle-archive" ) : nullptr;

		if ( base::same_text ( path, L"@archive" ) && named )
			base::copy_text ( named, path, 400 );

		if ( base::parse_integer ( pick, index ) )
			assets_capture ( path, static_cast < int32_t > ( index ) );
		else
			assets_capture_entry ( path, pick );

	} else if ( base::same_text ( word, L"skin" ) ) {

		wchar_t name [ 200 ];

		line.next ( name, 200 );
		assets_capture_skin ( name );

	} else if ( base::same_text ( word, L"panel" ) )
		assets_model_panel = !assets_model_panel;
	else if ( base::same_text ( word, L"view" ) )
		assets_render_mode = static_cast < plugin::scene_view > ( base::clamp ( static_cast < int32_t > ( line.whole ( ) ), 0, static_cast < int32_t > ( plugin::scene_view::COUNT ) - 1 ) );
	else if ( base::same_text ( word, L"glb" ) ) {

		wchar_t folder [ 256 ];

		line.next ( folder, 256 );
		set_field_text ( assets_folder, folder );
		assets_export_gltf ( );

	} else if ( base::same_text ( word, L"shadows" ) )
		assets_shadows = !assets_shadows;
	else if ( base::same_text ( word, L"saveview" ) )
		assets_views.push ( assets_camera );
	else if ( base::same_text ( word, L"fly" ) ) {

		assets_fly = !assets_fly;
		assets_fly_clock = 0.0;

	} else if ( base::same_text ( word, L"anim" ) ) {

		assets_anim = static_cast < int32_t > ( line.number ( ) );
		assets_anim_time = line.number ( );
		assets_anim_playing = false;
		assets_anim_frame = -2;

	} else if ( base::same_text ( word, L"bones" ) ) {

		assets_show_bones = !assets_show_bones;
		assets_overlay_revision++;

	} else if ( base::same_text ( word, L"inspect" ) )
		assets_inspect = static_cast < int32_t > ( line.whole ( ) );
	else if ( base::same_text ( word, L"fullscreen" ) )
		assets_fullscreen = !assets_fullscreen;
	else if ( base::same_text ( word, L"modules" ) )
		assets_particle_panel = !assets_particle_panel;
	else if ( base::same_text ( word, L"vpk" ) )
		assets_command ( rest );
	else
		return false;

	return true;

}

int32_t vpk::browser::self_test ( wchar_t* report, int32_t room ) {

#ifdef PLUMB_HARNESS

	return assets::assets_self_test ( report, room );

#else

	if ( room > 0 )
		report [ 0 ] = 0;

	return 0;

#endif

}

bool vpk::browser::harness ( ) {

#ifdef PLUMB_HARNESS

	return owner && harness::assets_mode ( *owner );

#else

	return false;

#endif

}

void* vpk::browser::service ( const wchar_t* name ) {

	return base::same_text ( name, services::archive_name ) ? static_cast < services::archive_access* > ( this ) : nullptr;

}

const assets::asset_archive* vpk::browser::archive ( ) const {

	return &assets_archive;

}

int32_t vpk::browser::find ( const wchar_t* path ) {

	return assets_find_entry ( path );

}

bool vpk::browser::extract ( int32_t entry, base::list < uint8_t >& out ) {

	return entry >= 0 && entry < assets_archive.entries.count ( ) && assets::extract_asset ( assets_archive, entry, out );

}

int32_t vpk::browser::picked ( ) const {

	return assets_pick;

}

bool vpk::browser::read_map ( const wchar_t* texture, model_map& out ) {

	return assets_read_map ( texture, out );

}

bool vpk::browser::read_bytes ( const wchar_t* path, base::list < uint8_t >& out ) {

	services::model_editing* models = owner ? static_cast < services::model_editing* > ( owner->service ( services::model_editor_name ) ) : nullptr;

	if ( models && models->edited_model ( path, out ) )
		return true;

	return extract ( assets_find_entry ( path ), out );

}

void vpk::browser::render_scene ( ) {

	if ( !scene_wanted )
		return;

	scene_wanted = false;
	sync ( );

	stage::scene_frame frame;

	for ( int32_t i = 0; i < 16; i++ )
		frame.matrix [ i ] = scene_matrix [ i ];

	for ( int32_t i = 0; i < 3; i++ ) {

		frame.eye [ i ] = scene_eye [ i ];
		frame.light [ i ] = scene_light [ i ];

	}

	frame.width = scene_width;
	frame.height = scene_height;

	if ( assets_has_particles ) {

		assets_stage.render ( assets_particles, assets_player, assets_camera, frame, ink ( tone::SUNKEN ) );

		return;

	}

	if ( !assets_has_model )
		return;

	if ( gpu->scene_claim ( this ) ) {

		assets_model_uploaded = -1;
		assets_textures_uploaded = -1;
		assets_skin_uploaded = -1;
		assets_overlay_uploaded = -1;

	}

	gpu->scene_show_mesh ( true );
	gpu->particle_upload ( nullptr, 0, nullptr, 0 );

	if ( assets_model_uploaded != assets_model_revision ) {

		base::list < float > packed;

		packed.reserve ( static_cast < size_t > ( assets_model.vertices.count ( ) ) * 8 );

		for ( const assets::model_vertex& vertex : assets_model.vertices ) {

			for ( int32_t i = 0; i < 3; i++ )
				packed.push ( vertex.position [ i ] );

			for ( int32_t i = 0; i < 3; i++ )
				packed.push ( vertex.normal [ i ] );

			packed.push ( vertex.uv [ 0 ] );
			packed.push ( vertex.uv [ 1 ] );

		}

		gpu->scene_mesh ( packed.data ( ), assets_model.vertices.count ( ), assets_model.indices.data ( ), assets_model.indices.count ( ) );
		assets_model_uploaded = assets_model_revision;
		assets_anim_frame = assets_anim >= 0 ? -2 : assets_anim_frame;

	}

	assets_step_animation ( );

	base::list < int32_t > parts;

	assets_model_parts ( parts );

	if ( assets_textures_uploaded != assets_textures_revision ) {

		for ( int32_t slot = 0; slot < plugin::scene_material_slots - 1; slot++ ) {

			int32_t base_slot = slot * plugin::scene_map_count;
			const model_texture* item = slot < assets_model_textures.count ( ) ? &assets_model_textures [ static_cast < size_t > ( slot ) ] : nullptr;

			if ( item && !item->pixels.empty ( ) )
				gpu->scene_texture ( base_slot, item->pixels.data ( ), item->width, item->height, item->format );
			else
				gpu->scene_texture ( base_slot, nullptr, 0, 0, 0 );

			for ( int32_t m = 0; m < 3; m++ ) {

				const model_map* map = item ? &item->maps [ m ] : nullptr;

				if ( map && !map->pixels.empty ( ) )
					gpu->scene_texture ( base_slot + 1 + m, map->pixels.data ( ), map->width, map->height, map->format );
				else
					gpu->scene_texture ( base_slot + 1 + m, nullptr, 0, 0, 0 );

			}

			gpu->scene_material_flags ( slot, item ? item->flags : 0 );

		}

		assets_textures_uploaded = assets_textures_revision;

	}

	if ( assets_skin_uploaded != assets_skin_revision ) {

		int32_t skin_slot = ( plugin::scene_material_slots - 1 ) * plugin::scene_map_count;

		if ( !assets_skin_pixels.empty ( ) )
			gpu->scene_texture ( skin_slot, assets_skin_pixels.data ( ), assets_skin_info.width, assets_skin_info.height, assets_skin_info.format );
		else
			gpu->scene_texture ( skin_slot, nullptr, 0, 0, 0 );

		const model_texture* source = nullptr;

		for ( const model_texture& item : assets_model_textures )
			if ( !source && !assets_paint_folder.empty ( ) && base::contains_folded ( item.material.get ( ), assets_paint_folder.get ( ) ) )
				source = &item;

		for ( int32_t m = 0; m < 3; m++ ) {

			if ( source && !source->maps [ m ].pixels.empty ( ) )
				gpu->scene_texture ( skin_slot + 1 + m, source->maps [ m ].pixels.data ( ), source->maps [ m ].width, source->maps [ m ].height, source->maps [ m ].format );
			else
				gpu->scene_texture ( skin_slot + 1 + m, nullptr, 0, 0, 0 );

		}

		gpu->scene_material_flags ( plugin::scene_material_slots - 1, source ? source->flags : 0 );
		assets_skin_uploaded = assets_skin_revision;

	}

	if ( assets_overlay_uploaded != assets_overlay_revision ) {

		base::list < float > lines;

		assets_build_overlay ( lines );
		gpu->scene_lines ( lines.data ( ), lines.count ( ) / 8 );
		assets_overlay_uploaded = assets_overlay_revision;

	}

	gpu->scene_parts ( parts.data ( ), parts.count ( ) / 3 );
	gpu->scene_render ( scene_matrix, scene_light, scene_eye, scene_width, scene_height, ink ( tone::SUNKEN ) );

}

plugin::tool* vpk::create ( uint32_t version ) {

	return version == plugin::api_version ? new browser ( ) : nullptr;

}