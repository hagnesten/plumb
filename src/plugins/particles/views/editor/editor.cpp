#include "plugins/particles/views/editor/editor.h"
#include "plugins/particles/tools/panes/panes.h"
#include "plugins/particles/views/save/save.h"
#include "plugins/particles/views/timeline/timeline.h"
#include "plugins/particles/views/viewport/viewport.h"
#include "plugins/particles/views/import/import.h"
#include "plugins/particles/tools/frames/frames.h"
#include "plugins/particles/tools/edits/edits.h"
#include "ui/style/icons/icons.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"
#include "base/expression/expression.h"
#include "assets/kv3_numbers/kv3_numbers.h"

void particles::editor::editor_begin_typing ( uint64_t id, double value ) {

	base::writer shown;

	if ( value == static_cast < double > ( static_cast < int64_t > ( value ) ) && math::abs ( static_cast < float > ( value ) ) < 1e9f )
		shown.number ( static_cast < int64_t > ( value ) );
	else
		assets::kv3_real_text ( value, false, shown );

	editor_typing = id;
	editor_type_start = clock;
	editor_click_id = 0;
	set_field_text ( editor_type_field, shown.text ( ) );
	focus ( make_id ( "editor_type_field" ), editor_type_field, true );

}

bool particles::editor::editor_number ( uint64_t id, math::rect area, double& value, double step ) {

	plugin::painter& c = paint ( );
	uint64_t type_id = make_id ( "editor_type_field" );

	editor_number_ids.push ( id );

	if ( editor_tab_target == id && editor_typing != id ) {

		editor_tab_target = 0;
		editor_begin_typing ( id, value );

	}

	if ( editor_typing == id ) {

		bool submitted = text_field ( type_id, editor_type_field, area, L"", 0, render::font::MONO );

		if ( editor_tab_move != 0 ) {

			int32_t at = -1;

			for ( int32_t k = 0; k < editor_number_last.count ( ); k++ )
				at = editor_number_last [ static_cast < size_t > ( k ) ] == id ? k : at;

			int32_t count = editor_number_last.count ( );

			editor_tab_target = at >= 0 && count > 1 ? editor_number_last [ static_cast < size_t > ( ( at + editor_tab_move + count ) % count ) ] : 0;
			editor_tab_move = 0;
			submitted = true;

		}

		if ( submitted ) {

			double typed = 0.0;

			editor_typing = 0;

			if ( base::evaluate ( editor_type_field.text, typed ) && typed != value ) {

				value = typed;

				return true;

			}

			return false;

		}

		if ( !focused ( editor_type_field ) && clock - editor_type_start > 0.25 )
			editor_typing = 0;

		return false;

	}

	widget& item = state ( id );
	bool changed = false;

	interact ( id, area, item );

	if ( item.hover > 0.5f || active_id ( ) == id )
		cursor ( plugin::pointer::HAND );

	if ( item.hover > 0.5f ) {

		tip ( id, L"Drag or press Up and Down to change, Shift for fine and Ctrl for coarse steps, double-click to type a value or a sum like 2*60", area );

		if ( editor_number_hover == id && editor_number_nudge != 0.0 ) {

			value += editor_number_nudge * step;
			changed = true;

		}

		editor_number_hover = id;
		editor_number_nudge = 0.0;

	} else if ( editor_number_hover == id )
		editor_number_hover = 0;

	if ( active_id ( ) == id && mouse_down ) {

		if ( press_event && editor_click_id == id && clock - editor_click_time < 0.35 ) {

			editor_begin_typing ( id, value );

			return false;

		}

		if ( press_event ) {

			editor_click_id = id;
			editor_click_time = clock;
			editor_grab = mouse;
			editor_drag_start = value;

		} else {

			double scale = key_shift ? 0.1 : ( key_control ? 10.0 : 1.0 );
			double next = editor_drag_start + static_cast < double > ( mouse.x - editor_grab.x ) * step * scale;

			if ( next != value ) {

				value = next;
				changed = true;

			}

		}

	}

	c.fill ( area, metric::radius, ink ( active_id ( ) == id ? tone::SELECT : tone::SUNKEN ) );

	base::writer text;

	if ( value == static_cast < double > ( static_cast < int64_t > ( value ) ) && math::abs ( static_cast < float > ( value ) ) < 1e9f )
		text.number ( static_cast < int64_t > ( value ) );
	else
		text.fixed ( value, 3 );

	float pad = area.w < 44.0f ? 3.0f : 6.0f;

	c.text ( text.text ( ), render::font::MONO, math::vec2 ( area.x + pad, area.center ( ).y ), ink ( tone::INK ), render::align::LEFT, area.w - pad * 2.0f );

	return changed;

}

