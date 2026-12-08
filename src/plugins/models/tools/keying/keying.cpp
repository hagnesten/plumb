#include "plugins/models/tools/keying/keying.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

int32_t models::clip_track_of_bone ( const base::list < int32_t >& map, int32_t bone ) {

	for ( int32_t t = 0; t < map.count ( ); t++ )
		if ( map [ static_cast < size_t > ( t ) ] == bone )
			return t;

	return -1;

}

bool models::editor::model_rebake_keys ( ) {

	if ( !model_game_active || model_game_part < 0 || !model_key_base_set )
		return false;

	int32_t block = assets::editable_doc_block ( model_game_doc, "DATA" );
	assets::nm_clip_data& part = model_game_clip.parts [ static_cast < size_t > ( model_game_part ) ];

	if ( block < 0 || !assets::bake_keys ( model_key_base, model_keys, part ) )
		return false;

	assets::store_nm_part ( model_game_doc.blocks [ static_cast < size_t > ( block ) ].tree, part );
	model_game_doc.blocks [ static_cast < size_t > ( block ) ].changed = true;
	model_anim_frame = -1;
	redraw ( 2 );

	return true;

}

bool models::editor::model_set_key ( int32_t bone, int32_t frame, const float* degrees, const float* translation, base::writer& note ) {

	if ( !model_game_active || model_game_part < 0 ) {

		note.add ( L"Play a game clip first; keys go on top of it." );

		return false;

	}

	int32_t track = clip_track_of_bone ( model_game_map, bone );
	const assets::nm_clip_data& part = model_game_clip.parts [ static_cast < size_t > ( model_game_part ) ];

	if ( track < 0 || frame < 0 || frame >= part.frames ) {

		note.add ( L"That bone has no track in the clip, or the frame is outside it." );

		return false;

	}

	if ( !model_key_base_set ) {

		model_key_base = part;
		model_key_base_set = true;

	}

	float rotation [ 4 ];

	assets::euler_to_quaternion ( degrees, rotation );
	assets::set_key ( model_keys, track, frame, rotation, translation );

	if ( !model_rebake_keys ( ) ) {

		assets::remove_key ( model_keys, track, frame );
		model_rebake_keys ( );
		note.add ( L"The clip could not be encoded with that key." );

		return false;

	}

	note.add ( L"Key on " ).add ( model_mesh.bones [ static_cast < size_t > ( bone ) ].name.get ( ) ).add ( L" at frame " ).number ( frame );

	if ( model_key_base.tracks [ static_cast < size_t > ( track ) ].rotation_static )
		note.add ( L"; this bone is still in the clip, so its first key holds for every frame" );

	return true;

}

bool models::editor::model_clear_keys ( int32_t bone, int32_t frame, base::writer& note ) {

	if ( !model_key_base_set || model_keys.empty ( ) ) {

		note.add ( L"There are no keys." );

		return false;

	}

	if ( bone < 0 )
		model_keys.clear ( );
	else if ( !assets::remove_key ( model_keys, clip_track_of_bone ( model_game_map, bone ), frame ) ) {

		note.add ( L"That bone has no keys." );

		return false;

	}

	model_rebake_keys ( );
	note.add ( bone < 0 ? L"Cleared all keys" : L"Removed keys" );

	return true;

}

bool models::editor::model_key_report ( base::writer& text ) const {

	for ( const assets::key_track& item : model_keys ) {

		int32_t bone = item.track < model_game_map.count ( ) ? model_game_map [ static_cast < size_t > ( item.track ) ] : -1;

		text.add ( bone >= 0 && bone < model_mesh.bones.count ( ) ? model_mesh.bones [ static_cast < size_t > ( bone ) ].name.get ( ) : L"?" ).add ( L":" );

		for ( const assets::bone_key& key : item.keys )
			text.add ( L" " ).number ( key.frame );

		text.add ( L"\n" );

	}

	text.add ( L"keyed bones " ).number ( model_keys.count ( ) );

	return true;

}

void models::editor::draw_model_dope ( math::rect area ) {

	base::text clip_name;
	int32_t clip_frames = 0;
	float clip_fps = 30.0f;
	bool clip_loops = true;

	if ( !model_current_clip ( clip_name, clip_frames, clip_fps, clip_loops ) || model_keys.empty ( ) )
		return;

	plugin::painter& c = paint ( );
	float label_w = 170.0f;
	math::rect lanes ( area.x + label_w, area.y + 4.0f, area.w - label_w - 12.0f, area.h - 8.0f );
	float last = static_cast < float > ( base::max ( clip_frames - 1, 1 ) );

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	for ( int32_t r = 0; r < model_keys.count ( ) && r < dope_rows; r++ ) {

		const assets::key_track& item = model_keys [ static_cast < size_t > ( r ) ];
		int32_t bone = item.track < model_game_map.count ( ) ? model_game_map [ static_cast < size_t > ( item.track ) ] : -1;
		float y = lanes.y + static_cast < float > ( r ) * dope_row + dope_row * 0.5f;

		c.text ( bone >= 0 && bone < model_mesh.bones.count ( ) ? model_mesh.bones [ static_cast < size_t > ( bone ) ].name.get ( ) : L"?", render::font::SMALL, math::vec2 ( area.x + 12.0f, y ), ink ( tone::INK_SOFT ), render::align::LEFT, label_w - 20.0f );
		c.fill ( math::rect ( lanes.x, y - 0.5f, lanes.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

		for ( const assets::bone_key& key : item.keys ) {

			float x = lanes.x + lanes.w * static_cast < float > ( key.frame ) / last;

			c.fill ( math::rect ( x - 4.0f, y - 4.0f, 8.0f, 8.0f ), 1.0f, ink ( key.frame == model_anim_frame ? tone::ACCENT : tone::INK_SOFT ) );

		}

	}

	float now = lanes.x + lanes.w * static_cast < float > ( base::max ( model_anim_frame, 0 ) ) / last;

	c.fill ( math::rect ( now - 0.5f, lanes.y, 1.0f, lanes.h ), 0.0f, ink ( tone::ACCENT ) );

}