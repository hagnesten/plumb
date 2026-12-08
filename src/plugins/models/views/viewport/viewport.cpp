#include "plugins/models/views/viewport/viewport.h"
#include "plugins/models/tools/hitbox/hitbox.h"
#include "plugins/models/tools/effects/effects.h"
#include "plugins/models/tools/graph/graph.h"
#include "plugins/models/tools/keying/keying.h"
#include "plugins/models/tools/turntable/turntable.h"
#include "plugins/models/tools/brush/brush.h"
#include "plugins/models/tools/curves/curves.h"
#include "plugins/models/tools/uv/uv.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

void models::push_overlay_line ( base::list < float >& lines, const float* a, const float* b, render::color tint ) {

	const float* points [ 2 ] = { a, b };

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

void models::editor::build_model_overlay ( ) {

	model_lines.clear ( );

	int32_t picked_bone = outline_pick >= 0 && outline_pick < model_outline.count ( ) && model_outline [ static_cast < size_t > ( outline_pick ) ].kind == assets::outline_kind::BONE ? static_cast < int32_t > ( model_outline [ static_cast < size_t > ( outline_pick ) ].stat ) : -1;
	render::color faint = ink ( tone::INK_FAINT );
	render::color accent = ink ( tone::ACCENT );

	for ( int32_t b = 0; model_show_bones && b < model_mesh.bones.count ( ); b++ ) {

		const assets::model_bone& bone = model_mesh.bones [ static_cast < size_t > ( b ) ];

		if ( bone.parent < 0 || bone.parent >= model_mesh.bones.count ( ) )
			continue;

		push_overlay_line ( model_lines, bone_world ( bone.parent ) + 12, bone_world ( b ) + 12, b == picked_bone ? accent : faint );

	}

	if ( model_show_bones )
		build_onion_overlay ( );

	if ( model_show_hitboxes )
		build_hitbox_overlay ( );

	if ( model_show_physics || ( outline_pick >= 0 && outline_pick < model_outline.count ( ) && model_outline [ static_cast < size_t > ( outline_pick ) ].kind == assets::outline_kind::PHYSICS ) )
		build_physics_overlay ( );

	model_lines_revision++;

}

void models::editor::draw_model_viewport ( math::rect view ) {

	plugin::painter& c = paint ( );
	uint64_t id = make_id ( "model_viewport" );
	plugin::widget& orbit = state ( id );

	if ( view.w < 8.0f || view.h < 8.0f )
		return;

	if ( outline_pick != model_anim_row ) {

		model_anim_row = outline_pick;

		if ( outline_pick >= 0 && outline_pick < model_outline.count ( ) && ( model_outline [ static_cast < size_t > ( outline_pick ) ].kind == assets::outline_kind::ANIMATION || model_outline [ static_cast < size_t > ( outline_pick ) ].kind == assets::outline_kind::SEQUENCE ) ) {

			int32_t clip = model_clip_index ( model_outline [ static_cast < size_t > ( outline_pick ) ].name.get ( ) );

			if ( clip >= 0 )
				model_pick_animation ( clip );

		}

	}


	if ( model_animating ( ) && view.h > timeline_height * 3.0f ) {

		draw_model_timeline ( math::rect ( view.x, view.bottom ( ) - timeline_height, view.w, timeline_height ) );
		view.h -= timeline_height;

		float dope_h = static_cast < float > ( base::min ( model_keys.count ( ), dope_rows ) ) * dope_row + 8.0f;

		if ( !model_keys.empty ( ) && view.h > dope_h * 3.0f ) {

			draw_model_dope ( math::rect ( view.x, view.bottom ( ) - dope_h, view.w, dope_h ) );
			view.h -= dope_h;

		}

		if ( model_curve_bone >= 0 && model_game_active && view.h > curve_pane_height * 2.5f ) {

			draw_model_curves ( math::rect ( view.x, view.bottom ( ) - curve_pane_height, view.w, curve_pane_height ) );
			view.h -= curve_pane_height;

		}

	}

	if ( model_uv_mesh >= 0 && view.h > uv_pane_height * 2.2f ) {

		draw_model_uvs ( math::rect ( view.x, view.bottom ( ) - uv_pane_height, view.w, uv_pane_height ) );
		view.h -= uv_pane_height;

	}

	advance_model_animation ( );
	interact ( id, view, orbit );
	scroll_region ( id, view );

	if ( model_frame_pending ) {

		stage::frame_model ( model_mesh, view.w / view.h, model_camera );
		model_frame_pending = false;

	}

	bool brush_ready = !model_sculpt_on && model_brush_on && outline_pick >= 0 && outline_pick < model_outline.count ( ) && model_outline [ static_cast < size_t > ( outline_pick ) ].kind == assets::outline_kind::BONE && model_mesh.skinned;
	float sculpt_pixels = 36.0f;
	double sculpt_field = 0.0;

	if ( model_sculpt_radius_field.text [ 0 ] && base::parse_real ( model_sculpt_radius_field.text, sculpt_field ) && sculpt_field > 2.0 )
		sculpt_pixels = static_cast < float > ( sculpt_field );

	if ( model_sculpt_on && active_id ( ) == id && press_event && !key_control && view.contains ( mouse ) ) {

		model_sculpt_last = mouse;
		model_sculpt_dab ( mouse, view, key_shift );

	} else if ( model_sculpt_stroke && mouse_down && math::abs ( mouse.x - model_sculpt_last.x ) + math::abs ( mouse.y - model_sculpt_last.y ) >= base::max ( sculpt_pixels * 0.2f, 3.0f ) ) {

		model_sculpt_dab ( mouse, view, key_shift );
		model_sculpt_last = mouse;

	}

	if ( model_sculpt_stroke && !mouse_down ) {

		base::writer note;

		if ( model_sculpt_finish ( note ) > 0 )
			model_save_note = base::text ( note.text ( ) );

	}

	if ( active_id ( ) == id && press_event && key_control && view.contains ( mouse ) ) {

		model_box_selecting = true;
		model_box_from = mouse;

	} else if ( active_id ( ) == id && press_event && brush_ready && view.contains ( mouse ) ) {

		model_brush_dab ( mouse, view, key_shift );
		model_brush_last = mouse;

	} else if ( model_brush_stroke && mouse_down && math::abs ( mouse.x - model_brush_last.x ) + math::abs ( mouse.y - model_brush_last.y ) >= brush_spacing ) {

		model_brush_dab ( mouse, view, key_shift );
		model_brush_last = mouse;

	}

	if ( model_brush_stroke && !mouse_down ) {

		base::writer note;

		if ( model_brush_finish ( note ) > 0 )
			model_save_note = base::text ( note.text ( ) );

	}

	if ( model_box_selecting && !mouse_down ) {

		math::rect box ( base::min ( model_box_from.x, mouse.x ), base::min ( model_box_from.y, mouse.y ), math::abs ( mouse.x - model_box_from.x ), math::abs ( mouse.y - model_box_from.y ) );

		model_box_selecting = false;
		model_select_box ( box, view, key_shift );

	}

	if ( active_id ( ) == id && mouse_down && !press_event && !model_box_selecting && !model_brush_stroke && !model_sculpt_stroke ) {

		float dx = mouse.x - model_drag_from.x;
		float dy = mouse.y - model_drag_from.y;

		if ( key_shift ) {

			float scale = model_camera.distance * 0.0016f;
			float yaw_sine = 0.0f;
			float yaw_cosine = 1.0f;

			math::sin_cos ( model_camera.yaw, yaw_sine, yaw_cosine );
			model_camera.center [ 0 ] += yaw_cosine * dx * scale;
			model_camera.center [ 2 ] -= yaw_sine * dx * scale;
			model_camera.center [ 1 ] += dy * scale;

		} else {

			model_camera.yaw -= dx * viewport_drag_speed;
			model_camera.pitch = base::clamp ( model_camera.pitch + dy * viewport_drag_speed, -1.5f, 1.5f );

		}

		redraw ( 2 );

	}

	model_drag_from = mouse;

	float wheel = take_wheel ( id );

	if ( wheel != 0.0f ) {

		model_camera.distance = base::clamp ( model_camera.distance * math::exp ( -wheel * viewport_zoom_step ), 0.5f, 100000.0f );
		redraw ( 2 );

	}

	if ( model_overlay_pick != outline_pick ) {

		model_overlay_pick = outline_pick;
		build_model_overlay ( );

	}

	if ( model_turning ) {

		model_camera.yaw = model_turn_yaw + 6.28318531f * static_cast < float > ( model_turn_frame ) / static_cast < float > ( base::max ( model_turn_total, 1 ) );
		stage::prepare_frame ( model_camera, math::rect ( 0.0f, 0.0f, static_cast < float > ( turntable_width ) * 0.5f, static_cast < float > ( turntable_height ) * 0.5f ), 1.0f, model_frame );

	} else
		stage::prepare_frame ( model_camera, view, dpi, model_frame );

	model_scene_wanted = true;

	if ( gpu ) {

		float middle [ 3 ] = { };
		float reach = 0.0f;

		for ( int32_t i = 0; i < 3; i++ ) {

			middle [ i ] = ( model_mesh.high [ i ] + model_mesh.low [ i ] ) * 0.5f;
			reach += ( model_mesh.high [ i ] - model_mesh.low [ i ] ) * ( model_mesh.high [ i ] - model_mesh.low [ i ] ) * 0.25f;

		}

		gpu->scene_mode ( model_render_mode );
		gpu->scene_shadow_bounds ( middle, math::sqrt ( reach ) * 1.05f, true );

	}

	c.scene ( view, 0.0f, 1.0f );
	draw_model_markers ( view );
	draw_weight_marks ( view );
	draw_selection_marks ( view );

	if ( model_box_selecting ) {

		math::rect box ( base::min ( model_box_from.x, mouse.x ), base::min ( model_box_from.y, mouse.y ), math::abs ( mouse.x - model_box_from.x ), math::abs ( mouse.y - model_box_from.y ) );

		c.fill ( box, 0.0f, ink ( tone::SELECT ) );
		c.fill ( math::rect ( box.x, box.y, box.w, 1.0f ), 0.0f, ink ( tone::ACCENT ) );
		c.fill ( math::rect ( box.x, box.bottom ( ) - 1.0f, box.w, 1.0f ), 0.0f, ink ( tone::ACCENT ) );
		c.fill ( math::rect ( box.x, box.y, 1.0f, box.h ), 0.0f, ink ( tone::ACCENT ) );
		c.fill ( math::rect ( box.right ( ) - 1.0f, box.y, 1.0f, box.h ), 0.0f, ink ( tone::ACCENT ) );
		redraw ( 2 );

	}

	math::vec2 toggle ( view.x + 10.0f + viewport_toggle_size * 0.5f, view.y + 10.0f + viewport_toggle_size * 0.5f );
	const bool* states [ 5 ] = { &model_show_bones, &model_show_hitboxes, &model_show_physics, &model_viewmodel_camera, &model_brush_on };
	const uint32_t glyphs [ 5 ] = { icons::PERSON, icons::LAYERS, icons::SHIELD, icons::VIDEO, icons::PENCIL };
	const wchar_t* tips [ 5 ] = { L"Show bones", L"Show hitboxes of the picked set", L"Show physics shapes: hulls, spheres and capsules", L"Viewmodel camera: look from the eye along the weapon, as in first person", L"Weight brush: drag to paint the picked bone's weight, Shift to remove it" };

	if ( brush_ready && view.contains ( mouse ) ) {

		c.ring ( mouse, brush_radius_pixels, 1.5f, 0.0f, 1.0f, ink ( tone::ACCENT ) );
		redraw ( 2 );

	}

	for ( int32_t k = 0; k < ( model_mesh.skinned ? 5 : 4 ); k++ ) {

		if ( *states [ k ] )
			c.fill ( math::rect ( toggle.x - viewport_toggle_size * 0.5f, toggle.y - viewport_toggle_size * 0.5f, viewport_toggle_size, viewport_toggle_size ), metric::radius, ink ( tone::SELECT ) );

		if ( icon_button ( make_id ( "model_overlay_toggle", k ), toggle, viewport_toggle_size, glyphs [ k ], 12.0f, tips [ k ] ) ) {

			if ( k == 0 )
				model_show_bones = !model_show_bones;
			else if ( k == 1 )
				model_show_hitboxes = !model_show_hitboxes;
			else if ( k == 2 )
				model_show_physics = !model_show_physics;
			else if ( k == 3 )
				model_set_viewmodel_camera ( !model_viewmodel_camera, viewmodel_fov );
			else
				model_brush_on = !model_brush_on;

			model_overlay_pick = -2;
			redraw ( 2 );

		}

		toggle.x += viewport_toggle_size + 4.0f;

	}

	if ( model_sculpt_on )
		c.fill ( math::rect ( toggle.x - viewport_toggle_size * 0.5f, toggle.y - viewport_toggle_size * 0.5f, viewport_toggle_size, viewport_toggle_size ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "model_sculpt_toggle" ), toggle, viewport_toggle_size, icons::TAP, 12.0f, L"Sculpt: drag on the mesh with the brush picked in the inspector, Shift inverts" ) ) {

		model_sculpt_on = !model_sculpt_on;
		redraw ( 2 );

	}

	toggle.x += viewport_toggle_size + 4.0f;

	if ( model_sculpt_on && view.contains ( mouse ) ) {

		c.ring ( mouse, sculpt_pixels, 1.5f, 0.0f, 1.0f, ink ( tone::ACCENT ) );
		redraw ( 2 );

	}

	if ( model_animating ( ) ) {

		if ( model_onion_step > 0 )
			c.fill ( math::rect ( toggle.x - viewport_toggle_size * 0.5f, toggle.y - viewport_toggle_size * 0.5f, viewport_toggle_size, viewport_toggle_size ), metric::radius, ink ( tone::SELECT ) );

		if ( icon_button ( make_id ( "model_onion_toggle" ), toggle, viewport_toggle_size, icons::HISTORY, 12.0f, L"Onion skin: ghost skeletons of the poses before and after this frame" ) ) {

			base::writer note;

			model_set_onion ( model_onion_step > 0 ? 0 : 3, model_onion_count, note );
			model_save_note = base::text ( note.text ( ) );

		}

	}

	if ( orbit.hover > 0.5f )
		cursor ( plugin::pointer::HAND );

}