void particles::editor::draw_particle_editor ( math::rect area ) {

	plugin::painter& c = paint ( );
	math::rect header ( area.x, area.y, area.w, metric::header );

	c.fill ( area, 0.0f, ink ( tone::BASE ) );
	c.fill ( header, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( header.x, header.bottom ( ) - 1.0f, header.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::STAR, math::vec2 ( area.x + 19.0f, header.center ( ).y ), 12.0f, ink ( tone::INK_SOFT ) );

	float title_w = c.text ( L"Particle Editor", render::font::SMALL_STRONG, math::vec2 ( area.x + 32.0f, header.center ( ).y ), ink ( tone::INK_SOFT ) );
	base::writer summary;

	if ( editor_open ) {

		summary.add ( editor_effect.name.get ( ) ).add ( assets::effect_dirty ( editor_effect ) ? L" \x2022" : L"" ).add ( L", " ).number ( editor_effect.systems.count ( ) ).add ( editor_effect.systems.count ( ) == 1 ? L" system" : L" systems" );

		if ( archive_count ( ) == 0 )
			summary.add ( L", open a game archive in the VPK Browser to load children and textures" );

	}

	float right = header.right ( ) - 14.0f;

	if ( !binary_loaded ( ) && editor_alone ) {

		if ( icon_button ( make_id ( "editor_close_tool" ), math::vec2 ( header.right ( ) - 18.0f, header.center ( ).y ), 22.0f, icons::CANCEL, 9.0f, L"Close Particle Editor" ) )
			editor_alone = false;

		right -= 26.0f;

	}

	c.text ( summary.text ( ), render::font::SMALL, math::vec2 ( area.x + 32.0f + title_w + 14.0f, header.center ( ).y ), ink ( tone::INK_FAINT ), render::align::LEFT, right - area.x - title_w - 60.0f );

	if ( !editor_open )
		editor_new_effect ( );

	if ( editor_built != editor_effect.revision )
		editor_rebuild ( false );

	math::rect bar ( area.x, header.bottom ( ), area.w, metric::field + 8.0f );

	draw_editor_toolbar ( bar );

	math::rect body ( area.x, bar.bottom ( ), area.w, area.bottom ( ) - bar.bottom ( ) );

	editor_layout_setup ( );
	layout::show ( editor_dock, editor_panes [ pane_timeline ], editor_timeline && !editor_start_open );
	layout::show ( editor_dock, editor_panes [ pane_import ], editor_import_open && !editor_start_open );
	layout::arrange ( editor_dock, body );
	layout::handles ( editor_dock, *this );

	math::rect tree = layout::area ( editor_dock, editor_panes [ pane_tree ] );
	math::rect inspector = layout::area ( editor_dock, editor_panes [ pane_inspector ] );
	math::rect preview = editor_dock.center;

	if ( editor_save_open ) {

		float height = base::min ( editor_save_height, inspector.h * 0.6f );
		math::rect saving ( inspector.x, inspector.bottom ( ) - height, inspector.w, height );

		inspector.h -= height;
		draw_editor_save ( saving );

	}

	if ( editor_history ) {

		math::rect history ( inspector.x, inspector.bottom ( ) - editor_history_height, inspector.w, editor_history_height );

		inspector.h -= editor_history_height;
		draw_editor_history ( history );

	}

	if ( editor_checks_open ) {

		float height = base::min ( editor_save_height, inspector.h * 0.55f );
		math::rect checks ( inspector.x, inspector.bottom ( ) - height, inspector.w, height );

		inspector.h -= height;
		draw_editor_checks ( checks );

	}

	if ( editor_tree_mode ) {

		float library_h = base::max ( tree.h * 0.5f, base::min ( tree.h - 140.0f, 320.0f ) );

		tree.h -= library_h;
		draw_editor_library ( math::rect ( tree.x, tree.bottom ( ), tree.w, library_h ) );

	}

	editor_tree_area = tree;
	draw_editor_tree ( tree );
	draw_editor_inspector ( inspector );

	if ( editor_start_open ) {

		editor_apply_visibility ( );
		editor_autosave_tick ( );
		draw_editor_start ( preview );
		editor_finish_drag ( );
		layout::overlay ( editor_dock, *this );
		editor_layout_save ( );

		return;

	}

	if ( editor_timeline )
		draw_editor_timeline ( layout::area ( editor_dock, editor_panes [ pane_timeline ] ) );

	if ( editor_import_open )
		draw_editor_import ( layout::area ( editor_dock, editor_panes [ pane_import ] ) );

	editor_timeline_tick ( );
	editor_apply_visibility ( );
	editor_autosave_tick ( );
	draw_editor_preview ( preview );
	editor_finish_drag ( );
	layout::overlay ( editor_dock, *this );
	editor_layout_save ( );

}

void particles::editor::draw_editor_toolbar ( math::rect bar ) {

	plugin::painter& c = paint ( );
	float cy = bar.center ( ).y;
	float x = bar.x + 10.0f + editor_tool_button * 0.5f;
	bool picked_particle = archive_pick ( ) >= 0 && archive_pick ( ) < archive_count ( ) && assets::ends_with_folded ( archive_path ( archive_pick ( ) ), L".vpcf_c" );

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( editor_start_open )
		c.fill ( math::rect ( x - editor_tool_button * 0.5f, cy - editor_tool_button * 0.5f, editor_tool_button, editor_tool_button ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "editor_new" ), math::vec2 ( x, cy ), editor_tool_button, icons::ADD, 11.0f, L"New effect from a template (Ctrl+N)" ) )
		editor_start_open = !editor_start_open;

	x += editor_tool_button;

	if ( icon_button ( make_id ( "editor_open_file" ), math::vec2 ( x, cy ), editor_tool_button, icons::FOLDER_OPEN, 11.0f, L"Open a .vpcf or .vpcf_c file" ) )
		ask ( plugin::request::OPEN_FILE, L"Particle systems\x0001*.vpcf;*.vpcf_c\x0001All files\x0001*.*" );

	x += editor_tool_button;

	if ( editor_import_open )
		c.fill ( math::rect ( x - editor_tool_button * 0.5f, cy - editor_tool_button * 0.5f, editor_tool_button, editor_tool_button ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "editor_open" ), math::vec2 ( x, cy ), editor_tool_button, icons::IMPORT, 11.0f, editor_import_open ? L"Hide the game particle browser" : L"Browse game particles: open, link, fork or merge them" ) ) {

		editor_import_open = !editor_import_open;

		if ( editor_import_open && picked_particle )
			editor_import_pick = archive_pick ( );

	}

	x += editor_tool_button;

	if ( editor_save_open )
		c.fill ( math::rect ( x - editor_tool_button * 0.5f, cy - editor_tool_button * 0.5f, editor_tool_button, editor_tool_button ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "editor_save" ), math::vec2 ( x, cy ), editor_tool_button, icons::EXPORT, 11.0f, L"Save as .vpcf and .vpcf_c, or as a VPK" ) )
		editor_save_open = !editor_save_open;

	x += editor_tool_button;

	if ( editor_tree_mode )
		c.fill ( math::rect ( x - editor_tool_button * 0.5f, cy - editor_tool_button * 0.5f, editor_tool_button, editor_tool_button ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "editor_library" ), math::vec2 ( x, cy ), editor_tool_button, icons::LIBRARY, 11.0f, editor_tree_mode ? L"Hide the module library" : L"Module library: add emitters, initializers, operators and renderers" ) )
		editor_tree_mode = editor_tree_mode ? 0 : 1;

	x += editor_tool_button + 8.0f;

	if ( icon_button ( make_id ( "editor_undo" ), math::vec2 ( x, cy ), editor_tool_button, icons::UNDO, 11.0f, L"Undo (Ctrl+Z)" ) )
		editor_go ( editor_effect.at - 1 );

	x += editor_tool_button;

	if ( icon_button ( make_id ( "editor_redo" ), math::vec2 ( x, cy ), editor_tool_button, icons::REDO, 11.0f, L"Redo (Ctrl+Y)" ) )
		editor_go ( editor_effect.at + 1 );

	x += editor_tool_button;

	if ( editor_history )
		c.fill ( math::rect ( x - editor_tool_button * 0.5f, cy - editor_tool_button * 0.5f, editor_tool_button, editor_tool_button ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "editor_history" ), math::vec2 ( x, cy ), editor_tool_button, icons::HISTORY, 11.0f, editor_history ? L"Hide edit history" : L"Show edit history" ) )
		editor_history = !editor_history;

	x += editor_tool_button;

	if ( editor_checks_open )
		c.fill ( math::rect ( x - editor_tool_button * 0.5f, cy - editor_tool_button * 0.5f, editor_tool_button, editor_tool_button ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "editor_checks" ), math::vec2 ( x, cy ), editor_tool_button, icons::WARNING, 11.0f, editor_checks_open ? L"Hide checks and shortcuts" : L"Checks: every warning in the effect, and the keyboard shortcuts" ) )
		editor_checks_open = !editor_checks_open;

	x += editor_tool_button;

	if ( !editor_ab.empty ( ) )
		c.fill ( math::rect ( x - editor_tool_button * 0.5f, cy - editor_tool_button * 0.5f, editor_tool_button, editor_tool_button ), metric::radius, ink ( editor_ab_showing ? tone::ACCENT : tone::SELECT ).fade ( editor_ab_showing ? 0.35f : 1.0f ) );

	if ( icon_button ( make_id ( "editor_ab" ), math::vec2 ( x, cy ), editor_tool_button, icons::SWITCH, 11.0f, editor_ab.empty ( ) ? L"A/B compare: store the effect as it is now as A" : ( editor_ab_showing ? L"Showing A. Click to show your current edits (B); Shift+click forgets A" : L"Showing B, your current edits. Click to show A; Shift+click forgets A" ) ) )
		editor_ab_toggle ( );

	x += editor_tool_button + 8.0f;

	if ( icon_button ( make_id ( "editor_play" ), math::vec2 ( x, cy ), editor_tool_button, editor_player.playing ? icons::PAUSE : icons::PLAY, 11.0f, editor_player.playing ? L"Pause" : L"Play" ) ) {

		editor_player.playing = !editor_player.playing;
		editor_player.clock = 0.0;

	}

	x += editor_tool_button;

	if ( icon_button ( make_id ( "editor_restart" ), math::vec2 ( x, cy ), editor_tool_button, icons::BACK, 11.0f, L"Restart" ) )
		editor_stage.restart ( editor_scene, editor_player );

	x += editor_tool_button;

	if ( icon_button ( make_id ( "editor_slower" ), math::vec2 ( x, cy ), editor_tool_button, icons::REMOVE, 10.0f, L"Slower" ) )
		editor_player.speed = base::max ( editor_player.speed / stage::particle_speed_rate, editor_speed_min );

	x += editor_tool_button * 0.5f + 4.0f;
	x += c.text ( base::writer ( ).fixed ( editor_player.speed, 2 ).add ( L"\x00D7" ).text ( ), render::font::SMALL, math::vec2 ( x, cy ), ink ( tone::INK_SOFT ) ) + 4.0f + editor_tool_button * 0.5f;

	if ( icon_button ( make_id ( "editor_faster" ), math::vec2 ( x, cy ), editor_tool_button, icons::ADD, 10.0f, L"Faster" ) )
		editor_player.speed = base::min ( editor_player.speed * stage::particle_speed_rate, editor_speed_max );

	x += editor_tool_button * 0.5f + 12.0f;

	float right = bar.right ( ) - 6.0f - editor_tool_button * 0.5f;

	if ( editor_timeline )
		c.fill ( math::rect ( right - editor_tool_button * 0.5f - editor_tool_button * 2.0f, cy - editor_tool_button * 0.5f, editor_tool_button, editor_tool_button ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "editor_timeline_toggle" ), math::vec2 ( right - editor_tool_button * 2.0f, cy ), editor_tool_button, icons::STOPWATCH, 11.0f, editor_timeline ? L"Hide the timeline" : L"Show the timeline" ) )
		editor_timeline = !editor_timeline;

	if ( icon_button ( make_id ( "editor_frame" ), math::vec2 ( right, cy ), editor_tool_button, icons::REFRESH, 11.0f, L"Frame the effect" ) )
		editor_frame_camera ( );

	right -= editor_tool_button;

	if ( editor_backdrop )
		c.fill ( math::rect ( right - editor_tool_button * 0.5f, cy - editor_tool_button * 0.5f, editor_tool_button, editor_tool_button ), metric::radius, ink ( tone::SELECT ) );

	const wchar_t* backdrop_tips [ 4 ] = { L"Backdrop: theme. Click for dark, for additive effects", L"Backdrop: dark. Click for mid grey", L"Backdrop: mid grey. Click for light", L"Backdrop: light. Click to follow the theme again" };

	if ( icon_button ( make_id ( "editor_backdrop" ), math::vec2 ( right, cy ), editor_tool_button, editor_backdrop == 3 ? icons::SUN : icons::MOON, 11.0f, backdrop_tips [ editor_backdrop ] ) )
		editor_backdrop = ( editor_backdrop + 1 ) % 4;

	base::writer status;

	status.fixed ( editor_scene.time, 2 ).add ( L" s, " ).number ( assets::live_particles ( editor_scene ) ).add ( L" particles" );
	c.text ( status.text ( ), render::font::SMALL, math::vec2 ( x, cy ), ink ( tone::INK_FAINT ), render::align::LEFT, right - x - editor_tool_button );

}

