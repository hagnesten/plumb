#pragma once

#include "plugins/kit/kit.h"
#include "plugins/shared/stage/stage.h"
#include "plugins/shared/layout/layout.h"
#include "plugins/shared/services/services.h"
#include "ui/core/status/status.h"
#include "loader/images/images.h"
#include "assets/model/model.h"
#include "assets/decode/decode.h"
#include "assets/vmdl/vmdl.h"
#include "assets/source2/source2.h"
#include "assets/resource/resource.h"
#include "assets/texture/texture.h"
#include "assets/items/items.h"
#include "assets/anim/anim.h"
#include "assets/vmat/vmat.h"
#include "assets/audio/vsnd/vsnd.h"
#include "assets/panorama/panorama.h"
#include "assets/particle_sim/particle_sim.h"
#include "platform/audio/audio.h"
#include "render/camera/camera.h"

namespace vpk {

	using plugin::tone;
	using plugin::field;
	using plugin::scroller;
	using plugin::widget;
	using stage::model_map;
	using stage::particle_player;

	namespace metric = ui::metric;

	class browser : public plugin::kit, public plugin::tool, public services::archive_access {

	public:

		struct model_texture {
	
			base::text material;
			base::list < uint8_t > pixels;
			int32_t width = 0;
			int32_t height = 0;
			int32_t format = 0;
			model_map maps [ 3 ];
			int32_t flags = 0;
	
		};

		struct archive_tab {
	
			assets::asset_archive archive;
			base::text path;
			base::list < int32_t > order;
			base::list < base::text > open_folders;
			base::list < uint8_t > status;
			int32_t pick = -1;
			plugin::scroller scroll;
	
		};

		struct asset_row {
	
			int32_t entry = -1;
			int32_t depth = 0;
			base::text label;
			base::text folder;
			bool open = false;
	
		};

		const plugin::about& describe ( ) const override;

		void attach ( plugin::host& owner_host ) override;

		void detach ( ) override;

		int32_t command_count ( ) const override;

		const plugin::command_info* command ( int32_t index ) const override;

		void run ( int32_t index ) override;

		void draw ( math::rect area ) override;

		bool alone ( ) const override;

		bool fullscreen ( ) const override;

		void draw_fullscreen ( math::rect area ) override;

		bool wants_scene ( ) const override;

		void lost_device ( ) override;

		bool key ( uint32_t code ) override;

		double wake ( double now ) const override;

		bool claims ( const wchar_t* path ) const override;

		bool open ( const wchar_t* path ) override;

		bool script ( const wchar_t* word, const wchar_t* rest ) override;

		int32_t self_test ( wchar_t* report, int32_t room ) override;

		bool harness ( ) override;

		void* service ( const wchar_t* name ) override;

		const assets::asset_archive* archive ( ) const override;

		int32_t find ( const wchar_t* path ) override;

		bool extract ( int32_t entry, base::list < uint8_t >& out ) override;

		int32_t picked ( ) const override;

		bool read_map ( const wchar_t* texture, model_map& out ) override;

		bool read_bytes ( const wchar_t* path, base::list < uint8_t >& out ) override;

		void assets_capture ( const wchar_t* path, int32_t index );

		void assets_capture_entry ( const wchar_t* path, const wchar_t* entry );

		void assets_capture_skin ( const wchar_t* name );

		void assets_open_picked ( const wchar_t* path );

		void assets_export_gltf ( );

		void draw_assets ( math::rect area );

		void assets_open ( const wchar_t* path );

		void assets_refilter ( );

		void assets_toggle_folder ( const wchar_t* folder );

		void assets_select ( int32_t index );

		void assets_export ( bool everything );

		void assets_command ( const wchar_t* rest );

		void draw_assets_preview ( math::rect area );

		void draw_assets_model ( math::rect body );

		void draw_assets_tool ( math::rect area );

		void draw_texture_view ( math::rect body );

		void draw_material_view ( math::rect body );

		void assets_load_material_view ( );

		void assets_load_texture_view ( );

		void assets_picture_texture ( const loader::picture& picture );

		void assets_decode_texture ( );

		void assets_texture_display ( );

		void assets_export_texture ( );

		void assets_load_sound_view ( );

		void assets_sound_wave ( );

		void assets_sound_play ( int64_t from );

		void assets_sound_stop ( );

		int64_t assets_sound_position ( );

		void assets_export_sound ( );

		void draw_sound_view ( math::rect body );

		bool assets_load_source_view ( int32_t index );

		bool assets_load_particles ( int32_t index );

		void draw_particle_view ( math::rect body );

		void draw_particle_panel ( math::rect area );

		void assets_export_source ( );

		void draw_source_view ( math::rect body );

