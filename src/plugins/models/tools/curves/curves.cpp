#include "plugins/models/tools/curves/curves.h"
#include "plugins/models/tools/keying/keying.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

bool models::curve_values ( const assets::nm_clip_data& part, int32_t track, base::list < float >& out ) {

	out.clear ( );

	if ( track < 0 || track >= part.tracks.count ( ) )
		return false;

	base::list < assets::nm_transform > pose;
	float previous [ 3 ] = { };

	for ( int32_t f = 0; f < part.frames; f++ ) {

		float degrees [ 3 ] = { };

		if ( !assets::sample_nm_part ( part, f, pose ) || track >= pose.count ( ) )
			return false;

		assets::quaternion_to_euler ( pose [ static_cast < size_t > ( track ) ].rotation, degrees );

		for ( int32_t k = 0; k < 3; k++ ) {

			if ( f > 0 ) {

				while ( degrees [ k ] - previous [ k ] > 180.0f )
					degrees [ k ] -= 360.0f;

				while ( degrees [ k ] - previous [ k ] < -180.0f )
					degrees [ k ] += 360.0f;

			}

			previous [ k ] = degrees [ k ];
			out.push ( degrees [ k ] );

		}

	}

	return true;

}

bool models::curve_key_for ( const assets::nm_clip_data& base, int32_t track, int32_t frame, const float* wanted_degrees, float* key_degrees ) {

	base::list < assets::nm_transform > pose;

	if ( !assets::sample_nm_part ( base, frame, pose ) || track < 0 || track >= pose.count ( ) )
		return false;

	const float* original = pose [ static_cast < size_t > ( track ) ].rotation;
	float inverse [ 4 ] = { -original [ 0 ], -original [ 1 ], -original [ 2 ], original [ 3 ] };
	float wanted [ 4 ] = { };
	float key [ 4 ] = { };

	assets::euler_to_quaternion ( wanted_degrees, wanted );
	assets::quaternion_multiply ( inverse, wanted, key );
	assets::quaternion_to_euler ( key, key_degrees );

	return true;

}

bool models::editor::model_set_curve ( int32_t bone, int32_t frame, int32_t channel, float degrees, base::writer& note ) {

	int32_t track = clip_track_of_bone ( model_game_map, bone );

	if ( !model_game_active || model_game_part < 0 || track < 0 || channel < 0 || channel > 2 ) {

		note.add ( L"Play a game clip and give a bone it moves and a channel 0, 1 or 2." );

		return false;

	}

	const assets::nm_clip_data& part = model_game_clip.parts [ static_cast < size_t > ( model_game_part ) ];
	base::list < float > values;

	if ( frame < 0 || frame >= part.frames || !curve_values ( part, track, values ) ) {

		note.add ( L"That frame is outside the clip." );

		return false;

	}

	float wanted [ 3 ] = { values [ static_cast < size_t > ( frame * 3 ) ], values [ static_cast < size_t > ( frame * 3 + 1 ) ], values [ static_cast < size_t > ( frame * 3 + 2 ) ] };
	float key [ 3 ] = { };

	wanted [ channel ] = degrees;

	if ( !curve_key_for ( model_key_base_set ? model_key_base : part, track, frame, wanted, key ) )
		return false;

	return model_set_key ( bone, frame, key, nullptr, note );

}

bool models::editor::model_curve_report ( int32_t bone, base::writer& text ) {

	int32_t track = clip_track_of_bone ( model_game_map, bone );
	base::list < float > values;

	if ( !model_game_active || model_game_part < 0 || track < 0 || !curve_values ( model_game_clip.parts [ static_cast < size_t > ( model_game_part ) ], track, values ) ) {

		text.add ( L"Play a game clip and give a bone it moves." );

		return false;

	}

	int32_t frames = values.count ( ) / 3;
	int32_t step = frames > 24 ? frames / 24 : 1;

	text.add ( model_mesh.bones [ static_cast < size_t > ( bone ) ].name.get ( ) ).add ( L" rotation in degrees (x y z) by frame:" );

	for ( int32_t f = 0; f < frames; f += step )
		text.add ( L"\n" ).number ( f ).add ( L": " ).fixed ( values [ static_cast < size_t > ( f * 3 ) ], 2 ).add ( L" " ).fixed ( values [ static_cast < size_t > ( f * 3 + 1 ) ], 2 ).add ( L" " ).fixed ( values [ static_cast < size_t > ( f * 3 + 2 ) ], 2 );

	return true;

}

