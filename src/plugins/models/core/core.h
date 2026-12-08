#pragma once

#include "plugins/kit/kit.h"
#include "plugins/shared/services/services.h"
#include "plugins/shared/model_scene/model_scene.h"
#include "plugins/shared/doc_history/doc_history.h"
#include "plugins/shared/local_archive/local_archive.h"
#include "render/camera/camera.h"
#include "render/video/video.h"
#include "render/trace/scene/scene.h"
#include "plugins/shared/layout/layout.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/model_outline/model_outline.h"
#include "assets/vmdl/vmdl.h"
#include "assets/anim/anim.h"
#include "assets/nm_anim/nm_anim.h"
#include "assets/nm_graph/nm_graph.h"
#include "assets/keys/keys.h"
#include "assets/weights/weights.h"
#include "assets/mesh_import/mesh_import.h"
#include "assets/paint/paint.h"
#include "assets/texture/texture.h"
#include "base/writer/writer.h"

namespace models {

	using plugin::tone;

	namespace metric = ui::metric;

	constexpr int32_t plugin_command_count = 1;

	struct vertex_span {

		int32_t mesh = -1;
		int32_t buffer = -1;
		int32_t first = 0;
		int32_t count = 0;

	};

	struct model_companion {

		base::text path;
		base::text attach;
		assets::model_mesh mesh;
		base::list < int32_t > bones;
		int32_t matched = 0;
		base::list < base::text > attachment_names;
		base::list < int32_t > attachment_bones;
		base::list < float > attachment_offsets;

	};

	struct studio_request {

		int32_t width = 1920;
		int32_t height = 1080;
		int32_t samples = 128;
		int32_t bounces = 4;
		int32_t frames = 1;
		int32_t first_frame = 0;
		int32_t frame_step = 1;
		float yaw = 35.0f;
		float pitch = 8.0f;
		float zoom = 1.0f;
		float turn = 0.0f;
		float field = 30.0f;
		float exposure = 1.0f;
		float focus = -1.0f;
		bool light = false;
		bool animate = false;
		bool denoise = true;
		base::text finishes;

	};

	class editor : public plugin::kit, public plugin::tool, public services::model_editing {

	public:

		const plugin::about& describe ( ) const override;

		void attach ( plugin::host& owner_host ) override;

		int32_t command_count ( ) const override;

		const plugin::command_info* command ( int32_t index ) const override;

		void run ( int32_t index ) override;

		void draw ( math::rect area ) override;

		bool alone ( ) const override;

		bool script ( const wchar_t* word, const wchar_t* rest ) override;

		bool wants_scene ( ) const override;

		void render_scene ( ) override;

		void lost_device ( ) override;

		void draw_model_viewport ( math::rect view );

		void build_model_overlay ( );

		void draw_model_markers ( math::rect view );

		bool model_set_value ( int32_t block, int32_t item, const wchar_t* text, const wchar_t* label );

		bool model_undo ( );

		bool model_redo ( );

		void model_go ( int32_t at );

		void draw_model_history ( math::rect area );

		bool model_save ( const wchar_t* folder );

		base::text model_save_note;

		plugin::field model_save_folder;

		void model_rebuild ( );

		doc_history::history model_steps;

		plugin::field inspector_edit;

		int32_t inspector_edit_block = -1;

		int32_t inspector_edit_item = -1;

		double inspector_edit_started = 0.0;

		bool key ( uint32_t code ) override;

		int32_t model_bone_index ( const wchar_t* name ) const;

		bool model_attachment_point ( int32_t row, float* out ) const;

		render::orbit_camera model_camera;

		stage::model_scene model_stage;

		stage::scene_frame model_frame;

		base::list < float > model_lines;

		int32_t model_lines_revision = 0;

		int32_t model_mesh_revision = 0;

		int32_t model_overlay_pick = -2;

		plugin::scene_view model_render_mode = plugin::scene_view::LIT;

		bool model_scene_wanted = false;

		bool model_frame_pending = false;

		bool model_show_bones = true;

		bool model_show_hitboxes = true;

		void build_hitbox_overlay ( );

		void build_physics_overlay ( );

