#pragma once

#include "plugins/kit/kit.h"
#include "plugins/shared/stage/stage.h"
#include "plugins/shared/layout/layout.h"
#include "plugins/shared/services/services.h"
#include "assets/particle_sim/particle_sim.h"
#include "assets/particle_effect/particle_effect.h"
#include "assets/particle_schema/particle_schema.h"
#include "render/camera/camera.h"
#include "plugins/particles/tools/thumbs/thumbs.h"
#include "render/video/video.h"
#include "plugins/shared/local_archive/local_archive.h"

namespace particles {

	using plugin::tone;
	using plugin::field;
	using plugin::scroller;
	using plugin::widget;

	namespace metric = ui::metric;

	constexpr float editor_tool_button = 24.0f;

	constexpr float editor_zoom_step = 0.22f;

	constexpr float editor_drag_speed = 0.005f;

	constexpr float editor_fly_rate = 0.8f;

	constexpr uint8_t editor_resource_flag = 1;

	class editor : public plugin::kit, public plugin::tool, public services::particle_editing {

	public:

		const plugin::about& describe ( ) const override;

		void attach ( plugin::host& owner_host ) override;

		void detach ( ) override;

		int32_t command_count ( ) const override;

		const plugin::command_info* command ( int32_t index ) const override;

		void run ( int32_t index ) override;

		void draw ( math::rect area ) override;

		bool alone ( ) const override;

		bool wants_scene ( ) const override;

		void render_scene ( ) override;

		void lost_device ( ) override;

		bool key ( uint32_t code ) override;

		bool script ( const wchar_t* word, const wchar_t* rest ) override;

		int32_t self_test ( wchar_t* report, int32_t room ) override;

		bool harness ( ) override;

		void* service ( const wchar_t* name ) override;

		int32_t mcp_tool_count ( ) const override;

		const plugin::mcp_tool_info* mcp_tool ( int32_t index ) const override;

		bool mcp_call ( int32_t index, const plugin::mcp_argument* args, int32_t count, wchar_t* out, int32_t room ) override;

		services::local_archive editor_local_archive;

		bool open_entry ( int32_t entry ) override;

		services::archive_access* archive_service ( ) const;

		int32_t archive_count ( ) const;

		const wchar_t* archive_path ( int32_t entry ) const;

		int32_t archive_find ( const wchar_t* path ) const;

		bool archive_extract ( int32_t entry, base::list < uint8_t >& out ) const;

		int32_t archive_pick ( ) const;

		bool editor_editable ( ) const;

		int32_t editor_selected ( ) const;

		bool editor_read_only ( );

		void editor_move_module ( int32_t delta );

		void editor_place_module ( uint32_t id, int32_t list, int32_t position );

		void editor_copy_module ( );

		void editor_paste_module ( );

		void editor_duplicate_module ( );

		void editor_delete_selected ( );

		void editor_toggle_module ( uint32_t id );

		void editor_new_child ( );

		void editor_prune_systems ( );

		int32_t editor_system_particles ( int32_t system ) const;

		void editor_apply_visibility ( );

		bool editor_module_warning ( const assets::kv3_tree& tree, int32_t item, int32_t section, base::writer& out ) const;

		bool editor_system_warning ( int32_t system, base::writer& out ) const;

		void draw_editor_actions ( float left, float right, float& y );

		void editor_system_files ( int32_t system, base::list < uint8_t >& text, base::list < uint8_t >& compiled ) const;

		int32_t editor_save_folder ( const wchar_t* folder );

		bool editor_save_vpk ( const wchar_t* path );

		bool editor_open_file ( const wchar_t* path );

		int32_t editor_load_disk_system ( const wchar_t* path );

		void editor_changes ( int32_t system, base::list < base::text >& out ) const;

		void draw_editor_save ( math::rect area );

		bool claims ( const wchar_t* path ) const override;

		bool open ( const wchar_t* path ) override;

		bool editor_save_open = false;
		bool editor_saved_folder = false;
		base::text editor_disk_root;
		plugin::field editor_save_folder_field;
		base::text editor_save_note;
		base::list < base::text > editor_change_lines;
		uint32_t editor_change_revision = 0xFFFFFFFFu;
		int32_t editor_change_system = -1;
		plugin::scroller editor_save_scroll;
		base::list < assets::effect_system > editor_snapshot;

		void editor_seek ( float seconds );

		void editor_set_stop ( float seconds );

		bool editor_export_begin ( int32_t kind, const wchar_t* target );

		void editor_export_capture ( );

