#include "plugins/models/tools/animation/animation.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

int32_t models::clip_frame ( int32_t frames, float fps, bool loops, double seconds ) {

	if ( frames <= 1 )
		return 0;

	int64_t frame = static_cast < int64_t > ( math::floor ( static_cast < float > ( seconds * static_cast < double > ( fps ) ) + 0.0001f ) );

	if ( !loops )
		return static_cast < int32_t > ( base::clamp ( frame, static_cast < int64_t > ( 0 ), static_cast < int64_t > ( frames - 1 ) ) );

	int64_t count = static_cast < int64_t > ( frames );

	return static_cast < int32_t > ( ( frame % count + count ) % count );

}

bool models::editor::model_animating ( ) const {

	return ( model_anim >= 0 && model_anim < model_anims.clips.count ( ) ) || ( model_game_active && model_game_part >= 0 );

}

bool models::editor::model_current_clip ( base::text& name, int32_t& frames, float& fps, bool& loops ) const {

	if ( model_anim >= 0 && model_anim < model_anims.clips.count ( ) ) {

		const assets::anim_clip& clip = model_anims.clips [ static_cast < size_t > ( model_anim ) ];

		name = clip.name;
		frames = clip.frames;
		fps = clip.fps > 0.0f ? clip.fps : 30.0f;
		loops = clip.looping;

		return true;

	}

	if ( model_game_active && model_game_part >= 0 && model_game_part < model_game_clip.parts.count ( ) ) {

		const assets::nm_clip_data& part = model_game_clip.parts [ static_cast < size_t > ( model_game_part ) ];
		const wchar_t* path = model_game_path.get ( ) ? model_game_path.get ( ) : L"";
		const wchar_t* last = path;

		for ( const wchar_t* at = path; *at; at++ )
			if ( *at == L'/' || *at == L'\\' )
				last = at + 1;

		name = base::text ( last );
		frames = part.frames;
		fps = part.duration > 0.0f && part.frames > 1 ? static_cast < float > ( part.frames - 1 ) / part.duration : 30.0f;
		loops = true;

		return true;

	}

	return false;

}

const float* models::editor::bone_world ( int32_t bone ) const {

	if ( bone < 0 || bone >= model_mesh.bones.count ( ) )
		return nullptr;

	if ( model_posed ( ) )
		return model_pose_world.data ( ) + static_cast < size_t > ( bone ) * 16;

	return model_mesh.bones [ static_cast < size_t > ( bone ) ].world;

}

void models::editor::model_load_animations ( const uint8_t* data, uint64_t size ) {

	model_anims = assets::anim_set ( );
	assets::load_animations ( data, size, model_mesh, model_anims );

	if ( model_anim >= model_anims.clips.count ( ) )
		model_pick_animation ( -1 );

}

int32_t models::editor::model_clip_index ( const wchar_t* name ) const {

	for ( int32_t c = 0; name && c < model_anims.clips.count ( ); c++ )
		if ( base::same_text ( model_anims.clips [ static_cast < size_t > ( c ) ].name.get ( ), name ) )
			return c;

	return -1;

}

bool models::editor::model_pick_animation ( int32_t clip ) {

	if ( clip >= model_anims.clips.count ( ) )
		return false;

	bool was_playing = model_animating ( ) || model_ik_active;

	model_ik_active = false;
	model_anim = clip;
	model_game_active = false;
	model_anim_time = 0.0;
	model_anim_clock = 0.0;
	model_anim_frame = -1;
	model_pose_world.clear ( );

	if ( clip < 0 && was_playing )
		model_mesh_revision++;

	model_overlay_pick = -2;
	redraw ( 2 );

	return true;

}

void models::editor::advance_model_animation ( ) {

	base::text name;
	int32_t frames = 0;
	float fps = 30.0f;
	bool loops = true;

	if ( !model_current_clip ( name, frames, fps, loops ) )
		return;

	double elapsed = model_anim_clock > 0.0 ? base::min ( clock - model_anim_clock, 0.25 ) : 0.0;

	model_anim_clock = clock;

	if ( model_anim_playing ) {

		model_anim_time += elapsed * static_cast < double > ( model_anim_speed );
		redraw ( 2 );

	}

	int32_t frame = clip_frame ( frames, fps, loops, model_anim_time );

	if ( frame == model_anim_frame && model_pose_world.count ( ) == model_mesh.bones.count ( ) * 16 )
		return;

	model_frame_pose ( frame, model_pose_world );
	model_refresh_display ( );
	assets::skin_vertices ( model_display, model_pose_world, model_skinned );
	model_anim_frame = frame;
	model_skin_pending = true;
	model_overlay_pick = -2;

}

void models::editor::model_frame_pose ( int32_t frame, base::list < float >& world ) {

	base::list < assets::bone_pose > pose;

	if ( model_anim >= 0 )
		assets::sample_clip ( model_anims, model_anims.clips [ static_cast < size_t > ( model_anim ) ], frame, model_mesh, pose );
	else {

		base::list < assets::nm_transform > tracks;

		for ( const assets::model_bone& bone : model_mesh.bones ) {

			assets::bone_pose& made = pose.emplace ( );

			for ( int32_t k = 0; k < 3; k++ )
				made.position [ k ] = bone.position [ k ];

			for ( int32_t k = 0; k < 4; k++ )
				made.rotation [ k ] = bone.rotation [ k ];

		}

		assets::sample_nm_part ( model_game_clip.parts [ static_cast < size_t > ( model_game_part ) ], frame, tracks );

		for ( int32_t t = 0; t < tracks.count ( ) && t < model_game_map.count ( ); t++ ) {

			int32_t bone = model_game_map [ static_cast < size_t > ( t ) ];

			if ( bone < 0 || bone >= pose.count ( ) )
				continue;

			const assets::nm_transform& source = tracks [ static_cast < size_t > ( t ) ];
			assets::bone_pose& target = pose [ static_cast < size_t > ( bone ) ];

			if ( model_mesh.bones [ static_cast < size_t > ( bone ) ].parent >= 0 ) {

				target.position [ 0 ] = source.translation [ 0 ];
				target.position [ 1 ] = source.translation [ 2 ];
				target.position [ 2 ] = -source.translation [ 1 ];

			}
			target.rotation [ 0 ] = source.rotation [ 0 ];
			target.rotation [ 1 ] = source.rotation [ 2 ];
			target.rotation [ 2 ] = -source.rotation [ 1 ];
			target.rotation [ 3 ] = source.rotation [ 3 ];

		}

	}

	assets::pose_matrices ( model_mesh, pose, world );

}