		bool model_show_physics = false;

		bool model_fit_hitbox ( int32_t row );

		bool model_transform_physics ( int32_t row, const float* offset, float scale );

		bool model_transform_mesh ( int32_t mesh, const float* offset, float scale );

		int32_t model_mesh_number ( int32_t row ) const;

		bool model_buffer_report ( base::writer& text ) const;

		float draw_mesh_tools ( float y, float left, float right );

		plugin::field model_mesh_field;

		base::list < int32_t > model_selection;

		base::list < vertex_span > model_spans;

		int32_t model_span_total = 0;

		bool model_spans_ready = false;

		bool model_box_selecting = false;

		math::vec2 model_box_from;

		plugin::field model_selection_field;

		bool model_refresh_spans ( );

		bool model_move_selection ( const float* offset, float scale );

		int32_t model_grow_selection ( );

		int32_t model_delete_faces ( );

		int32_t model_bind_selection ( int32_t bone );

		bool model_skeleton_edit ( int32_t op, const wchar_t* first, const wchar_t* second, const float* values, int32_t count, base::writer& note );

		bool model_hull_edit ( int32_t row, bool from_selection, base::writer& note );

		bool model_ragdoll ( float seconds, base::writer& note );

		bool model_joint_edit ( const wchar_t* op, int32_t index, int32_t body1, int32_t body2, const float* limits, base::writer& note );

		bool model_joint_report ( base::writer& text ) const;

		bool model_export_gltf ( const wchar_t* path, base::writer& note );

		bool model_import_gltf ( const wchar_t* path, base::writer& note );

		bool model_export_file ( const wchar_t* path, base::writer& note );

		bool model_import_file ( const wchar_t* path, base::writer& note );

		int32_t model_weight_op ( int32_t op, int32_t bone, float amount, int32_t source_mesh, base::writer& note );

		float draw_bone_tools ( float y, float left, float right );

		float draw_attachment_tools ( float y, float left, float right );

		plugin::field model_bone_name_field;

		plugin::field model_bone_parent_field;

		plugin::field model_bone_pose_field;

		plugin::field model_attach_field;

		plugin::field model_weight_field;

		void draw_weight_marks ( math::rect view );

		int32_t model_select_box ( math::rect box, math::rect view, bool add );

		int32_t model_select_rule ( const wchar_t* rule, double value, bool add );

		void draw_selection_tools ( math::rect area );

		void draw_selection_marks ( math::rect view );

		bool model_play_effect ( int32_t row, const wchar_t* path );

		void model_stop_effect ( );

		float draw_attachment_effect ( float y, float left, float right );

		assets::particle_scene model_effect;

		stage::particle_stage model_effect_stage;

		stage::particle_player model_effect_player;

		base::text model_effect_path;

		int32_t model_effect_row = -1;

		plugin::field model_effect_field;

		const float* bone_world ( int32_t bone ) const;

		void model_load_animations ( const uint8_t* data, uint64_t size );

		bool model_pick_animation ( int32_t clip );

		void advance_model_animation ( );

		void draw_model_timeline ( math::rect area );

		int32_t model_clip_index ( const wchar_t* name ) const;

		assets::anim_set model_anims;

		int32_t model_anim = -1;

		double model_anim_time = 0.0;

		double model_anim_clock = 0.0;

		bool model_anim_playing = true;

		float model_anim_speed = 1.0f;

		int32_t model_anim_frame = -1;

		base::list < float > model_pose_world;

		base::list < float > model_skinned;

		bool model_skin_pending = false;

		int32_t model_anim_row = -1;

		bool model_animating ( ) const;

		bool model_posed ( ) const;

		bool model_solve_ik ( int32_t bone, const float* target, bool look_at );

		bool model_ik_active = false;

		bool model_solve_aim ( int32_t bone, int32_t chain, const wchar_t* attachment, const float* target, base::writer& note );

		bool model_root_motion ( const wchar_t* op, const float* values, base::writer& note );

		bool model_blend_clip ( const wchar_t* other_path, float weight, bool additive, const wchar_t* mask_bone, const wchar_t* folder, base::writer& note );