		bool editor_exporting = false;
		bool editor_export_playing = false;
		int32_t editor_export_kind = 0;
		int32_t editor_export_frame = 0;
		int32_t editor_export_total = 0;
		base::text editor_export_target;
		render::video_writer editor_video;
		base::list < uint8_t > editor_export_pixels;
		base::list < base::list < uint8_t > > editor_clip_frames;

		float editor_stop_time = -1.0f;

		void editor_step_frame ( int32_t direction );

		void editor_timeline_tick ( );

		void editor_lane_record ( );

		bool editor_set_child_delay ( int32_t instance, float seconds );

		int32_t editor_delay_instance = -1;

		bool editor_module_is_muted ( uint32_t id ) const;

		void editor_module_mute ( uint32_t id );

		void editor_onion_tick ( );

		float editor_timeline_end ( ) const;

		void draw_editor_timeline ( math::rect area );

		bool editor_timeline = true;
		bool editor_onion = false;
		float editor_loop_in = -1.0f;
		float editor_loop_out = -1.0f;
		int32_t editor_scrub = 0;
		bool editor_scrub_resume = false;
		float editor_ghost_next = 0.0f;
		float editor_range_anchor = 0.0f;
		plugin::scroller editor_lane_scroll;

		bool editor_reset_value ( assets::kv3_tree& tree, int32_t item, const assets::schema_param& param );

		bool editor_is_default ( const assets::kv3_tree& tree, int32_t item, const assets::schema_param& param ) const;

		bool draw_editor_picker ( uint32_t owner_id, float left, float right, float& y, double* rgb );

		void draw_editor_swatch ( math::rect area, const double* rgb );

		bool draw_editor_curve ( assets::kv3_tree& tree, int32_t curve, float left, float right, float& y );

		bool draw_editor_gradient ( assets::kv3_tree& tree, int32_t gradient, float left, float right, float& y );

		void editor_texture_filter ( );

		void editor_preview_texture ( const wchar_t* path );

		bool draw_editor_texture ( assets::kv3_tree& tree, int32_t item, float left, float right, float& y );

		uint32_t editor_texture_open = 0;
		plugin::field editor_texture_query;
		uint32_t editor_texture_revision = 0xFFFFFFFFu;
		int32_t editor_texture_archive = -1;
		base::list < int32_t > editor_texture_rows;
		int32_t editor_texture_total = 0;
		base::text editor_preview_path;
		uint32_t editor_preview_stamp = 0xFFFFFFFFu;
		bool editor_preview_ok = false;
		bool editor_preview_found = false;
		int32_t editor_preview_width = 0;
		int32_t editor_preview_height = 0;
		int32_t editor_preview_image_width = 0;
		int32_t editor_preview_image_height = 0;
		int32_t editor_preview_sequences = 0;
		int32_t editor_preview_frames = 0;
		base::list < uint8_t > editor_preview_bgra;

		void editor_import_scan ( );

		void editor_import_filter ( );

		bool editor_game_system ( const wchar_t* game_path, base::list < uint8_t >& bytes, assets::particle_system& out ) const;

		import_thumb* editor_thumb ( int32_t entry, int32_t& budget );

		void editor_child_refs ( const assets::kv3_tree& tree, base::list < int32_t >& out ) const;

		void editor_fork_folder ( base::writer& out ) const;

		int32_t editor_fork_tree ( const wchar_t* game_path, const wchar_t* folder, int32_t depth );

		bool editor_add_child_ref ( int32_t parent, const wchar_t* path );

		bool editor_import_link ( int32_t entry );

		bool editor_import_fork ( int32_t entry );

		bool editor_import_merge ( int32_t entry );

		bool editor_fork_linked ( int32_t system, bool commit = true );

		int32_t editor_fork_all ( );

		bool editor_save_whole = false;

		void draw_editor_import ( math::rect area );

		void draw_editor_thumb ( math::rect area, int32_t entry, int32_t& budget );

		void draw_editor_thumb_scene ( math::rect area, const import_thumb& thumb );

		void editor_new_template ( int32_t kind, const wchar_t* name = nullptr );

		void editor_preview_controls ( );

		void editor_template_previews ( );

		void draw_editor_start ( math::rect area );

		bool editor_headless ( ) const;

		bool editor_autosave_folder ( base::writer& out ) const;

		bool editor_autosave_root ( base::writer& out ) const;

		void editor_autosave_tick ( );

		bool editor_recover ( );

		void editor_ab_toggle ( );

		void draw_editor_checks ( math::rect area );

		bool editor_apply_preset ( int32_t preset );

		bool editor_presets_file ( base::writer& out ) const;

		void editor_presets_load ( );

		void editor_presets_store ( );

		bool editor_save_user_preset ( );

