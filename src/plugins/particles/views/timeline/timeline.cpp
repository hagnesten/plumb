#include "plugins/particles/views/timeline/timeline.h"
#include "plugins/particles/views/editor/editor.h"
#include "plugins/particles/views/tree/tree.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

void particles::editor::editor_set_stop ( float seconds ) {

	float now = editor_scene.time;

	editor_stop_time = seconds;
	editor_seek ( now );

}

bool particles::editor::editor_set_child_delay ( int32_t instance, float seconds ) {

	if ( instance < 0 || instance >= editor_scene.instances.count ( ) )
		return false;

	const assets::particle_instance& made = editor_scene.instances [ static_cast < size_t > ( instance ) ];

	if ( made.parent < 0 || made.child < 0 || made.parent >= editor_scene.instances.count ( ) )
		return false;

	int32_t owner = editor_scene.instances [ static_cast < size_t > ( made.parent ) ].entry;

	if ( owner < 0 || owner >= editor_effect.systems.count ( ) || editor_effect.systems [ static_cast < size_t > ( owner ) ].linked )
		return false;

	assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( owner ) ].tree;
	int32_t list = assets::tree_child ( tree, tree.root, L"m_Children" );

	if ( list < 0 || made.child >= tree.items [ static_cast < size_t > ( list ) ].children.count ( ) )
		return false;

	int32_t entry = tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( made.child ) ];
	int32_t value = assets::tree_child ( tree, entry, L"m_flDelay" );
	double rounded = static_cast < double > ( static_cast < int32_t > ( base::max ( seconds, 0.0f ) * 100.0f + 0.5f ) ) / 100.0;

	double gap = assets::tree_number ( tree, entry, L"m_flDelay", 0.0 ) - rounded;

	if ( value >= 0 && gap < 1e-6 && gap > -1e-6 )
		return false;

	if ( value < 0 )
		value = assets::tree_add ( tree, entry, -1, assets::kv3_kind::REAL, L"m_flDelay" );

	assets::tree_set_number ( tree, value, rounded );
	editor_changed ( L"Set child delay", make_id ( "editor_child_delay", made.child ) ^ static_cast < uint64_t > ( owner ) );

	return true;

}

void particles::editor::editor_seek ( float seconds ) {

	float target = base::clamp ( seconds, 0.0f, editor_seek_limit );

	editor_control_tick ( );
	editor_stage.restart ( editor_scene, editor_player );
	editor_stage.ghosts.clear ( );
	editor_ghost_next = editor_ghost_spacing;

	while ( editor_scene.time + assets::particle_step * 0.5f < target ) {

		assets::step_particle_scene ( editor_scene, assets::particle_step );
		editor_lane_record ( );

	}

	editor_player.clock = clock;
	editor_player.carry = 0.0f;
	redraw ( 2 );

}

void particles::editor::editor_step_frame ( int32_t direction ) {

	editor_player.playing = false;

	if ( direction < 0 )
		editor_seek ( editor_scene.time - assets::particle_step );
	else {

		assets::step_particle_scene ( editor_scene, assets::particle_step );
		redraw ( 2 );

	}

}

float particles::editor::editor_timeline_end ( ) const {

	float end = 2.0f;

	for ( const assets::particle_instance& instance : editor_scene.instances ) {

		if ( instance.entry < 0 || instance.entry >= editor_scene.entries.count ( ) || instance.delay >= assets::particle_never * 0.5f )
			continue;

		const assets::particle_system& system = editor_scene.entries [ static_cast < size_t > ( instance.entry ) ].system;
		float last = instance.delay + system.lifespan;

		for ( const assets::particle_op& emitter : system.emitters ) {

			uint32_t random = 1;
			float duration = emitter.kind == assets::particle_kind::EMIT_CONTINUOUS ? assets::evaluate_particle_float ( emitter.inputs [ 1 ], assets::particle ( ), 0.0f, random, 0 ) : 0.0f;

			last = base::max ( last, instance.delay + emitter.start + duration + system.lifespan );

		}

		end = base::max ( end, last );

	}

	if ( editor_loop_out > 0.0f )
		end = base::max ( end, editor_loop_out );

	return base::min ( end + 0.25f, editor_seek_limit );

}

