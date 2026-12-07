#include "plugins/models/views/timeline/timeline.h"
#include "plugins/models/tools/animation/animation.h"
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

	if ( model_anim < 0 || model_anim >= model_anims.clips.count ( ) )
		return;

	plugin::painter& c = paint ( );
	const assets::anim_clip& clip = model_anims.clips [ static_cast < size_t > ( model_anim ) ];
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

	x += 18.0f;

	float name_w = c.text ( clip.name.get ( ), render::font::SMALL_STRONG, math::vec2 ( x, middle ), ink ( tone::INK ), render::align::LEFT, 180.0f );
	base::writer frame_text;
	base::writer speed_text;

	x += base::min ( name_w, 180.0f ) + 12.0f;
	frame_text.number ( model_anim_frame < 0 ? 0 : model_anim_frame ).add ( L" / " ).number ( clip.frames - 1 );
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
	float last = static_cast < float > ( base::max ( clip.frames - 1, 1 ) );
	float fraction = static_cast < float > ( base::max ( model_anim_frame, 0 ) ) / last;

	interact ( bar_id, bar, scrub );

	if ( active_id ( ) == bar_id && mouse_down ) {

		float picked = base::clamp ( ( mouse.x - bar.x ) / bar.w, 0.0f, 1.0f );

		model_anim_playing = false;
		model_anim_time = static_cast < double > ( math::floor ( picked * last + 0.5f ) ) / static_cast < double > ( clip.fps > 0.0f ? clip.fps : 30.0f );
		redraw ( 2 );

	}

	c.fill ( math::rect ( bar.x, middle - 2.0f, bar.w, 4.0f ), 2.0f, ink ( tone::SUNKEN ) );
	c.fill ( math::rect ( bar.x, middle - 2.0f, bar.w * fraction, 4.0f ), 2.0f, ink ( tone::ACCENT ) );
	c.circle ( math::vec2 ( bar.x + bar.w * fraction, middle ), scrub.hover > 0.5f || active_id ( ) == bar_id ? 6.0f : 5.0f, ink ( tone::ACCENT ) );

	if ( scrub.hover > 0.5f )
		cursor ( plugin::pointer::HAND );

}