		bool editor_apply_user_preset ( int32_t index );

		bool editor_delete_user_preset ( int32_t index );

		int32_t editor_user_preset_count ( );

		const wchar_t* editor_user_preset_name ( int32_t index );

		assets::kv3_tree editor_presets;
		bool editor_presets_loaded = false;

		services::archive_access* editor_archive_override = nullptr;
		bool editor_start_open = false;
		plugin::scroller editor_start_scroll;
		base::list < import_thumb > editor_template_thumbs;
		double editor_autosave_clock = 0.0;
		base::list < assets::effect_system > editor_ab;
		bool editor_ab_showing = false;
		bool editor_checks_open = false;
		plugin::scroller editor_checks_scroll;

		bool editor_import_open = false;
		plugin::field editor_import_query;
		uint32_t editor_import_revision = 0xFFFFFFFFu;
		bool editor_import_contents = false;
		bool editor_import_contents_seen = false;
		base::list < int32_t > editor_import_entries;
		base::list < base::text > editor_import_words;
		base::list < uint8_t > editor_import_ready;
		int32_t editor_import_indexed = 0;
		int32_t editor_import_archive = -1;
		uint64_t editor_import_key = 0;
		base::text editor_merge_note;
		int32_t editor_merge_entry = -1;
		bool editor_import_cached = false;

		bool editor_index_file ( base::writer& out ) const;

		void editor_import_info ( int32_t entry, base::writer& out ) const;
		base::list < int32_t > editor_import_rows;
		int32_t editor_import_pick = -1;
		plugin::scroller editor_import_scroll;
		base::list < import_thumb > editor_thumbs;
		double editor_import_click_time = 0.0;
		int32_t editor_import_click_entry = -1;

		float editor_module_cost ( int32_t system, int32_t item ) const;

		void editor_heaviest ( base::writer& out ) const;

		uint64_t editor_controls_used ( ) const;

		void editor_control_tick ( );

		bool editor_project ( const float* point, math::rect view, math::vec2& out ) const;

		void editor_shape_lines ( base::list < float >& lines, render::color tint ) const;

		void editor_build_overlay ( );

		void editor_pick_particle ( math::rect view, math::vec2 at, float reach );

		void draw_editor_viewport ( math::rect view );

		bool editor_grid = true;
		bool editor_stats = true;
		int32_t editor_control_motion [ assets::particle_control_limit ] = { };
		float editor_control_base [ assets::particle_control_limit ] [ 3 ] = { };
		int32_t editor_control_pick = 0;
		int32_t editor_control_drag = -1;
		bool editor_gizmo_drag = false;
		int32_t editor_stand_in = 0;

		void editor_set_stand_in ( int32_t index );

		int32_t editor_system_owner ( int32_t system ) const;

		void editor_system_title ( int32_t system, int32_t owner, base::writer& out ) const;
		base::list < uint32_t > editor_vector_links;

		int32_t editor_gizmo_vector ( int32_t& cp ) const;

		bool editor_gizmo_point ( math::rect view, math::vec2& screen, math::vec2& anchor ) const;

		bool editor_gizmo_move ( const float* moved );

		bool editor_vector_linked ( uint32_t id ) const;

		uint32_t editor_eyedrop = 0;

		bool editor_sample_color ( math::rect view, math::vec2 at, float reach, double* rgb ) const;

		bool editor_eyedrop_apply ( const double* rgb );
		bool editor_view_pressed = false;
		bool editor_view_moved = false;
		math::vec2 editor_view_press;
		double editor_fly_clock = 0.0;
		base::text editor_pick_note;
		math::vec2 editor_pick_at;
		double editor_pick_time = -1.0;
		math::rect editor_preview_area;

		bool editor_advanced_open = false;
		uint64_t editor_typing = 0;
		int32_t editor_tab_move = 0;
		base::text editor_focus_key;
		double editor_focus_at = -10.0;
		float editor_inspector_top = 0.0f;
		int32_t editor_warning_jump = -1;

		void editor_jump_warning ( int32_t system, uint32_t item, const wchar_t* field, const wchar_t* library );
		uint64_t editor_tab_target = 0;
		base::list < uint64_t > editor_number_ids;
		base::list < uint64_t > editor_number_last;

		void editor_begin_typing ( uint64_t id, double value );
		double editor_type_start = 0.0;
		plugin::field editor_type_field;
		uint64_t editor_click_id = 0;
		double editor_click_time = 0.0;
		uint32_t editor_color_open = 0;
		uint32_t editor_hue_owner = 0;
		float editor_hue = 0.0f;
		plugin::field editor_hex_field;
		uint32_t editor_hex_owner = 0;
		int32_t editor_curve_key = -1;
		uint32_t editor_curve_owner = 0;
		int32_t editor_stop = -1;
		uint32_t editor_stop_owner = 0;