void particles::editor::editor_timeline_tick ( ) {

	editor_lane_record ( );

	if ( editor_loop_in >= 0.0f && editor_loop_out > editor_loop_in && editor_player.playing && editor_scrub == 0 && editor_scene.time >= editor_loop_out )
		editor_seek ( editor_loop_in );

	editor_onion_tick ( );

}

void particles::editor::editor_lane_record ( ) {

	if ( editor_lane_revision != editor_effect.revision || editor_lane_counts.count ( ) != editor_scene.instances.count ( ) ) {

		editor_lane_counts.clear ( );
		editor_lane_counts.resize ( static_cast < size_t > ( editor_scene.instances.count ( ) ) );
		editor_lane_revision = editor_effect.revision;

	}

	int32_t bin = static_cast < int32_t > ( editor_scene.time / editor_count_bin );

	for ( int32_t i = 0; bin >= 0 && bin < editor_count_bins && i < editor_scene.instances.count ( ); i++ ) {

		base::list < uint16_t >& counts = editor_lane_counts [ static_cast < size_t > ( i ) ];
		int32_t live = editor_scene.instances [ static_cast < size_t > ( i ) ].particles.count ( );

		if ( counts.count ( ) <= bin )
			counts.resize ( static_cast < size_t > ( bin + 1 ) );

		counts [ static_cast < size_t > ( bin ) ] = static_cast < uint16_t > ( base::max ( static_cast < int32_t > ( counts [ static_cast < size_t > ( bin ) ] ), base::min ( live, 65535 ) ) );

	}

}

void particles::editor::editor_onion_tick ( ) {

	if ( !editor_onion ) {

		editor_stage.ghosts.clear ( );

		return;

	}

	if ( editor_scene.time + 1e-4f < editor_ghost_next - editor_ghost_spacing * 2.0f )
		editor_ghost_next = editor_scene.time;

	if ( editor_scene.time >= editor_ghost_next ) {

		editor_stage.ghosts.insert ( 0, editor_scene.instances );

		while ( editor_stage.ghosts.count ( ) > stage::particle_ghost_limit )
			editor_stage.ghosts.pop ( );

		editor_ghost_next = editor_scene.time + editor_ghost_spacing;

	}

}