void models::editor::model_set_viewmodel_camera ( bool on, float fov ) {

	if ( on == model_viewmodel_camera && !on )
		return;

	if ( on ) {

		if ( !model_viewmodel_camera )
			model_saved_camera = model_camera;

		float half = fov * 0.00872664626f;
		float vertical = 2.0f * math::atan2 ( math::sin ( half ) * 9.0f, math::cos ( half ) * 16.0f );

		model_camera.yaw = -1.57079633f;
		model_camera.pitch = 0.0f;
		model_camera.distance = viewmodel_eye_distance;
		model_camera.center [ 0 ] = model_viewmodel_eye [ 0 ] + viewmodel_eye_distance;
		model_camera.center [ 1 ] = model_viewmodel_eye [ 2 ];
		model_camera.center [ 2 ] = -model_viewmodel_eye [ 1 ];
		model_camera.field = vertical;

	} else
		model_camera = model_saved_camera;

	model_viewmodel_camera = on;
	redraw ( 2 );

}

int32_t models::editor::model_bone_index ( const wchar_t* name ) const {

	for ( int32_t b = 0; name && b < model_mesh.bones.count ( ); b++ )
		if ( base::same_text ( model_mesh.bones [ static_cast < size_t > ( b ) ].name.get ( ), name ) )
			return b;

	return -1;

}