void models::editor::draw_model_curves ( math::rect area ) {

	int32_t track = clip_track_of_bone ( model_game_map, model_curve_bone );

	if ( !model_game_active || model_game_part < 0 || track < 0 || model_curve_bone >= model_mesh.bones.count ( ) )
		return;

	const assets::nm_clip_data& part = model_game_clip.parts [ static_cast < size_t > ( model_game_part ) ];

	if ( model_curve_revision != model_key_revision || model_curve_track != track || model_curve_cache.count ( ) != part.frames * 3 ) {

		curve_values ( part, track, model_curve_cache );
		model_curve_revision = model_key_revision;
		model_curve_track = track;

	}

	plugin::painter& c = paint ( );
	float label_w = 170.0f;
	math::rect plot ( area.x + label_w, area.y + 10.0f, area.w - label_w - 12.0f, area.h - 20.0f );
	int32_t frames = model_curve_cache.count ( ) / 3;
	float low = 1e30f;
	float high = -1e30f;
	tone tones [ 3 ] = { tone::ACCENT, tone::INK, tone::INK_FAINT };
	const wchar_t* names [ 3 ] = { L"X", L"Y", L"Z" };

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( model_mesh.bones [ static_cast < size_t > ( model_curve_bone ) ].name.get ( ), render::font::SMALL_STRONG, math::vec2 ( area.x + 12.0f, area.y + 18.0f ), ink ( tone::INK ), render::align::LEFT, label_w - 20.0f );

	for ( int32_t k = 0; k < 3; k++ ) {

		c.fill ( math::rect ( area.x + 12.0f, area.y + 38.0f + k * 20.0f - 1.0f, 12.0f, 3.0f ), 1.0f, ink ( tones [ k ] ) );
		c.text ( names [ k ], render::font::SMALL, math::vec2 ( area.x + 32.0f, area.y + 38.0f + k * 20.0f ), ink ( tone::INK_SOFT ) );

	}

	if ( frames < 2 || plot.w < 40.0f || plot.h < 20.0f )
		return;

	for ( float value : model_curve_cache ) {

		low = base::min ( low, value );
		high = base::max ( high, value );

	}

	float pad = base::max ( 2.0f, ( high - low ) * 0.08f );

	low -= pad;
	high += pad;

	auto to_y = [ & ] ( float value ) {

		return plot.y + plot.h * ( 1.0f - ( value - low ) / ( high - low ) );

	};

	auto to_x = [ & ] ( int32_t frame ) {

		return plot.x + plot.w * static_cast < float > ( frame ) / static_cast < float > ( frames - 1 );

	};

	c.fill ( math::rect ( plot.x, to_y ( 0.0f ) - 0.5f, plot.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.push_clip ( plot );

	uint64_t plot_id = make_id ( "model_curve_plot" );
	plugin::widget& pane = state ( plot_id );

	interact ( plot_id, plot, pane );

	if ( active_id ( ) == plot_id && mouse_down && model_curve_drag < 0 ) {

		int32_t frame = base::clamp ( static_cast < int32_t > ( math::floor ( ( mouse.x - plot.x ) / plot.w * static_cast < float > ( frames - 1 ) + 0.5f ) ), 0, frames - 1 );
		float best = curve_pick_pixels;

		for ( int32_t k = 0; k < 3; k++ ) {

			float gap = math::abs ( to_y ( model_curve_cache [ static_cast < size_t > ( frame * 3 + k ) ] ) - mouse.y );

			if ( gap < best ) {

				best = gap;
				model_curve_drag = k;
				model_curve_frame = frame;

			}

		}

	}

	float dragged = 0.0f;

	if ( model_curve_drag >= 0 )
		dragged = low + ( high - low ) * ( 1.0f - ( base::clamp ( mouse.y, plot.y, plot.bottom ( ) ) - plot.y ) / plot.h );

	for ( int32_t k = 0; k < 3; k++ ) {

		render::color tint = ink ( tones [ k ] );

		for ( int32_t f = 1; f < frames; f++ ) {

			float a = model_curve_cache [ static_cast < size_t > ( ( f - 1 ) * 3 + k ) ];
			float b = model_curve_cache [ static_cast < size_t > ( f * 3 + k ) ];

			if ( model_curve_drag == k && f - 1 == model_curve_frame )
				a = dragged;

			if ( model_curve_drag == k && f == model_curve_frame )
				b = dragged;

			float y0 = to_y ( a );
			float y1 = to_y ( b );
			float x0 = to_x ( f - 1 );
			float x1 = to_x ( f );

			c.fill ( math::rect ( x0, base::min ( y0, y1 ) - 0.75f, base::max ( x1 - x0, 1.5f ), math::abs ( y1 - y0 ) + 1.5f ), 0.0f, tint );

		}

	}

	for ( const assets::key_track& item : model_keys ) {

		if ( item.track != track )
			continue;

		for ( const assets::bone_key& key : item.keys )
			for ( int32_t k = 0; k < 3 && key.frame < frames; k++ )
				c.fill ( math::rect ( to_x ( key.frame ) - 3.5f, to_y ( model_curve_cache [ static_cast < size_t > ( key.frame * 3 + k ) ] ) - 3.5f, 7.0f, 7.0f ), 1.0f, ink ( tones [ k ] ) );

	}

	float now = to_x ( base::max ( model_anim_frame, 0 ) );

	c.fill ( math::rect ( now - 0.5f, plot.y, 1.0f, plot.h ), 0.0f, ink ( tone::ACCENT ) );
	c.pop_clip ( );

	if ( model_curve_drag >= 0 && !mouse_down ) {

		base::writer note;

		model_set_curve ( model_curve_bone, model_curve_frame, model_curve_drag, dragged, note );
		model_save_note = base::text ( note.text ( ) );
		model_curve_drag = -1;

	}

	if ( model_curve_drag >= 0 || pane.hover > 0.5f )
		redraw ( 2 );

}