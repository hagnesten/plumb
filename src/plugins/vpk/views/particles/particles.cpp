#include "plugins/vpk/views/particles/particles.h"
#include "plugins/vpk/views/browser/browser.h"
#include "plugins/vpk/views/model/model.h"
#include "plugins/vpk/tools/particles/particles.h"
#include "ui/style/icons/icons.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

const wchar_t* const vpk::particle_section_titles [ 4 ] = { L"Emitters", L"Initializers", L"Operators", L"Renderers" };

const wchar_t* const vpk::particle_blend_names [ 3 ] = { L"alpha", L"additive", L"modulate" };

void vpk::browser::draw_particle_view ( math::rect body ) {

	plugin::painter& c = paint ( );
	math::rect bar ( body.x, body.y, body.w, metric::field + 8.0f );
	math::rect view ( body.x, bar.bottom ( ), body.w, body.bottom ( ) - bar.bottom ( ) );
	float cy = bar.center ( ).y;
	float x = bar.x + 10.0f + assets_tool_button * 0.5f;

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( icon_button ( make_id ( "particle_play" ), math::vec2 ( x, cy ), assets_tool_button, assets_player.playing ? icons::PAUSE : icons::PLAY, 11.0f, assets_player.playing ? L"Pause" : L"Play" ) ) {

		assets_player.playing = !assets_player.playing;
		assets_player.clock = 0.0;

	}

	x += assets_tool_button;

	if ( icon_button ( make_id ( "particle_restart" ), math::vec2 ( x, cy ), assets_tool_button, icons::BACK, 11.0f, L"Restart" ) )
		assets_stage.restart ( assets_particles, assets_player );

	x += assets_tool_button;

	if ( icon_button ( make_id ( "particle_slower" ), math::vec2 ( x, cy ), assets_tool_button, icons::REMOVE, 10.0f, L"Slower" ) )
		assets_player.speed = base::max ( assets_player.speed / stage::particle_speed_rate, 0.05f );

	x += assets_tool_button * 0.5f + 4.0f;
	x += c.text ( base::writer ( ).fixed ( assets_player.speed, 2 ).add ( L"\x00D7" ).text ( ), render::font::SMALL, math::vec2 ( x, cy ), ink ( tone::INK_SOFT ) ) + 4.0f + assets_tool_button * 0.5f;

	if ( icon_button ( make_id ( "particle_faster" ), math::vec2 ( x, cy ), assets_tool_button, icons::ADD, 10.0f, L"Faster" ) )
		assets_player.speed = base::min ( assets_player.speed * stage::particle_speed_rate, 8.0f );

	x += assets_tool_button * 0.5f + 12.0f;

	float right = bar.right ( ) - 6.0f - assets_tool_button * 0.5f;

	if ( icon_button ( make_id ( "particle_fullscreen" ), math::vec2 ( right, cy ), assets_tool_button, assets_fullscreen ? icons::BACK_TO_WINDOW : icons::FULL_SCREEN, 12.0f, assets_fullscreen ? L"Exit fullscreen (Esc)" : L"Fullscreen" ) ) {

		assets_fullscreen = !assets_fullscreen;
		ask ( assets_fullscreen ? plugin::request::FULLSCREEN : plugin::request::WINDOWED );

	}

	right -= assets_tool_button;

	if ( assets_particle_panel )
		c.fill ( math::rect ( right - assets_tool_button * 0.5f, cy - assets_tool_button * 0.5f, assets_tool_button, assets_tool_button ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "particle_panel" ), math::vec2 ( right, cy ), assets_tool_button, icons::LAYERS, 12.0f, assets_particle_panel ? L"Hide the system's modules" : L"Show the system's modules" ) )
		assets_particle_panel = !assets_particle_panel;

	services::particle_editing* editing = static_cast < services::particle_editing* > ( owner->service ( services::particle_editor_name ) );

	if ( editing ) {

		right -= assets_tool_button;

		if ( icon_button ( make_id ( "particle_edit" ), math::vec2 ( right, cy ), assets_tool_button, icons::PENCIL, 12.0f, L"Edit in the Particle Editor" ) )
			editing->open_entry ( assets_pick );

	}

	base::writer status;

	status.fixed ( assets_particles.time, 2 ).add ( L" s, " ).number ( assets::live_particles ( assets_particles ) ).add ( L" particles, " ).number ( assets_particles.instances.count ( ) ).add ( assets_particles.instances.count ( ) == 1 ? L" system" : L" systems" );
	c.text ( status.text ( ), render::font::SMALL, math::vec2 ( x, cy ), ink ( tone::INK_FAINT ), render::align::LEFT, right - x - assets_tool_button );

	if ( assets_particle_panel && view.w > particle_panel_width * 1.6f ) {

		math::rect panel ( view.right ( ) - particle_panel_width, view.y, particle_panel_width, view.h );

		draw_particle_panel ( panel );
		view.w -= particle_panel_width;

	}

	uint64_t orbit_id = make_id ( "particle_orbit" );
	widget& orbit = state ( orbit_id );

	interact ( orbit_id, view, orbit );
	scroll_region ( orbit_id, view );

	if ( active_id ( ) == orbit_id && mouse_down ) {

		if ( !press_event ) {

			assets_camera.yaw += ( mouse.x - assets_grab.x ) * model_drag_speed;
			assets_camera.pitch = base::clamp ( assets_camera.pitch + ( mouse.y - assets_grab.y ) * model_drag_speed, -1.5f, 1.5f );

		}

		assets_grab = mouse;

	}

	float wheel = take_wheel ( orbit_id );

	if ( wheel != 0.0f )
		assets_camera.distance = base::clamp ( assets_camera.distance * math::exp ( -wheel * model_zoom_step ), 2.0f, 100000.0f );

	if ( view.w < 8.0f || view.h < 8.0f )
		return;

	float aspect = view.w / view.h;
	float near_plane = base::max ( assets_camera.distance * 0.01f, 0.05f );
	float far_plane = assets_camera.distance * 40.0f + 1000.0f;

	render::orbit_matrix ( assets_camera, aspect, near_plane, far_plane, scene_matrix, scene_eye );
	scene_light [ 0 ] = 0.4f;
	scene_light [ 1 ] = 1.0f;
	scene_light [ 2 ] = 0.3f;
	scene_width = base::min ( static_cast < int32_t > ( view.w * dpi * 2.0f ), 4096 );
	scene_height = base::min ( static_cast < int32_t > ( view.h * dpi * 2.0f ), 4096 );
	scene_wanted = true;

	if ( gpu )
		gpu->scene_mode ( plugin::scene_view::LIT );

	c.scene ( view, 0.0f, 1.0f );

	if ( orbit.hover > 0.01f ) {

		c.push_alpha ( orbit.hover );
		c.text ( L"Drag to turn, scroll to zoom", render::font::SMALL, math::vec2 ( view.right ( ) - 12.0f, view.bottom ( ) - 14.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT, view.w - 24.0f );
		c.pop ( );

	}

}