		void draw_assets_inspector ( math::rect body, bool viewer );

		void draw_inspect_blocks ( math::rect body );

		void draw_inspect_data ( math::rect body );

		void draw_inspect_references ( math::rect body );

		void draw_inspect_hex ( math::rect body );

		void assets_load_resource ( );

		void assets_pick_block ( int32_t block );

		void assets_kv3_collect ( int32_t node, int32_t depth, int32_t slot );

		void assets_kv3_refresh ( );

		void assets_reveal ( int32_t index );

		void assets_open_reference ( const wchar_t* name );

		void assets_users_step ( );

		void show_assets ( );

		void assets_resort ( );

		void assets_stash_tab ( );

		void assets_open_nested ( int32_t index );

		void assets_adopt ( assets::asset_archive& made, const wchar_t* path, bool remember );

		void assets_restore_tab ( int32_t index );

		void assets_switch_tab ( int32_t index );

		void assets_close_tab ( int32_t index );

		void draw_assets_tabs ( math::rect area );

		bool assets_filter_match ( const wchar_t* path ) const;

		void assets_verify_start ( );

		void assets_verify_step ( );

		void assets_sort_by ( assets::sort_key key );

		void assets_sort_head ( math::rect area, const wchar_t* label, assets::sort_key key, bool right_aligned );

		void render_scene ( ) override;

		void assets_load_model ( int32_t index );

		bool assets_load_texture ( const wchar_t* material );

		void assets_pick_skin ( int32_t skin );

		int32_t assets_find_entry ( const wchar_t* path );

		void assets_frame_model ( );

		bool assets_read_material ( const wchar_t* material, model_texture& out );

		bool assets_read_map ( const wchar_t* texture, model_map& out );

		bool assets_texture_png ( const wchar_t* texture, int32_t kind, base::list < uint8_t >& png );

		int32_t assets_material_slot ( const wchar_t* material );

		const wchar_t* assets_part_material ( const assets::model_part& part ) const;

		void assets_model_parts ( base::list < int32_t >& triples );

		void assets_parse_body_groups ( );

		void assets_load_catalog ( );

		void assets_step_animation ( );

		void assets_collect_skins ( int32_t index );

		void assets_build_overlay ( base::list < float >& lines );

		void draw_model_panel ( math::rect area );


		stage::particle_stage assets_stage;
		layout::dock assets_dock;
		int32_t assets_preview_pane = -1;

		void assets_layout_setup ( );

		void assets_layout_save ( );

		bool assets_layout_file ( base::writer& out ) const;
		ui::status_line assets_note;
		bool assets_alone = false;
	
	
	
	
		base::list < model_texture > assets_model_textures;
		int32_t assets_textures_revision = 0;
		int32_t assets_textures_uploaded = -1;
		int32_t assets_model_lod = 0;
		uint64_t assets_model_groups = ~0ull;
		int32_t assets_material_group = 0;
		base::text assets_paint_folder;
		assets::material_info assets_material;
		bool assets_is_material = false;
		base::list < int32_t > assets_material_rows;
		plugin::scroller assets_material_scroll;
		assets::item_catalog assets_catalog;
		bool assets_catalog_tried = false;
		base::list < base::text > assets_skin_names;
		base::list < base::text > assets_skin_rarity;
		assets::anim_set assets_anims;
		int32_t assets_anim = -1;
		double assets_anim_time = 0.0;
		double assets_anim_clock = 0.0;
		bool assets_anim_playing = true;
		float assets_anim_speed = 1.0f;
		int32_t assets_anim_frame = -1;
		base::list < float > assets_pose_world;
		bool assets_model_panel = false;
		bool assets_show_bones = false;
		base::list < base::text > assets_body_names;
		base::list < int32_t > assets_group_body;
		base::list < base::text > assets_group_choice;
		int32_t assets_overlay_revision = 0;
		int32_t assets_overlay_uploaded = -1;
		plugin::scroller assets_panel_scroll;
		base::list < archive_tab > assets_tabs;
		int32_t assets_tab = -1;
		base::text assets_open_path;
		assets::asset_archive assets_archive;
		base::list < asset_row > assets_rows;
		base::list < int32_t > assets_order;
		base::text assets_toggle_request;
		base::text assets_problem;
		base::list < base::text > assets_open_folders;
		base::list < int32_t > assets_shown;
		plugin::field assets_path;
		plugin::field assets_filter;
		plugin::field assets_folder;
		int32_t assets_kind = -1;
		int32_t assets_pick = -1;
		int32_t assets_previewed = -2;
		uint32_t assets_filter_revision = 0;
		base::list < uint8_t > assets_bytes;
		loader::picture assets_image;
		assets::sound_info assets_sound;
		bool assets_has_sound = false;
		base::list < assets::line_segment > assets_lines;
		int32_t assets_vertices = 0;
		int32_t assets_faces = 0;
		float assets_yaw = 0.6f;
		float assets_pitch = 0.45f;
		float assets_zoom = 1.0f;
		math::vec2 assets_grab;
		assets::model_mesh assets_model;
		bool assets_has_model = false;
		int32_t assets_model_revision = 0;
		int32_t assets_model_uploaded = -1;
		base::list < uint8_t > assets_skin_pixels;
		assets::vtex_info assets_skin_info;
		int32_t assets_skin_revision = 0;
		int32_t assets_skin_uploaded = -1;
		base::list < int32_t > assets_skins;
		int32_t assets_skin = -1;
		int32_t assets_default_texture = -1;
		plugin::field assets_skin_field;
		uint32_t assets_skin_field_revision = 0;
		render::orbit_camera assets_camera;
		plugin::scene_view assets_render_mode = plugin::scene_view::LIT;
		bool assets_fly = false;
		bool assets_shadows = true;
		base::list < render::orbit_camera > assets_views;
		float assets_fly_speed = 1.0f;
		double assets_fly_clock = 0.0;
		bool assets_fullscreen = false;
		float assets_view_aspect = 1.6f;
		assets::sort_options assets_sort;
		assets::vtex_layout assets_vtex;
		bool assets_is_texture = false;
		bool assets_tex_vtex = false;
		int32_t assets_tex_mip = 0;
		int32_t assets_tex_surface = 0;
		uint32_t assets_tex_channels = 7;
		float assets_tex_exposure = 0.0f;
		assets::texture_image assets_tex_image;
		base::list < uint8_t > assets_tex_bgra;
		base::text assets_tex_problem;
		bool assets_is_vsnd = false;
		bool assets_has_pcm = false;
		assets::vsnd_info assets_vsnd;
		assets::sound_pcm assets_pcm;
		base::list < int16_t > assets_wave;
		platform::audio_out assets_audio;
		int64_t assets_play_at = 0;
		bool assets_play_loop = false;
		bool assets_seek_resume = false;
		bool assets_has_particles = false;
		assets::particle_scene assets_particles;
	