bool models::editor::model_attachment_point ( int32_t row, float* out ) const {

	if ( row < 0 || row >= model_outline.count ( ) )
		return false;

	const assets::outline_item& item = model_outline [ static_cast < size_t > ( row ) ];

	if ( item.kind != assets::outline_kind::ATTACHMENT || item.block < 0 || item.node < 0 )
		return false;

	const assets::kv3_tree& tree = model.blocks [ static_cast < size_t > ( item.block ) ].tree;
	int32_t value = assets::tree_child ( tree, item.node, L"value" );
	int32_t names = value >= 0 ? assets::tree_child ( tree, value, L"m_influenceNames" ) : -1;
	int32_t offsets = value >= 0 ? assets::tree_child ( tree, value, L"m_vInfluenceOffsets" ) : -1;

	if ( names < 0 || offsets < 0 || tree.items [ static_cast < size_t > ( names ) ].children.empty ( ) || tree.items [ static_cast < size_t > ( offsets ) ].children.empty ( ) )
		return false;

	int32_t bone = model_bone_index ( tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( names ) ].children [ 0 ] ) ].text.get ( ) );
	int32_t offset = tree.items [ static_cast < size_t > ( offsets ) ].children [ 0 ];
	float local [ 3 ] = { };

	for ( int32_t i = 0; i < 3 && i < tree.items [ static_cast < size_t > ( offset ) ].children.count ( ); i++ ) {

		const assets::kv3_item& part = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( offset ) ].children [ static_cast < size_t > ( i ) ] ) ];

		local [ i ] = static_cast < float > ( part.kind == assets::kv3_kind::REAL ? part.real : static_cast < double > ( part.integer ) );

	}

	if ( bone < 0 ) {

		for ( int32_t i = 0; i < 3; i++ )
			out [ i ] = local [ i ];

		return true;

	}

	float view [ 3 ] = { };

	source_to_view ( local, view );
	stage::transform_point ( bone_world ( bone ), view, out );

	return true;

}

