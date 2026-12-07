#include "plugins/models/tools/clip_edit/clip_edit.h"
#include "plugins/models/tools/save/save.h"
#include "plugins/shared/disk/disk.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

void models::multiply_quaternion ( const float* a, const float* b, float* out ) {

	float result [ 4 ] = {
		a [ 3 ] * b [ 0 ] + a [ 0 ] * b [ 3 ] + a [ 1 ] * b [ 2 ] - a [ 2 ] * b [ 1 ],
		a [ 3 ] * b [ 1 ] - a [ 0 ] * b [ 2 ] + a [ 1 ] * b [ 3 ] + a [ 2 ] * b [ 0 ],
		a [ 3 ] * b [ 2 ] + a [ 0 ] * b [ 1 ] - a [ 1 ] * b [ 0 ] + a [ 2 ] * b [ 3 ],
		a [ 3 ] * b [ 3 ] - a [ 0 ] * b [ 0 ] - a [ 1 ] * b [ 1 ] - a [ 2 ] * b [ 2 ]
	};

	for ( int32_t k = 0; k < 4; k++ )
		out [ k ] = result [ k ];

}

bool models::rotate_part_track ( assets::nm_clip_data& part, int32_t track, const float* axis, float degrees ) {

	if ( track < 0 || track >= part.tracks.count ( ) )
		return false;

	float length = math::sqrt ( axis [ 0 ] * axis [ 0 ] + axis [ 1 ] * axis [ 1 ] + axis [ 2 ] * axis [ 2 ] );

	if ( length < 1e-6f )
		return false;

	float sine = 0.0f;
	float cosine = 1.0f;

	math::sin_cos ( degrees * 3.14159265f / 360.0f, sine, cosine );

	const float turn [ 4 ] = { axis [ 0 ] / length * sine, axis [ 1 ] / length * sine, axis [ 2 ] / length * sine, cosine };
	assets::nm_track& item = part.tracks [ static_cast < size_t > ( track ) ];

	if ( item.rotation_static ) {

		multiply_quaternion ( item.constant_rotation, turn, item.constant_rotation );

		return true;

	}

	base::list < assets::nm_transform > pose;

	for ( int32_t f = 0; f < part.frames; f++ ) {

		if ( !assets::sample_nm_part ( part, f, pose ) )
			return false;

		multiply_quaternion ( pose [ static_cast < size_t > ( track ) ].rotation, turn, pose [ static_cast < size_t > ( track ) ].rotation );

		if ( !assets::encode_nm_part ( part, f, pose ) )
			return false;

	}

	return true;

}

bool models::editor::model_rotate_clip_bone ( int32_t bone, const float* axis, float degrees ) {

	if ( !model_game_active || model_game_part < 0 || bone < 0 )
		return false;

	int32_t track = -1;

	for ( int32_t t = 0; t < model_game_map.count ( ); t++ )
		if ( model_game_map [ static_cast < size_t > ( t ) ] == bone )
			track = t;

	assets::nm_clip_data& part = model_game_clip.parts [ static_cast < size_t > ( model_game_part ) ];
	int32_t block = assets::editable_doc_block ( model_game_doc, "DATA" );

	if ( track < 0 || block < 0 || !rotate_part_track ( part, track, axis, degrees ) )
		return false;

	assets::store_nm_part ( model_game_doc.blocks [ static_cast < size_t > ( block ) ].tree, part );
	model_game_doc.blocks [ static_cast < size_t > ( block ) ].changed = true;
	model_anim_frame = -1;
	redraw ( 2 );

	return true;

}

bool models::editor::model_save_clip ( const wchar_t* folder, base::writer& note ) {

	base::writer path;

	if ( !model_game_active || model_game_part < 0 || !model_output_path ( folder, model_game_path.get ( ), path ) ) {

		note.add ( L"No game clip is playing, or no folder was given." );

		return false;

	}

	base::list < uint8_t > bytes;
	base::list < uint8_t > again;
	assets::nm_clip reloaded;

	if ( !assets::save_editable_doc ( model_game_doc, bytes ) || !disk::write_bytes ( path.text ( ), bytes ) ) {

		note.add ( L"The clip could not be written." );

		return false;

	}

	if ( !disk::read_bytes_from_disk ( path.text ( ), again ) || !assets::load_nm_clip ( again.data ( ), static_cast < uint64_t > ( again.count ( ) ), reloaded ) || reloaded.parts.count ( ) != model_game_clip.parts.count ( ) ) {

		note.add ( L"The saved clip does not load again." );

		return false;

	}

	int32_t differing = 0;
	int32_t frames = 0;

	for ( int32_t p = 0; p < model_game_clip.parts.count ( ); p++ ) {

		const assets::nm_clip_data& a = model_game_clip.parts [ static_cast < size_t > ( p ) ];
		const assets::nm_clip_data& b = reloaded.parts [ static_cast < size_t > ( p ) ];
		base::list < assets::nm_transform > left;
		base::list < assets::nm_transform > right;

		for ( int32_t f = 0; f < a.frames; f++ ) {

			assets::sample_nm_part ( a, f, left );
			assets::sample_nm_part ( b, f, right );
			frames++;

			for ( int32_t t = 0; t < left.count ( ) && t < right.count ( ); t++ ) {

				float dot = math::abs ( left [ static_cast < size_t > ( t ) ].rotation [ 0 ] * right [ static_cast < size_t > ( t ) ].rotation [ 0 ] + left [ static_cast < size_t > ( t ) ].rotation [ 1 ] * right [ static_cast < size_t > ( t ) ].rotation [ 1 ] + left [ static_cast < size_t > ( t ) ].rotation [ 2 ] * right [ static_cast < size_t > ( t ) ].rotation [ 2 ] + left [ static_cast < size_t > ( t ) ].rotation [ 3 ] * right [ static_cast < size_t > ( t ) ].rotation [ 3 ] );

				if ( 1.0f - dot > 1e-6f )
					differing++;

			}

		}

	}

	note.add ( L"Wrote " ).add ( path.text ( ) ).add ( L"; reloaded " ).number ( frames ).add ( L" frames, " ).number ( differing ).add ( L" track rotations differ." );

	return differing == 0;

}