		void model_frame_pose ( int32_t frame, base::list < float >& world );

		int32_t model_onion_step = 0;

		int32_t model_onion_count = 2;

		void build_onion_overlay ( );

		bool model_set_onion ( int32_t step, int32_t count, base::writer& note );

		int32_t model_key_revision = 0;

		int32_t model_curve_bone = -1;

		int32_t model_curve_track = -1;

		int32_t model_curve_revision = -1;

		int32_t model_curve_drag = -1;

		int32_t model_curve_frame = 0;

		base::list < float > model_curve_cache;

		void draw_model_curves ( math::rect area );

		bool model_set_curve ( int32_t bone, int32_t frame, int32_t channel, float degrees, base::writer& note );

		bool model_curve_report ( int32_t bone, base::writer& text );

		assets::editable_doc model_graph_doc;

		int32_t model_graph_pick = -1;

		int32_t model_graph_fields_node = -1;

		plugin::field model_graph_node_fields [ 12 ];

		bool model_graph_reload ( );

		bool model_graph_set_field ( int32_t node, const wchar_t* key, const wchar_t* value, base::writer& note );

		bool model_graph_set_resource ( int32_t index, const wchar_t* path, base::writer& note );

		bool model_save_graph ( const wchar_t* folder, base::writer& note );

		int32_t model_uv_mesh = -1;

		int32_t model_uv_call = 0;

		int32_t model_uv_revision = -1;

		base::list < float > model_uv_points;

		base::list < uint32_t > model_uv_triangles;

		bool model_unwrap ( int32_t mesh, int32_t call, float margin, base::writer& note );

		bool model_clip_file ( const wchar_t* op, const wchar_t* path, const wchar_t* folder, base::writer& note );

		void draw_model_uvs ( math::rect area );

		bool model_clip_events ( const wchar_t* op, int32_t index, const wchar_t* id, float start, float duration, base::writer& note );

		bool model_open_graph ( const wchar_t* path );

		bool model_set_graph_value ( const wchar_t* parameter, const wchar_t* value );

		bool model_drive_graph ( );

		void draw_model_graph ( math::rect area );

		assets::nm_graph model_graph;
		base::list < assets::nm_graph > model_graph_children;

		assets::nm_graph_values model_graph_values;

		base::list < int32_t > model_graph_active;

		base::text model_graph_path;

		int32_t model_graph_clip = -1;

		bool model_graph_open = false;

		plugin::field model_graph_fields [ 24 ];

		bool model_current_clip ( base::text& name, int32_t& frames, float& fps, bool& loops ) const;

		bool model_play_game_clip ( const wchar_t* path );

		int32_t model_find_game_clips ( const wchar_t* filter, int32_t limit, base::list < base::text >& out, base::list < int32_t >& matched );

		int32_t model_skeleton_matches ( const wchar_t* skeleton_path );

		assets::nm_clip model_game_clip;

		base::text model_game_path;

		int32_t model_game_part = -1;

		base::list < int32_t > model_game_map;

		bool model_game_active = false;

		assets::editable_doc model_game_doc;

		bool model_rotate_clip_bone ( int32_t bone, const float* axis, float degrees );

		bool model_save_clip ( const wchar_t* folder, base::writer& note );

		base::list < assets::key_track > model_keys;

		assets::nm_clip_data model_key_base;

		bool model_key_base_set = false;

		bool model_rebake_keys ( );

		bool model_set_key ( int32_t bone, int32_t frame, const float* degrees, const float* translation, base::writer& note );

		bool model_clear_keys ( int32_t bone, int32_t frame, base::writer& note );

		bool model_key_report ( base::writer& text ) const;

		void draw_model_dope ( math::rect area );

		bool model_retarget_clip ( const wchar_t* template_path, const wchar_t* folder, base::writer& note );

		bool model_new_clip ( int32_t frames, float fps, base::writer& note );

		bool model_viewmodel_camera = false;

		float model_viewmodel_eye [ 3 ] = { -18.0f, -5.0f, 3.5f };

		render::orbit_camera model_saved_camera;

		void model_set_viewmodel_camera ( bool on, float fov );

