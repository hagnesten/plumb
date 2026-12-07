#include "plugins/models/tools/ik/ik.h"

bool models::editor::model_posed ( ) const {

	return ( model_animating ( ) || model_ik_active ) && model_pose_world.count ( ) == model_mesh.bones.count ( ) * 16;

}

bool models::editor::model_solve_ik ( int32_t bone, const float* target, bool look_at ) {

	if ( bone < 0 || bone >= model_mesh.bones.count ( ) )
		return false;

	if ( model_pose_world.count ( ) != model_mesh.bones.count ( ) * 16 || !( model_animating ( ) || model_ik_active ) ) {

		model_pose_world.clear ( );

		for ( const assets::model_bone& item : model_mesh.bones )
			for ( int32_t k = 0; k < 16; k++ )
				model_pose_world.push ( item.world [ k ] );

	}

	const float forward [ 3 ] = { 1.0f, 0.0f, 0.0f };
	base::list < float > solved = model_pose_world;
	bool ok = look_at ? assets::solve_look_at ( model_mesh, solved, bone, target, forward ) : assets::solve_two_bone ( model_mesh, solved, bone, target, nullptr );

	if ( !ok )
		return false;

	model_anim_playing = false;
	model_pose_world = static_cast < base::list < float >&& > ( solved );
	assets::skin_vertices ( model_mesh, model_pose_world, model_skinned );
	model_ik_active = true;
	model_skin_pending = true;
	model_overlay_pick = -2;
	redraw ( 2 );

	return true;

}