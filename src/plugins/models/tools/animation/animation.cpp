#include "plugins/models/tools/animation/animation.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

int32_t models::clip_frame ( const assets::anim_clip& clip, double seconds ) {

	if ( clip.frames <= 1 )
		return 0;

	int64_t frame = static_cast < int64_t > ( math::floor ( static_cast < float > ( seconds * static_cast < double > ( clip.fps ) ) + 0.0001f ) );

	if ( !clip.looping )
		return static_cast < int32_t > ( base::clamp ( frame, static_cast < int64_t > ( 0 ), static_cast < int64_t > ( clip.frames - 1 ) ) );

	int64_t count = static_cast < int64_t > ( clip.frames );

	return static_cast < int32_t > ( ( frame % count + count ) % count );

}

const float* models::editor::bone_world ( int32_t bone ) const {

	if ( bone < 0 || bone >= model_mesh.bones.count ( ) )
		return nullptr;

	if ( model_anim >= 0 && model_pose_world.count ( ) == model_mesh.bones.count ( ) * 16 )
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

	bool was_playing = model_anim >= 0;

	model_anim = clip;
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

	if ( model_anim < 0 || model_anim >= model_anims.clips.count ( ) )
		return;

	const assets::anim_clip& clip = model_anims.clips [ static_cast < size_t > ( model_anim ) ];
	double elapsed = model_anim_clock > 0.0 ? base::min ( clock - model_anim_clock, 0.25 ) : 0.0;

	model_anim_clock = clock;

	if ( model_anim_playing ) {

		model_anim_time += elapsed * static_cast < double > ( model_anim_speed );
		redraw ( 2 );

	}

	int32_t frame = clip_frame ( clip, model_anim_time );

	if ( frame == model_anim_frame && model_pose_world.count ( ) == model_mesh.bones.count ( ) * 16 )
		return;

	base::list < assets::bone_pose > pose;

	assets::sample_clip ( model_anims, clip, frame, model_mesh, pose );
	assets::pose_matrices ( model_mesh, pose, model_pose_world );
	assets::skin_vertices ( model_mesh, model_pose_world, model_skinned );
	model_anim_frame = frame;
	model_skin_pending = true;
	model_overlay_pick = -2;

}