		bool model_turntable_begin ( const wchar_t* target, int32_t frames, bool video, base::writer& note );

		void model_turntable_capture ( );

		bool model_render ( const wchar_t* path, const studio_request& request, base::writer& note );

		bool model_material_image ( const wchar_t* material, bool normal, assets::texture_image& out, int32_t& mode );

		bool model_material_cutout ( const wchar_t* material );

		void model_trace_materials ( const studio_request& request, render::trace_scene& scene, base::list < int32_t >& slots );

		void model_trace_geometry ( const base::list < float >* posed, const base::list < int32_t >& slots, render::trace_scene& scene );

		void model_trace_frame ( const studio_request& request, float turn, render::trace_scene& scene, float* bounds, bool fixed, render::trace_settings& settings, render::trace_camera& camera );

		bool model_turning = false;

		bool model_turn_video = false;

		int32_t model_turn_frame = 0;

		int32_t model_turn_total = 0;

		float model_turn_yaw = 0.0f;

		base::text model_turn_target;

		base::list < uint8_t > model_turn_pixels;

		render::video_writer model_video;

		bool model_browsing = false;

		plugin::field model_browse_field;

		base::text model_browse_filter;

		base::list < int32_t > model_browse_entries;

		const assets::asset_archive* model_browse_source = nullptr;

		float model_browse_offset = 0.0f;

		void model_browse_refresh ( );

		void draw_model_browser ( math::rect area );

		base::list < uint8_t > model_thumb_atlas;

		base::list < int32_t > model_thumb_entries;

		base::list < int32_t > model_thumb_failed;

		int32_t model_thumb_next = 0;

		int32_t model_thumb_wanted = -1;

		int32_t model_thumb_revision = 0;

		assets::model_mesh model_thumb_mesh;

		stage::model_scene model_thumb_stage;

		int32_t model_thumb_slot ( int32_t entry ) const;

		void model_thumb_render ( );

		bool model_fork ( const wchar_t* game_path, base::writer& note );

		layout::dock model_dock;

		int32_t model_panes [ 4 ] = { };

		bool model_headless ( ) const;

		bool model_layout_file ( base::writer& out ) const;

		void model_layout_setup ( );

		void model_layout_save ( );

		bool model_export_vmdl ( const wchar_t* folder, base::writer& note );

		bool model_save_vpk ( const wchar_t* path, base::writer& note );

		assets::editable_doc model_original;

		bool model_diff_report ( base::writer& text ) const;

		bool model_check_report ( base::writer& text ) const;

		int32_t model_geometry_op ( const wchar_t* name, float amount, float depth, base::writer& note );

		bool model_import_mesh ( const wchar_t* path, int32_t mesh, int32_t call, bool skeleton, base::writer& note );

		bool model_import_source ( const assets::import_mesh& source, int32_t mesh, int32_t call, bool skeleton, base::writer& note );

		bool model_body ( const wchar_t* spec, int32_t mesh, int32_t call, bool only, float margin, base::writer& note );

		bool model_paint ( const wchar_t* spec, int32_t mesh, int32_t call, int32_t size, bool fresh, base::writer& note );

		void model_show_canvas ( const assets::paint_canvas& canvas );

		base::list < assets::paint_canvas > model_canvases;

		bool model_physics_mesh ( int32_t row, bool from_selection, base::writer& note );

		bool model_companion_op ( const wchar_t* op, const wchar_t* path, const wchar_t* attach, base::writer& note );

		void model_refresh_display ( );

		bool model_viewmodel_pair ( const wchar_t* weapon, const wchar_t* glove, base::writer& note );

		bool model_viewmodel_action ( const wchar_t* action, const wchar_t* effect, base::writer& note );

		bool model_companion_point ( int32_t companion, int32_t attachment, float* out ) const;

		int32_t model_effect_companion = -1;

		int32_t model_effect_companion_attachment = -1;

		base::list < model_companion > model_companions;

		assets::model_mesh model_display;

		int32_t model_display_revision = 0;

		int32_t model_display_mesh_revision = -1;

		int32_t model_display_companions = -1;

		int32_t model_companion_revision = 0;