void models::editor::draw_model_markers ( math::rect view ) {

	plugin::painter& c = paint ( );
	int32_t picked_bone = outline_pick >= 0 && outline_pick < model_outline.count ( ) && model_outline [ static_cast < size_t > ( outline_pick ) ].kind == assets::outline_kind::BONE ? static_cast < int32_t > ( model_outline [ static_cast < size_t > ( outline_pick ) ].stat ) : -1;

	c.push_clip ( view );

	for ( int32_t b = 0; model_show_bones && b < model_mesh.bones.count ( ); b++ ) {

		math::vec2 at;

		if ( !stage::project_point ( model_frame, view, bone_world ( b ) + 12, at ) )
			continue;

		bool picked = b == picked_bone;

		c.circle ( at, picked ? 5.0f : 2.5f, picked ? ink ( tone::ACCENT ) : ink ( tone::INK_FAINT ) );

		if ( picked )
			c.text ( model_mesh.bones [ static_cast < size_t > ( b ) ].name.get ( ), render::font::SMALL, math::vec2 ( at.x + 9.0f, at.y - 9.0f ), ink ( tone::ACCENT ) );

	}

	float point [ 3 ] = { };
	math::vec2 at;

	if ( model_attachment_point ( outline_pick, point ) && stage::project_point ( model_frame, view, point, at ) ) {

		c.ring ( at, 6.0f, 1.5f, 0.0f, 6.2832f, ink ( tone::ACCENT ) );
		c.circle ( at, 2.0f, ink ( tone::ACCENT ) );
		c.text ( model_outline [ static_cast < size_t > ( outline_pick ) ].name.get ( ), render::font::SMALL, math::vec2 ( at.x + 10.0f, at.y - 10.0f ), ink ( tone::ACCENT ) );

	}

	c.pop_clip ( );

}