		base::list < uint8_t > editor_muted;
		int32_t editor_solo = -1;
		assets::kv3_tree editor_clip;
		int32_t editor_clip_section = -1;
		bool editor_clip_ready = false;
		uint32_t editor_drag_module = 0;
		uint32_t editor_press_module = 0;
		math::vec2 editor_drag_press;
		int32_t editor_drop_list = -1;
		int32_t editor_drop_at = -1;
		float editor_drop_y = 0.0f;

		void show_particle_editor ( );

		bool editor_open_entry ( int32_t entry, bool fork = false );

		bool editor_add_module ( const wchar_t* name );

		bool editor_showing ( ) const;

		void editor_new_effect ( );

		int32_t editor_load_system ( const wchar_t* path, bool linked );

		void editor_load_children ( );

		void editor_rebuild ( bool reset );

		void editor_changed ( const wchar_t* label, uint64_t merge );

		void editor_go ( int32_t state );

		void editor_frame_camera ( );

		bool editor_number ( uint64_t id, math::rect area, double& value, double step );

		void draw_particle_editor ( math::rect area );

		void draw_editor_toolbar ( math::rect area );

		void draw_editor_tree ( math::rect area );

		void draw_editor_inspector ( math::rect area );

		void draw_editor_value ( assets::kv3_tree& tree, int32_t item, const assets::schema_class* owner, int32_t depth, float left, float right, float& y );

		bool draw_editor_field ( assets::kv3_tree& tree, int32_t item, const assets::schema_class* owner, int32_t depth, float left, float right, float& y, const assets::schema_class*& inner, bool& skip_type );

		void draw_editor_unset (assets::kv3_tree& tree, int32_t item, const assets::schema_class* owner, float left, float right, float& y );

		void draw_editor_library ( math::rect area );

		void editor_finish_drag ( );

		void editor_load_schema ( );

		void editor_library_filter ( );

		void draw_editor_history ( math::rect area );

		void draw_editor_preview ( math::rect area );

		bool editor_alone = false;
		bool editor_open = false;
		bool editor_scene_wanted = false;
		bool editor_history = false;
		assets::particle_effect editor_effect;
		assets::particle_scene editor_scene;
		stage::particle_player editor_player;
		render::orbit_camera editor_camera;
		int32_t editor_system = 0;
		uint32_t editor_item = 0;
		uint32_t editor_built = 0xFFFFFFFFu;
		plugin::scroller editor_tree_scroll;
		plugin::scroller editor_inspector_scroll;
		math::vec2 editor_grab;
		double editor_drag_start = 0.0;
		base::text editor_note;
		bool editor_edited = false;
		int32_t editor_backdrop = 0;

		render::color editor_backdrop_color ( ) const;

		float editor_grid_step ( ) const;
		assets::particle_schema editor_schema;
		bool editor_schema_loaded = false;
		uint32_t editor_enum_open = 0;
		bool editor_unset_open = false;
		int32_t editor_tree_mode = 0;
		plugin::field editor_library_query;
		int32_t editor_library_pick = 0;
		base::list < int32_t > editor_library_rows;
		base::text editor_drag_class;
		math::rect editor_tree_area;
		plugin::scroller editor_library_scroll;
		math::vec2 editor_library_press;
		double editor_library_click_time = 0.0;
		int32_t editor_library_click_row = -1;
		bool editor_library_keyed = false;
		stage::particle_stage editor_stage;
		math::vec2 editor_orbit_grab;
		bool scene_wanted = false;
		stage::scene_frame preview_frame;
		base::list < base::list < uint16_t > > editor_lane_counts;
		uint32_t editor_lane_revision = 0;
		base::list < uint32_t > editor_module_muted;
		uint32_t editor_module_solo = 0;
		int32_t editor_overlay = 0;
		uint32_t editor_highlight_item = 0;
		double editor_highlight_at = -10.0;
		uint64_t editor_number_hover = 0;
		double editor_number_nudge = 0.0;
		layout::dock editor_dock;
		int32_t editor_panes [ 4 ] = { -1, -1, -1, -1 };

		void editor_layout_setup ( );

		void editor_layout_save ( );

		bool editor_layout_file ( base::writer& out ) const;

	};

	constexpr int32_t plugin_command_count = 1;

	extern const plugin::about plugin_about;

	extern const plugin::command_info plugin_commands [ plugin_command_count ];

	plugin::tool* create ( uint32_t version );

}