void vpk::browser::draw_particle_panel ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + particle_panel_gap;
	float right = area.right ( ) - particle_panel_gap;
	uint64_t scroll_id = make_id ( "particle_panel_scroll" );

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );
	scroll_region ( scroll_id, area );
	assets_particle_scroll.target = base::max ( assets_particle_scroll.target - take_wheel ( scroll_id ) * 40.0f, 0.0f );
	assets_particle_scroll.offset += ( assets_particle_scroll.target - assets_particle_scroll.offset ) * 0.35f;
	c.push_clip ( area );

	float y = area.y + 10.0f - assets_particle_scroll.offset;

	if ( assets_particles.entries.empty ( ) ) {

		c.pop_clip ( );

		return;

	}

	const assets::particle_system& system = assets_particles.entries [ 0 ].system;
	const assets::kv3_document& document = system.document;

	auto heading = [ & ] ( const wchar_t* label, int32_t count ) {

		c.text ( base::writer ( ).add ( label ).add ( L"  " ).number ( count ).text ( ), render::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );
		y += row_h + 2.0f;

	};

	const base::list < assets::particle_op >* lists [ 3 ] = { &system.emitters, &system.initializers, &system.operators };

	for ( int32_t s = 0; s < 3; s++ ) {

		heading ( particle_section_titles [ s ], lists [ s ]->count ( ) );

		for ( const assets::particle_op& op : *lists [ s ] ) {

			const wchar_t* name = assets::kv3_string ( document, op.node, L"_class" );
			bool known = op.kind != assets::particle_kind::UNKNOWN;

			c.text ( name, render::font::SMALL, math::vec2 ( left + 8.0f, y + row_h * 0.5f ), known ? ink ( tone::INK ) : ink ( tone::INK_FAINT ), render::align::LEFT, right - left - ( known ? 8.0f : 96.0f ) );

			if ( !known )
				c.text ( L"not simulated", render::font::SMALL, math::vec2 ( right, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::RIGHT );

			y += row_h;

		}

		y += 10.0f;

	}

	heading ( particle_section_titles [ 3 ], system.renderers.count ( ) );

	for ( int32_t r = 0; r < system.renderers.count ( ); r++ ) {

		const assets::particle_renderer& renderer = system.renderers [ static_cast < size_t > ( r ) ];
		const wchar_t* texture = renderer.texture.get ( );
		const wchar_t* leaf = texture;
		bool loaded = r < assets_particles.entries [ 0 ].slots.count ( ) && assets_particles.entries [ 0 ].slots [ static_cast < size_t > ( r ) ] >= 0;

		for ( const wchar_t* at = texture; at && *at; at++ )
			leaf = *at == L'/' ? at + 1 : leaf;

		c.text ( base::writer ( ).add ( assets::kv3_string ( document, renderer.node, L"_class" ) ).add ( L", " ).add ( particle_blend_names [ static_cast < int32_t > ( renderer.blend ) ] ).text ( ), render::font::SMALL, math::vec2 ( left + 8.0f, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, right - left - 8.0f );
		y += row_h;

		if ( leaf && *leaf ) {

			c.text ( base::writer ( ).add ( leaf ).add ( loaded ? L"" : L"  (part not on disk)" ).text ( ), render::font::SMALL, math::vec2 ( left + 16.0f, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left - 16.0f );
			y += row_h;

		}

	}

	y += 10.0f;
	heading ( L"Children", system.children.count ( ) );

	for ( const assets::particle_child& child : system.children ) {

		const wchar_t* leaf = child.path.get ( );

		for ( const wchar_t* at = child.path.get ( ); at && *at; at++ )
			leaf = *at == L'/' ? at + 1 : leaf;

		base::writer label;

		label.add ( leaf );

		if ( child.delay > 0.0f )
			label.add ( L"  after " ).fixed ( child.delay, 2 ).add ( L" s" );

		if ( child.end_cap )
			label.add ( L"  end cap" );

		c.text ( label.text ( ), render::font::SMALL, math::vec2 ( left + 8.0f, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, right - left - 8.0f );
		y += row_h;

	}

	y += 10.0f;
	c.text ( base::writer ( ).add ( L"Up to " ).number ( system.max_particles ).add ( L" particles" ).text ( ), render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left );
	y += row_h + 10.0f;
	c.pop_clip ( );

	float content = y + assets_particle_scroll.offset - area.y;

	assets_particle_scroll.target = base::min ( assets_particle_scroll.target, base::max ( content - area.h, 0.0f ) );

}