bool models::editor::wants_scene ( ) const {

	return model_scene_wanted;

}

void models::editor::render_scene ( ) {

	if ( !model_scene_wanted || !gpu )
		return;

	model_scene_wanted = false;
	sync ( );

	if ( ( model_browsing || !model_open ) && model_thumb_wanted >= 0 ) {

		model_thumb_render ( );

		return;

	}
	model_stage.source = archive_service ( );
	model_refresh_display ( );

	int32_t uploads_before = model_stage.mesh_uploads;

	if ( ( model_animating ( ) || model_ik_active ) && model_skin_pending && model_stage.mesh_uploaded == model_display_revision && model_skinned.count ( ) == model_display.vertices.count ( ) * stage::mesh_vertex_floats ) {

		gpu->scene_update_vertices ( model_skinned.data ( ), model_display.vertices.count ( ) );
		model_skin_pending = false;

	}

	base::list < float > quads;
	base::list < int32_t > batches;
	float point [ 3 ] = { };

	bool anchored = !model_effect.entries.empty ( ) && ( model_effect_row >= 0 ? model_attachment_point ( model_effect_row, point ) : model_companion_point ( model_effect_companion, model_effect_companion_attachment, point ) );

	if ( anchored ) {

		float source [ 3 ] = { };

		view_to_source ( point, source );

		for ( int32_t i = 0; i < 3; i++ ) {

			model_effect.control [ 0 ] [ i ] = source [ i ];
			model_effect.control_base [ 0 ] [ i ] = source [ i ];

		}

		model_effect.control_motion [ 0 ] = 0;
		model_effect_stage.build_quads ( model_effect, model_effect_player, model_camera, quads, batches );
		redraw ( 2 );

	}

	base::list < float > no_lines;

	model_stage.render ( *gpu, this, model_display, model_display_revision, 1u, model_mesh.default_groups, model_frame, ink ( tone::SUNKEN ), model_turning ? no_lines : model_lines, model_turning ? -1 - model_lines_revision : model_lines_revision, model_effect.entries.empty ( ) ? nullptr : &model_effect_stage, &quads, &batches );

	if ( ( model_animating ( ) || model_ik_active ) && model_stage.mesh_uploads != uploads_before ) {

		model_skin_pending = true;
		redraw ( 2 );

	}

	model_turntable_capture ( );

}

void models::editor::lost_device ( ) {

	model_stage.textures_uploaded = -1;
	model_stage.mesh_uploaded = -1;
	model_stage.lines_uploaded = -1;
	model_effect_stage.uploaded = -1;

}