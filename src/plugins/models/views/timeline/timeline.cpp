#include "plugins/models/views/timeline/timeline.h"
#include "plugins/models/tools/animation/animation.h"
#include "assets/nm_motion/nm_motion.h"
#include "base/math/math.h"
#include "base/writer/writer.h"

const float models::speed_steps [ speed_step_count ] = { 0.05f, 0.1f, 0.25f, 0.5f, 1.0f, 1.5f, 2.0f, 4.0f };

float models::next_speed ( float speed, int32_t direction ) {

	int32_t at = 0;

	for ( int32_t k = 0; k < speed_step_count; k++ )
		if ( speed_steps [ k ] <= speed + 0.0001f )
			at = k;

	return speed_steps [ base::clamp ( at + direction, 0, speed_step_count - 1 ) ];

}

void models::editor::draw_model_timeline ( math::rect area ) {

	base::text clip_name;
	int32_t clip_frames = 0;
	float clip_fps = 30.0f;
	bool clip_loops = true;

	if ( !model_current_clip ( clip_name, clip_frames, clip_fps, clip_loops ) )
		return;

	plugin::painter& c = paint ( );
	float middle = area.center ( ).y;
	float x = area.x + 21.0f;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( icon_button ( make_id ( "model_anim_play" ), math::vec2 ( x, middle ), 22.0f, model_anim_playing ? icons::PAUSE : icons::PLAY, 11.0f, model_anim_playing ? L"Pause" : L"Play" ) ) {

		model_anim_playing = !model_anim_playing;
		model_anim_clock = 0.0;

	}

	x += 24.0f;

	if ( icon_button ( make_id ( "model_anim_stop" ), math::vec2 ( x, middle ), 22.0f, icons::STOP, 11.0f, L"Stop and return to the bind pose" ) ) {

		model_pick_animation ( -1 );

		return;

	}

	x += 24.0f;

	int32_t picked_bone = outline_pick >= 0 && outline_pick < model_outline.count ( ) && model_outline [ static_cast < size_t > ( outline_pick ) ].kind == assets::outline_kind::BONE ? static_cast < int32_t > ( model_outline [ static_cast < size_t > ( outline_pick ) ].stat ) : -1;

	if ( model_game_active ) {

		if ( model_curve_bone >= 0 )
			c.fill ( math::rect ( x - 11.0f, middle - 11.0f, 22.0f, 22.0f ), metric::radius, ink ( tone::SELECT ) );

		if ( icon_button ( make_id ( "model_anim_curves" ), math::vec2 ( x, middle ), 22.0f, icons::PULSE, 11.0f, model_curve_bone >= 0 ? L"Hide the curve editor" : L"Curve editor for the picked bone: drag a curve to key it" ) ) {

			model_curve_bone = model_curve_bone >= 0 ? -1 : ( picked_bone >= 0 ? picked_bone : 0 );
			redraw ( 2 );

		}

		if ( model_curve_bone >= 0 && picked_bone >= 0 && picked_bone != model_curve_bone )
			model_curve_bone = picked_bone;

		x += 18.0f;

	}

	float name_w = c.text ( clip_name.get ( ), render::font::SMALL_STRONG, math::vec2 ( x, middle ), ink ( tone::INK ), render::align::LEFT, 180.0f );
	base::writer frame_text;
	base::writer speed_text;

	x += base::min ( name_w, 180.0f ) + 12.0f;
	frame_text.number ( model_anim_frame < 0 ? 0 : model_anim_frame ).add ( L" / " ).number ( clip_frames - 1 );
	c.text ( frame_text.text ( ), render::font::MONO, math::vec2 ( x, middle ), ink ( tone::INK_SOFT ) );
	x += 80.0f;

	float right = area.right ( ) - 10.0f;

	if ( icon_button ( make_id ( "model_anim_faster" ), math::vec2 ( right - 11.0f, middle ), 22.0f, icons::ADD, 10.0f, L"Faster" ) )
		model_anim_speed = next_speed ( model_anim_speed, 1 );

	speed_text.fixed ( model_anim_speed, 2 ).add ( L"x" );
	c.text ( speed_text.text ( ), render::font::MONO, math::vec2 ( right - 52.0f, middle ), ink ( tone::INK_SOFT ), render::align::CENTER );

	if ( icon_button ( make_id ( "model_anim_slower" ), math::vec2 ( right - 93.0f, middle ), 22.0f, icons::REMOVE, 10.0f, L"Slower" ) )
		model_anim_speed = next_speed ( model_anim_speed, -1 );

	math::rect bar ( x, middle - 8.0f, right - 112.0f - x, 16.0f );

	if ( bar.w < 40.0f )
		return;

	uint64_t bar_id = make_id ( "model_anim_bar" );
	plugin::widget& scrub = state ( bar_id );
	float last = static_cast < float > ( base::max ( clip_frames - 1, 1 ) );
	float fraction = static_cast < float > ( base::max ( model_anim_frame, 0 ) ) / last;

	interact ( bar_id, bar, scrub );

	if ( active_id ( ) == bar_id && mouse_down ) {

		float picked = base::clamp ( ( mouse.x - bar.x ) / bar.w, 0.0f, 1.0f );

		model_anim_playing = false;
		model_anim_time = static_cast < double > ( math::floor ( picked * last + 0.5f ) ) / static_cast < double > ( clip_fps );
		redraw ( 2 );

	}

	c.fill ( math::rect ( bar.x, middle - 2.0f, bar.w, 4.0f ), 2.0f, ink ( tone::SUNKEN ) );
	c.fill ( math::rect ( bar.x, middle - 2.0f, bar.w * fraction, 4.0f ), 2.0f, ink ( tone::ACCENT ) );
	int32_t data = model_game_active ? assets::editable_doc_block ( model_game_doc, "DATA" ) : -1;

	if ( data >= 0 && model_game_part >= 0 && model_game_part < model_game_clip.parts.count ( ) && model_game_doc.blocks [ static_cast < size_t > ( data ) ].structured ) {

		base::list < assets::nm_event > events;

		assets::read_nm_events ( model_game_doc.blocks [ static_cast < size_t > ( data ) ].tree, model_game_clip.parts [ static_cast < size_t > ( model_game_part ) ].node, events );

		for ( const assets::nm_event& event : events ) {

			float at = bar.x + bar.w * base::clamp ( event.start, 0.0f, 1.0f );
			float span = bar.w * base::clamp ( event.duration, 0.0f, 1.0f - base::clamp ( event.start, 0.0f, 1.0f ) );

			if ( span > 1.0f )
				c.fill ( math::rect ( at, middle - 7.0f, span, 2.0f ), 1.0f, ink ( tone::INK_FAINT ) );

			c.fill ( math::rect ( math::floor ( at ), middle - 8.0f, 2.0f, 5.0f ), 1.0f, ink ( tone::INK_SOFT ) );

		}

	}

	c.circle ( math::vec2 ( bar.x + bar.w * fraction, middle ), scrub.hover > 0.5f || active_id ( ) == bar_id ? 6.0f : 5.0f, ink ( tone::ACCENT ) );

	if ( scrub.hover > 0.5f )
		cursor ( plugin::pointer::HAND );

}