		bool model_brush_dab ( math::vec2 at, math::rect view, bool subtract );

		int32_t model_brush_finish ( base::writer& note );

		int32_t model_brush_at ( int32_t bone, int32_t vertex, float radius, float strength, bool subtract, base::writer& note );

		bool model_brush_on = false;
		bool model_sculpt_on = false;
		bool model_sculpt_stroke = false;
		int32_t model_sculpt_brush = 0;
		int32_t model_sculpt_mirror = -1;
		int32_t model_sculpt_mesh = -1;
		int32_t model_sculpt_call = -1;
		int32_t model_sculpt_dabs = 0;
		int32_t model_sculpt_block = -1;
		math::vec2 model_sculpt_last;
		plugin::field model_sculpt_radius_field;
		plugin::field model_sculpt_strength_field;
		doc_history::doc_step model_sculpt_step;

		bool model_brush_stroke = false;

		math::vec2 model_brush_last;

		base::list < int32_t > model_brush_touched;

		base::list < assets::vertex_weights > model_brush_values;

		plugin::field model_geometry_field;

		int32_t model_edit_revision = 0;

		int32_t model_autosaved_revision = 0;

		double model_edit_time = 0.0;

		bool model_autosave_file ( base::writer& out ) const;

		bool model_autosave ( const wchar_t* path, base::writer& note );

		bool model_restore ( const wchar_t* path, base::writer& note );

		void model_autosave_tick ( );

		assets::editable_doc model_ab;

		doc_history::history model_ab_steps;

		bool model_ab_set = false;

		bool model_ab_showing = false;

		bool model_ab_op ( const wchar_t* op, base::writer& note );

		bool model_new_from_template ( const wchar_t* kind, const wchar_t* game_path, base::writer& note );

		bool model_preset ( const wchar_t* op, const wchar_t* path, base::writer& note );

		bool model_decimate ( int32_t mesh, float keep, base::writer& note );

		bool model_subdivide ( int32_t mesh, int32_t call, int32_t levels, base::writer& note );

		bool model_sculpt ( int32_t mesh, int32_t call, const wchar_t* brush, const wchar_t* points, float radius, float strength, const wchar_t* mirror, const wchar_t* delta, bool subtract, base::writer& note );

		bool model_sculpt_dab ( math::vec2 at, math::rect view, bool invert );

		int32_t model_sculpt_finish ( base::writer& note );

		void draw_sculpt_tools ( math::rect area );

		bool model_set_view ( const wchar_t* mode, base::writer& note );

		math::vec2 model_drag_from;

		int32_t self_test ( wchar_t* report, int32_t room ) override;

		bool harness ( ) override;

		void* service ( const wchar_t* name ) override;

		bool open_model_entry ( int32_t entry ) override;

		bool edited_model ( const wchar_t* path, base::list < uint8_t >& out ) override;

		bool open_model_bytes ( const uint8_t* data, uint64_t size, const wchar_t* path );

		services::archive_access* archive_service ( ) const;

		int32_t mcp_tool_count ( ) const override;

		const plugin::mcp_tool_info* mcp_tool ( int32_t index ) const override;

		bool mcp_call ( int32_t index, const plugin::mcp_argument* args, int32_t count, wchar_t* out, int32_t room ) override;

		int32_t model_field ( int32_t row, const wchar_t* path ) const;

		services::local_archive model_local_archive;

		services::archive_access* model_archive_override = nullptr;

		void draw_model_editor ( math::rect area );

		void draw_model_outliner ( math::rect area );

		void draw_model_inspector ( math::rect area );

		bool outline_hidden ( int32_t row ) const;

		assets::editable_doc model;

		base::list < assets::outline_item > model_outline;

		base::list < base::text > outline_closed;

		int32_t outline_pick = -1;

		plugin::scroller outline_scroll;

		plugin::scroller inspector_scroll;

		assets::model_mesh model_mesh;

		base::text model_problem;

		bool model_open = false;

		bool model_alone = false;

	};

	extern const plugin::about plugin_about;

	extern const plugin::command_info plugin_commands [ plugin_command_count ];

	plugin::tool* create ( uint32_t version );

}