void particles::editor::draw_editor_preview ( math::rect view ) {

	plugin::painter& c = paint ( );
	uint64_t orbit_id = make_id ( "editor_orbit" );
	widget& orbit = state ( orbit_id );

	interact ( orbit_id, view, orbit );
	scroll_region ( orbit_id, view );
	editor_control_tick ( );

	float right [ 3 ] = { -math::cos ( editor_camera.yaw ), 0.0f, math::sin ( editor_camera.yaw ) };
	float look [ 3 ] = { };

	render::orbit_direction ( editor_camera, look );

	float up [ 3 ] = { -look [ 1 ] * right [ 2 ] + look [ 2 ] * right [ 1 ], -look [ 2 ] * right [ 0 ] + look [ 0 ] * right [ 2 ], -look [ 0 ] * right [ 1 ] + look [ 1 ] * right [ 0 ] };
	float half_cosine = math::cos ( editor_camera.field * 0.5f );
	float pixel = view.h > 1.0f && half_cosine > 0.0f ? editor_camera.distance * 2.0f * math::sin ( editor_camera.field * 0.5f ) / half_cosine / view.h : 1.0f;

	editor_preview_area = view;

	if ( up [ 1 ] < 0.0f )
		for ( int32_t i = 0; i < 3; i++ )
			up [ i ] = -up [ i ];

	if ( active_id ( ) == orbit_id && mouse_down ) {

		if ( press_event ) {

			editor_view_pressed = true;
			editor_view_moved = false;
			editor_view_press = mouse;
			editor_control_drag = -1;
			editor_gizmo_drag = false;

			math::vec2 gizmo;
			math::vec2 gizmo_anchor;

			if ( editor_gizmo_point ( view, gizmo, gizmo_anchor ) && math::abs ( gizmo.x - mouse.x ) < editor_control_hit && math::abs ( gizmo.y - mouse.y ) < editor_control_hit )
				editor_gizmo_drag = true;

			uint64_t used = editor_gizmo_drag ? 0 : editor_controls_used ( );

			for ( int32_t cp = 0; cp < assets::particle_control_limit; cp++ ) {

				float point [ 3 ] = { };
				math::vec2 screen;

				source_to_render ( editor_scene.control [ cp ], point );

				if ( ( used & ( 1ull << cp ) ) && editor_project ( point, view, screen ) && math::abs ( screen.x - mouse.x ) < editor_control_hit && math::abs ( screen.y - mouse.y ) < editor_control_hit ) {

					editor_control_drag = cp;
					editor_control_pick = cp;

				}

			}

		} else {

			float dx = mouse.x - editor_orbit_grab.x;
			float dy = mouse.y - editor_orbit_grab.y;

			if ( math::abs ( mouse.x - editor_view_press.x ) + math::abs ( mouse.y - editor_view_press.y ) > editor_click_slop )
				editor_view_moved = true;

			if ( editor_gizmo_drag ) {

				float shift [ 3 ] = { };
				float moved [ 3 ] = { };

				for ( int32_t i = 0; i < 3; i++ )
					shift [ i ] = ( right [ i ] * dx - up [ i ] * dy ) * pixel;

				render_to_source ( shift, moved );

				if ( dx != 0.0f || dy != 0.0f )
					editor_gizmo_move ( moved );

			} else if ( editor_control_drag >= 0 ) {

				float shift [ 3 ] = { };
				float moved [ 3 ] = { };

				for ( int32_t i = 0; i < 3; i++ )
					shift [ i ] = ( right [ i ] * dx - up [ i ] * dy ) * pixel;

				render_to_source ( shift, moved );

				for ( int32_t i = 0; i < 3; i++ )
					editor_control_base [ editor_control_drag ] [ i ] += moved [ i ];

				editor_control_tick ( );

			} else if ( key_shift ) {

				for ( int32_t i = 0; i < 3; i++ )
					editor_camera.center [ i ] += ( -right [ i ] * dx + up [ i ] * dy ) * pixel;

			} else {

				editor_camera.yaw += dx * editor_drag_speed;
				editor_camera.pitch = base::clamp ( editor_camera.pitch + dy * editor_drag_speed, -1.5f, 1.5f );

			}

		}

		editor_orbit_grab = mouse;

	} else if ( editor_view_pressed && !mouse_down ) {

		editor_view_pressed = false;

		double sampled [ 3 ] = { };

		if ( !editor_view_moved && editor_eyedrop && editor_sample_color ( view, editor_view_press, editor_pick_radius * 2.0f, sampled ) )
			editor_eyedrop_apply ( sampled );
		else if ( !editor_view_moved && editor_control_drag < 0 && !editor_gizmo_drag )
			editor_pick_particle ( view, editor_view_press, editor_pick_radius );

		editor_control_drag = -1;
		editor_gizmo_drag = false;

	}

	if ( orbit.hover > 0.01f && !owner->editing ( ) && keys_held ) {

		float forward = ( keys_held [ 'W' ] ? 1.0f : 0.0f ) - ( keys_held [ 'S' ] ? 1.0f : 0.0f );
		float across = ( keys_held [ 'D' ] ? 1.0f : 0.0f ) - ( keys_held [ 'A' ] ? 1.0f : 0.0f );
		float rise = ( keys_held [ 'E' ] ? 1.0f : 0.0f ) - ( keys_held [ 'Q' ] ? 1.0f : 0.0f );

		if ( forward != 0.0f || across != 0.0f || rise != 0.0f ) {

			double step = editor_fly_clock > 0.0 ? base::min ( clock - editor_fly_clock, 0.1 ) : 0.0;
			float speed = editor_camera.distance * editor_fly_rate * static_cast < float > ( step ) * ( key_shift ? 3.0f : 1.0f );

			render::orbit_fly ( editor_camera, forward * speed, across * speed, rise * speed );
			editor_fly_clock = clock;
			redraw ( 2 );

		} else
			editor_fly_clock = 0.0;

	}

	float wheel = take_wheel ( orbit_id );

	if ( wheel != 0.0f )
		editor_camera.distance = base::clamp ( editor_camera.distance * math::exp ( -wheel * editor_zoom_step ), 2.0f, 100000.0f );

	if ( view.w < 8.0f || view.h < 8.0f )
		return;

	float aspect = editor_exporting ? static_cast < float > ( export_width ) / static_cast < float > ( export_height ) : view.w / view.h;
	float near_plane = base::max ( editor_camera.distance * 0.01f, 0.05f );
	float far_plane = editor_camera.distance * 40.0f + 1000.0f;

	render::orbit_matrix ( editor_camera, aspect, near_plane, far_plane, preview_frame.matrix, preview_frame.eye );
	preview_frame.light [ 0 ] = 0.4f;
	preview_frame.light [ 1 ] = 1.0f;
	preview_frame.light [ 2 ] = 0.3f;
	preview_frame.width = base::min ( static_cast < int32_t > ( view.w * dpi * 2.0f ), 4096 );
	preview_frame.height = base::min ( static_cast < int32_t > ( view.h * dpi * 2.0f ), 4096 );

	if ( editor_exporting ) {

		preview_frame.width = export_width;
		preview_frame.height = export_height;

	}
	scene_wanted = true;
	editor_scene_wanted = true;

	if ( gpu )
		gpu->scene_mode ( plugin::scene_view::LIT );

	editor_build_overlay ( );
	c.scene ( view, 0.0f, 1.0f );
	draw_editor_viewport ( view );

	if ( orbit.hover > 0.01f ) {

		c.push_alpha ( orbit.hover );
		c.text ( L"Drag to turn, Shift+drag to pan, scroll to zoom, WASD to fly, click a particle to inspect it", render::font::SMALL, math::vec2 ( view.x + 12.0f, view.y + 15.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, view.w - 280.0f );
		c.pop ( );

	}

}