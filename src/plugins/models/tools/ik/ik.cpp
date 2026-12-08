#include "plugins/models/tools/ik/ik.h"
#include "plugins/models/tools/hitbox/hitbox.h"
#include "base/strings/strings.h"

bool models::editor::model_posed ( ) const {

	return ( model_animating ( ) || model_ik_active ) && model_pose_world.count ( ) == model_mesh.bones.count ( ) * 16;

}

bool models::editor::model_solve_aim ( int32_t bone, int32_t chain, const wchar_t* attachment, const float* target, base::writer& note ) {

	if ( bone < 0 || bone >= model_mesh.bones.count ( ) ) {

		note.add ( L"Give a bone this model has." );

		return false;

	}

	if ( model_pose_world.count ( ) != model_mesh.bones.count ( ) * 16 || !( model_animating ( ) || model_ik_active ) ) {

		model_pose_world.clear ( );

		for ( const assets::model_bone& item : model_mesh.bones )
			for ( int32_t k = 0; k < 16; k++ )
				model_pose_world.push ( item.world [ k ] );

	}

	float origin [ 3 ] = { };
	const float forward [ 3 ] = { 1.0f, 0.0f, 0.0f };

	if ( attachment && *attachment ) {

		int32_t row = -1;
		float point [ 3 ] = { };
		float inverse [ 16 ] = { };

		for ( int32_t r = 0; r < model_outline.count ( ) && row < 0; r++ )
			if ( model_outline [ static_cast < size_t > ( r ) ].kind == assets::outline_kind::ATTACHMENT && base::compare_folded ( model_outline [ static_cast < size_t > ( r ) ].name.get ( ), attachment ) == 0 )
				row = r;

		if ( row < 0 || !model_attachment_point ( row, point ) || !invert_affine ( model_pose_world.data ( ) + static_cast < size_t > ( bone ) * 16, inverse ) ) {

			note.add ( L"No attachment " ).add ( attachment ).add ( L" to aim from." );

			return false;

		}

		stage::transform_point ( inverse, point, origin );

	}

	base::list < float > solved = model_pose_world;
	float error = 0.0f;

	if ( !assets::solve_aim ( model_mesh, solved, bone, chain, origin, forward, target, &error ) ) {

		note.add ( L"Aim failed." );

		return false;

	}

	model_anim_playing = false;
	model_pose_world = static_cast < base::list < float >&& > ( solved );
	model_refresh_display ( );
	assets::skin_vertices ( model_display, model_pose_world, model_skinned );
	model_ik_active = true;
	model_skin_pending = true;
	model_overlay_pick = -2;
	redraw ( 2 );
	note.add ( L"Aimed " ).add ( model_mesh.bones [ static_cast < size_t > ( bone ) ].name.get ( ) ).add ( L" over " ).number ( chain ).add ( L" bones, off by " ).fixed ( error * 57.29578f, 3 ).add ( L" degrees" );

	return true;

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
	model_refresh_display ( );
	assets::skin_vertices ( model_display, model_pose_world, model_skinned );
	model_ik_active = true;
	model_skin_pending = true;
	model_overlay_pick = -2;
	redraw ( 2 );

	return true;

}