		stage::particle_player assets_player;
		bool assets_particle_panel = true;
		plugin::scroller assets_particle_scroll;
		bool assets_has_source = false;
		assets::source_kind assets_source_kind = assets::source_kind::NONE;
		base::list < wchar_t > assets_source;
		base::list < int32_t > assets_source_lines;
		plugin::scroller assets_source_scroll;
		bool assets_source_wrap = true;
		int32_t assets_source_columns = 0;
		base::list < int32_t > assets_source_rows;
		int32_t assets_tex_revision = 0;
		int32_t assets_tex_uploaded = -1;
		uint32_t assets_tex_stamp = 0xFFFFFFFFu;
		float assets_tex_zoom = 0.0f;
		math::vec2 assets_tex_center = math::vec2 ( 0.5f, 0.5f );
		math::vec2 assets_tex_grab;
		base::list < uint8_t > assets_status;
		int32_t assets_verify_at = -1;
		int32_t assets_verify_chunk = -1;
		int32_t assets_verify_counts [ 6 ] = { };
		assets::resource_info assets_resource;
		bool assets_is_resource = false;
		int32_t assets_inspect = 0;
		int32_t assets_block = -1;
		assets::kv3_document assets_kv3;
		bool assets_kv3_ready = false;
		bool assets_kv3_text = false;
		base::list < int32_t > assets_kv3_rows;
		base::list < int32_t > assets_kv3_depths;
		base::list < int32_t > assets_kv3_slots;
		base::list < uint8_t > assets_kv3_closed;
		base::list < wchar_t > assets_kv3_flat;
		base::list < int32_t > assets_kv3_lines;
		plugin::scroller assets_inspect_scroll;
		base::list < int32_t > assets_users;
		int32_t assets_users_at = -1;
		int32_t assets_users_for = -1;
		bool assets_frame_pending = false;
		bool scene_wanted = false;
		float scene_matrix [ 16 ] = { };
		float scene_eye [ 3 ] = { };
		float scene_light [ 3 ] = { };
		int32_t scene_width = 0;
		int32_t scene_height = 0;
		plugin::scroller assets_scroll;
		plugin::scroller assets_text_scroll;


	};

	constexpr int32_t command_show = 0;

	constexpr int32_t command_open = 1;

	constexpr int32_t plugin_command_count = 2;

	extern const plugin::about plugin_about;

	extern const plugin::command_info plugin_commands [ plugin_command_count ];

	plugin::tool* create ( uint32_t version );

}