void particles::editor::draw_editor_timeline ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float bar_h = metric::field + 6.0f;
	float cy = area.y + bar_h * 0.5f;
	float x = area.x + 10.0f + editor_tool_button * 0.5f;
	float end = editor_timeline_end ( );

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( icon_button ( make_id ( "timeline_back" ), math::vec2 ( x, cy ), editor_tool_button, icons::CHEVRON_LEFT, 10.0f, L"Previous frame" ) )
		editor_step_frame ( -1 );

	x += editor_tool_button;

	if ( icon_button ( make_id ( "timeline_play" ), math::vec2 ( x, cy ), editor_tool_button, editor_player.playing ? icons::PAUSE : icons::PLAY, 11.0f, editor_player.playing ? L"Pause" : L"Play" ) ) {

		editor_player.playing = !editor_player.playing;
		editor_player.clock = clock;

	}

	x += editor_tool_button;

	if ( icon_button ( make_id ( "timeline_forward" ), math::vec2 ( x, cy ), editor_tool_button, icons::CHEVRON_RIGHT, 10.0f, L"Next frame" ) )
		editor_step_frame ( 1 );

	x += editor_tool_button * 0.5f + 10.0f;
	x += c.text ( base::writer ( ).fixed ( editor_scene.time, 2 ).add ( L" / " ).fixed ( end, 2 ).add ( L" s" ).text ( ), render::font::MONO, math::vec2 ( x, cy ), ink ( tone::INK_SOFT ) ) + 16.0f;

	if ( icon_button ( make_id ( "timeline_slower" ), math::vec2 ( x, cy ), editor_tool_button, icons::REMOVE, 10.0f, L"Slower" ) )
		editor_player.speed = base::max ( editor_player.speed / stage::particle_speed_rate, editor_speed_min );

	x += editor_tool_button * 0.5f + 4.0f;
	x += c.text ( base::writer ( ).fixed ( editor_player.speed, 2 ).add ( L"\x00D7" ).text ( ), render::font::SMALL, math::vec2 ( x, cy ), ink ( tone::INK_SOFT ) ) + 4.0f + editor_tool_button * 0.5f;

	if ( icon_button ( make_id ( "timeline_faster" ), math::vec2 ( x, cy ), editor_tool_button, icons::ADD, 10.0f, L"Faster" ) )
		editor_player.speed = base::min ( editor_player.speed * stage::particle_speed_rate, editor_speed_max );

	x += editor_tool_button + 4.0f;

	if ( editor_stop_time >= 0.0f )
		c.fill ( math::rect ( x - editor_tool_button * 0.5f, cy - editor_tool_button * 0.5f, editor_tool_button, editor_tool_button ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "timeline_stop" ), math::vec2 ( x, cy ), editor_tool_button, icons::FAILURE, 11.0f, editor_stop_time >= 0.0f ? L"Clear the stop: emit forever again" : L"Stop the effect here: emitters end, end-cap children start and end-cap operators run" ) )
		editor_set_stop ( editor_stop_time >= 0.0f ? -1.0f : editor_scene.time );

	float right = area.right ( ) - 6.0f - editor_tool_button * 0.5f;

	if ( editor_onion )
		c.fill ( math::rect ( right - editor_tool_button * 0.5f, cy - editor_tool_button * 0.5f, editor_tool_button, editor_tool_button ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "timeline_onion" ), math::vec2 ( right, cy ), editor_tool_button, icons::LAYERS, 11.0f, editor_onion ? L"Hide earlier frames" : L"Onion skin: show earlier frames faded" ) ) {

		editor_onion = !editor_onion;
		editor_stage.ghosts.clear ( );
		editor_ghost_next = editor_scene.time;

	}

	right -= editor_tool_button;

	bool looping = editor_loop_out > editor_loop_in && editor_loop_in >= 0.0f;

	if ( looping && icon_button ( make_id ( "timeline_loop_clear" ), math::vec2 ( right, cy ), editor_tool_button, icons::CANCEL, 9.0f, L"Clear the loop range" ) ) {

		editor_loop_in = -1.0f;
		editor_loop_out = -1.0f;

	}

	if ( looping )
		right -= editor_tool_button;

	base::writer hint;

	hint.add ( looping ? base::writer ( ).add ( L"Loop " ).fixed ( editor_loop_in, 2 ).add ( L"\x2013" ).fixed ( editor_loop_out, 2 ).add ( L" s" ).text ( ) : L"Shift+drag the ruler to set a loop" );

	if ( c.measure ( hint.text ( ), render::font::SMALL ) <= right - editor_tool_button * 0.5f - x - 16.0f )
		c.text ( hint.text ( ), render::font::SMALL, math::vec2 ( right - editor_tool_button * 0.5f, cy ), ink ( tone::INK_FAINT ), render::align::RIGHT );

	float label_w = editor_timeline_label;

	for ( const assets::particle_instance& instance : editor_scene.instances ) {

		if ( instance.entry < 0 || instance.entry >= editor_effect.systems.count ( ) )
			continue;

		base::writer name;

		if ( instance.entry == 0 )
			name.add ( editor_effect.name.get ( ) );
		else
			editor_system_label ( editor_effect.systems [ static_cast < size_t > ( instance.entry ) ].path.get ( ), editor_effect.name.get ( ), name );

		label_w = base::max ( label_w, c.measure ( name.text ( ), render::font::SMALL ) + 22.0f );

	}

	label_w = base::min ( label_w, base::max ( area.w * 0.3f, editor_timeline_label ) );

	math::rect ruler ( area.x + label_w, area.y + bar_h, area.w - label_w - 12.0f, editor_ruler_height );
	math::rect lanes ( area.x, ruler.bottom ( ), area.w, area.bottom ( ) - ruler.bottom ( ) );

	auto x_of = [ & ] ( float seconds ) { return ruler.x + base::clamp ( seconds / end, 0.0f, 1.0f ) * ruler.w; };
	auto time_of = [ & ] ( float px ) { return base::clamp ( ( px - ruler.x ) / base::max ( ruler.w, 1.0f ), 0.0f, 1.0f ) * end; };

	c.fill ( math::rect ( area.x, ruler.y, area.w, ruler.h ), 0.0f, ink ( tone::SUNKEN ) );

	if ( looping )
		c.fill ( math::rect ( x_of ( editor_loop_in ), ruler.y, x_of ( editor_loop_out ) - x_of ( editor_loop_in ), area.bottom ( ) - ruler.y ), 0.0f, ink ( tone::ACCENT ).fade ( 0.1f ) );

	float step = end > 12.0f ? 2.0f : ( end > 6.0f ? 1.0f : 0.5f );

	for ( float t = 0.0f; t <= end + 1e-3f; t += step ) {

		float tx = x_of ( t );

		c.fill ( math::rect ( tx, ruler.bottom ( ) - 6.0f, 1.0f, 6.0f ), 0.0f, ink ( tone::LINE_STRONG ) );
		c.text ( base::writer ( ).fixed ( t, step < 1.0f ? 1 : 0 ).text ( ), render::font::SMALL, math::vec2 ( tx + 3.0f, ruler.y + ruler.h * 0.42f ), ink ( tone::INK_FAINT ) );

	}

	uint64_t ruler_id = make_id ( "timeline_ruler" );
	widget& ruler_state = state ( ruler_id );
	math::rect grab ( ruler.x - 6.0f, ruler.y, ruler.w + 12.0f, area.bottom ( ) - ruler.y );

	auto delay_handle = [ & ] ( float px, float py ) {

		float lane_top = lanes.y + 4.0f - editor_lane_scroll.offset;

		for ( int32_t i = 0; i < editor_scene.instances.count ( ); i++ ) {

			const assets::particle_instance& instance = editor_scene.instances [ static_cast < size_t > ( i ) ];

			if ( instance.entry < 0 || instance.entry >= editor_scene.entries.count ( ) || instance.entry >= editor_effect.systems.count ( ) )
				continue;

			bool open = instance.parent >= 0 && instance.child >= 0 && instance.delay < assets::particle_never * 0.5f && py >= lanes.y;

			if ( open && math::abs ( py - lane_top - editor_lane_height * 0.5f ) < editor_lane_height * 0.5f && math::abs ( px - x_of ( instance.delay ) ) < 5.0f ) {

				int32_t owner = editor_scene.instances [ static_cast < size_t > ( instance.parent ) ].entry;

				if ( owner >= 0 && owner < editor_effect.systems.count ( ) && !editor_effect.systems [ static_cast < size_t > ( owner ) ].linked )
					return i;

			}

			lane_top += editor_lane_height;

		}

		return -1;

	};

	interact ( ruler_id, grab, ruler_state );

	int32_t hovered_delay = active_id ( ) == 0 && over ( lanes ) ? delay_handle ( mouse.x, mouse.y ) : -1;

	if ( hovered_delay >= 0 ) {

		cursor ( plugin::pointer::SIZE_WE );
		tip ( make_id ( "timeline_delay" ), L"Drag to change when this child starts", math::rect ( mouse.x - 5.0f, mouse.y - 5.0f, 10.0f, 10.0f ) );

	}

	if ( active_id ( ) == ruler_id && mouse_down ) {

		float at = time_of ( mouse.x );

		if ( press_event ) {

			float handle_in = looping ? math::abs ( mouse.x - x_of ( editor_loop_in ) ) : 1e9f;
			float handle_out = looping ? math::abs ( mouse.x - x_of ( editor_loop_out ) ) : 1e9f;

			editor_scrub_resume = editor_player.playing;
			editor_player.playing = false;

			int32_t pressed_delay = key_shift ? -1 : delay_handle ( mouse.x, mouse.y );

			if ( pressed_delay >= 0 ) {

				editor_scrub = 5;
				editor_delay_instance = pressed_delay;

			} else if ( key_shift ) {

				editor_scrub = 4;
				editor_range_anchor = at;

			} else if ( handle_in < 5.0f && mouse.y < ruler.bottom ( ) )
				editor_scrub = 2;
			else if ( handle_out < 5.0f && mouse.y < ruler.bottom ( ) )
				editor_scrub = 3;
			else
				editor_scrub = 1;

		}

		if ( editor_scrub == 1 && math::abs ( at - editor_scene.time ) > assets::particle_step * 0.5f )
			editor_seek ( at );
		else if ( editor_scrub == 2 )
			editor_loop_in = base::min ( at, editor_loop_out - assets::particle_step );
		else if ( editor_scrub == 3 )
			editor_loop_out = base::max ( at, editor_loop_in + assets::particle_step );
		else if ( editor_scrub == 4 ) {

			editor_loop_in = base::min ( at, editor_range_anchor );
			editor_loop_out = base::max ( at, editor_range_anchor );

		} else if ( editor_scrub == 5 && editor_delay_instance >= 0 && editor_delay_instance < editor_scene.instances.count ( ) ) {

			int32_t parent = editor_scene.instances [ static_cast < size_t > ( editor_delay_instance ) ].parent;
			float base_delay = parent >= 0 ? editor_scene.instances [ static_cast < size_t > ( parent ) ].delay : 0.0f;

			editor_set_child_delay ( editor_delay_instance, at - base_delay );

		}

		cursor ( editor_scrub == 1 ? plugin::pointer::HAND : plugin::pointer::SIZE_WE );

	} else if ( editor_scrub ) {

		if ( editor_scrub == 4 && editor_loop_out - editor_loop_in < assets::particle_step * 2.0f ) {

			editor_loop_in = -1.0f;
			editor_loop_out = -1.0f;

		}

		editor_player.playing = editor_scrub_resume;
		editor_player.clock = clock;
		editor_scrub = 0;

	}

	if ( looping ) {

		c.fill ( math::rect ( x_of ( editor_loop_in ) - 1.5f, ruler.y, 3.0f, ruler.h ), 1.0f, ink ( tone::ACCENT ) );
		c.fill ( math::rect ( x_of ( editor_loop_out ) - 1.5f, ruler.y, 3.0f, ruler.h ), 1.0f, ink ( tone::ACCENT ) );

	}

	uint64_t lane_scroll_id = make_id ( "timeline_lanes" );

	scroll_region ( lane_scroll_id, lanes );
	editor_lane_scroll.target = base::max ( editor_lane_scroll.target - take_wheel ( lane_scroll_id ) * 30.0f, 0.0f );
	editor_lane_scroll.offset += ( editor_lane_scroll.target - editor_lane_scroll.offset ) * 0.35f;
	c.push_clip ( lanes );

	float y = lanes.y + 4.0f - editor_lane_scroll.offset;

	for ( int32_t i = 0; i < editor_scene.instances.count ( ); i++ ) {

		const assets::particle_instance& instance = editor_scene.instances [ static_cast < size_t > ( i ) ];

		if ( instance.entry < 0 || instance.entry >= editor_scene.entries.count ( ) || instance.entry >= editor_effect.systems.count ( ) )
			continue;

		const assets::particle_system& system = editor_scene.entries [ static_cast < size_t > ( instance.entry ) ].system;
		bool hidden = editor_scene.entries [ static_cast < size_t > ( instance.entry ) ].hidden;
		base::writer label;
		float lane_y = y + editor_lane_height * 0.5f;

		if ( instance.entry == 0 )
			label.add ( editor_effect.name.get ( ) );
		else
			editor_system_label ( editor_effect.systems [ static_cast < size_t > ( instance.entry ) ].path.get ( ), editor_effect.name.get ( ), label );

		bool waiting = instance.delay >= assets::particle_never * 0.5f;

		c.text ( label.text ( ), render::font::SMALL, math::vec2 ( area.x + 10.0f, lane_y ), hidden || waiting ? ink ( tone::INK_FAINT ) : ink ( tone::INK_SOFT ), render::align::LEFT, label_w - 16.0f );
		c.fill ( math::rect ( ruler.x, lane_y, ruler.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

		if ( waiting ) {

			c.text ( L"end cap, starts when the effect is stopped", render::font::SMALL, math::vec2 ( ruler.x + 4.0f, lane_y ), ink ( tone::INK_FAINT ), render::align::LEFT, ruler.w - 8.0f );
			y += editor_lane_height;

			continue;

		}

		if ( i < editor_lane_counts.count ( ) ) {

			const base::list < uint16_t >& counts = editor_lane_counts [ static_cast < size_t > ( i ) ];
			int32_t most = 1;

			for ( uint16_t value : counts )
				most = base::max ( most, static_cast < int32_t > ( value ) );

			for ( int32_t b = 0; b < counts.count ( ); b++ ) {

				float height = static_cast < float > ( counts [ static_cast < size_t > ( b ) ] ) / static_cast < float > ( most ) * ( editor_lane_height - 3.0f );
				float left = x_of ( static_cast < float > ( b ) * editor_count_bin );
				float right_edge = x_of ( static_cast < float > ( b + 1 ) * editor_count_bin );

				if ( height > 0.5f )
					c.fill ( math::rect ( left, y + editor_lane_height - 1.5f - height, base::max ( right_edge - left, 1.0f ), height ), 0.0f, ( hidden ? ink ( tone::INK_FAINT ) : ink ( tone::ACCENT ) ).fade ( 0.22f ) );

			}

		}

		if ( instance.delay > 0.0f )
			c.fill ( math::rect ( x_of ( 0.0f ), lane_y - 0.5f, x_of ( instance.delay ) - x_of ( 0.0f ), 2.0f ), 1.0f, ink ( tone::INK_FAINT ).fade ( 0.5f ) );

		if ( instance.parent >= 0 && instance.child >= 0 ) {

			bool grabbed = editor_scrub == 5 && editor_delay_instance == i;
			render::color handle = grabbed || hovered_delay == i ? ink ( tone::ACCENT ) : ink ( tone::INK_SOFT );
			float hx = x_of ( instance.delay );

			c.fill ( math::rect ( hx - 1.0f, y + 3.0f, 2.0f, editor_lane_height - 6.0f ), 1.0f, handle );

			float parent_delay = editor_scene.instances [ static_cast < size_t > ( instance.parent ) ].delay;

			if ( grabbed || hovered_delay == i || instance.delay - parent_delay > 0.005f )
				c.text ( base::writer ( ).add ( L"+" ).fixed ( instance.delay - parent_delay, 2 ).add ( L" s" ).text ( ), render::font::SMALL, math::vec2 ( hx + 6.0f, y + 7.0f ), grabbed || hovered_delay == i ? ink ( tone::INK ) : ink ( tone::INK_FAINT ) );

		}

		for ( const assets::particle_op& emitter : system.emitters ) {

			float start = instance.delay + emitter.start;
			render::color shade = hidden ? ink ( tone::INK_FAINT ) : ink ( tone::ACCENT );

			if ( emitter.kind == assets::particle_kind::EMIT_INSTANT )
				c.fill ( math::rect ( x_of ( start ) - 2.0f, lane_y - 5.0f, 4.0f, 10.0f ), 1.5f, shade );
			else {

				uint32_t random = 1;
				float duration = emitter.kind == assets::particle_kind::EMIT_CONTINUOUS ? assets::evaluate_particle_float ( emitter.inputs [ 1 ], assets::particle ( ), 0.0f, random, 0 ) : 0.0f;
				float stop = duration > 0.0f ? start + duration : end;

				c.fill ( math::rect ( x_of ( start ), lane_y - 3.0f, base::max ( x_of ( stop ) - x_of ( start ), 2.0f ), 6.0f ), 2.0f, shade.fade ( 0.7f ) );

			}

		}

		if ( instance.particles.count ( ) )
			c.text ( base::writer ( ).number ( instance.particles.count ( ) ).text ( ), render::font::SMALL, math::vec2 ( ruler.right ( ), lane_y ), ink ( tone::INK_FAINT ), render::align::RIGHT );

		y += editor_lane_height;

	}

	c.pop_clip ( );

	float content = y + editor_lane_scroll.offset - lanes.y + 4.0f;

	editor_lane_scroll.target = base::min ( editor_lane_scroll.target, base::max ( content - lanes.h, 0.0f ) );

	if ( editor_stop_time >= 0.0f ) {

		float stop_x = x_of ( editor_stop_time );

		c.fill ( math::rect ( stop_x - 0.5f, ruler.y, 1.5f, area.bottom ( ) - ruler.y ), 0.0f, render::color ( 0.85f, 0.32f, 0.3f ) );
		c.fill ( math::rect ( stop_x - 4.0f, ruler.bottom ( ) - 5.0f, 8.0f, 5.0f ), 1.0f, render::color ( 0.85f, 0.32f, 0.3f ) );

	}

	float head = x_of ( editor_scene.time );

	c.fill ( math::rect ( head - 0.5f, ruler.y, 1.5f, area.bottom ( ) - ruler.y ), 0.0f, ink ( tone::ACCENT ) );
	c.fill ( math::rect ( head - 4.0f, ruler.y, 8.0f, 5.0f ), 1.0f, ink ( tone::ACCENT ) );

}