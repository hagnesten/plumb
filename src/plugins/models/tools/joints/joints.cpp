#include "plugins/models/tools/joints/joints.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::ragdoll_from_doc ( const assets::editable_doc& doc, const assets::model_mesh& mesh, const base::list < float >& world, assets::ragdoll_state& out ) {

	int32_t block = assets::editable_doc_block ( doc, "PHYS" );

	if ( block < 0 || !doc.blocks [ static_cast < size_t > ( block ) ].structured )
		return false;

	const assets::kv3_tree& phys = doc.blocks [ static_cast < size_t > ( block ) ].tree;
	base::list < assets::joint_info > joints;
	base::list < int32_t > pairs;
	base::list < float > swings;

	assets::read_joints ( phys, joints );

	auto mesh_bone = [ & ] ( int32_t body ) {

		const wchar_t* name = assets::body_bone_name ( phys, body );

		for ( int32_t b = 0; name && b < mesh.bones.count ( ); b++ )
			if ( base::same_text ( mesh.bones [ static_cast < size_t > ( b ) ].name.get ( ), name ) )
				return b;

		for ( int32_t b = 0; name && b < mesh.bones.count ( ); b++ ) {

			const wchar_t* candidate = mesh.bones [ static_cast < size_t > ( b ) ].name.get ( );

			if ( base::text_length ( candidate ) == base::text_length ( name ) && base::ends_with_folded ( candidate, name ) )
				return b;

		}

		return -1;

	};

	for ( const assets::joint_info& joint : joints ) {

		int32_t a = mesh_bone ( joint.body1 );
		int32_t b = mesh_bone ( joint.body2 );

		if ( a < 0 || b < 0 )
			continue;

		pairs.push ( a );
		pairs.push ( b );
		swings.push ( joint.swing ? joint.swing_max : 0.6f );

	}

	return assets::setup_ragdoll ( mesh, world, pairs.data ( ), pairs.count ( ) / 2, swings.data ( ), out );

}

bool models::editor::model_ragdoll ( float seconds, base::writer& note ) {

	base::list < float > start;

	for ( const assets::model_bone& bone : model_mesh.bones )
		for ( int32_t k = 0; k < 16; k++ )
			start.push ( bone.world [ k ] );

	assets::ragdoll_state state;

	if ( !ragdoll_from_doc ( model, model_mesh, start, state ) ) {

		note.add ( L"This model has no physics joints to make a ragdoll from." );

		return false;

	}

	int32_t steps = static_cast < int32_t > ( base::max ( 0.0f, base::min ( seconds, 30.0f ) ) / assets::ragdoll_step + 0.5f );

	for ( int32_t s = 0; s < steps; s++ )
		assets::step_ragdoll ( state );

	base::list < float > posed;

	assets::pose_ragdoll ( model_mesh, start, state, posed );
	model_anim_playing = false;
	model_pose_world = static_cast < base::list < float >&& > ( posed );
	model_refresh_display ( );
	assets::skin_vertices ( model_display, model_pose_world, model_skinned );
	model_ik_active = true;
	model_skin_pending = true;
	model_overlay_pick = -2;
	redraw ( 2 );

	float lowest = 1e30f;
	float highest = -1e30f;
	float center [ 3 ] = { };

	for ( int32_t i = 0; i < state.bones.count ( ); i++ ) {

		lowest = base::min ( lowest, state.current [ static_cast < size_t > ( i * 3 + 1 ) ] );
		highest = base::max ( highest, state.current [ static_cast < size_t > ( i * 3 + 1 ) ] );

		for ( int32_t k = 0; k < 3; k++ )
			center [ k ] += state.current [ static_cast < size_t > ( i * 3 + k ) ] / static_cast < float > ( state.bones.count ( ) );

	}

	if ( !state.bones.empty ( ) ) {

		for ( int32_t k = 0; k < 3; k++ )
			model_camera.center [ k ] = center [ k ];

		model_camera.pitch = base::max ( model_camera.pitch, 0.6f );

	}

	note.add ( L"Ragdoll after " ).fixed ( static_cast < float > ( steps ) * assets::ragdoll_step, 2 ).add ( L" s: " ).number ( state.bones.count ( ) ).add ( L" bodies, " ).number ( state.links.count ( ) ).add ( L" joints, bodies from " ).fixed ( lowest - state.ground, 2 ).add ( L" to " ).fixed ( highest - state.ground, 2 ).add ( L" units above the ground, joints stretched at most " ).fixed ( assets::ragdoll_stretch ( state ) * 100.0f, 2 ).add ( L"%" );

	return true;

}

bool models::editor::model_joint_edit ( const wchar_t* op, int32_t index, int32_t body1, int32_t body2, const float* limits, base::writer& note ) {

	int32_t block = assets::editable_doc_block ( model, "PHYS" );

	if ( block < 0 || !model.blocks [ static_cast < size_t > ( block ) ].structured ) {

		note.add ( L"This model has no physics data." );

		return false;

	}

	assets::kv3_tree& phys = model.blocks [ static_cast < size_t > ( block ) ].tree;
	doc_history::doc_step step;
	bool ok = false;

	step.block = block;
	step.before = phys;

	if ( base::same_text ( op, L"limits" ) ) {

		ok = assets::set_joint_limits ( phys, index, limits [ 0 ], limits [ 1 ], limits [ 2 ] );
		note.add ( ok ? L"Set the limits of joint " : L"There is no joint " ).number ( index );

	} else if ( base::same_text ( op, L"add" ) ) {

		ok = assets::add_joint ( model, phys, body1, body2 );

		if ( ok )
			note.add ( L"Added a joint between bodies " ).number ( body1 ).add ( L" and " ).number ( body2 ).add ( L", anchored at the second body's bone" );
		else
			note.add ( L"A new joint needs two different existing bodies and a model that already has a joint to copy." );

	} else if ( base::same_text ( op, L"remove" ) ) {

		ok = assets::remove_joint ( phys, index );
		note.add ( ok ? L"Removed joint " : L"There is no joint " ).number ( index );

	} else
		note.add ( L"op must be limits, add or remove." );

	if ( !ok ) {

		phys = step.before;

		return false;

	}

	step.after = phys;
	step.label = base::text ( note.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}

bool models::editor::model_joint_report ( base::writer& text ) const {

	int32_t block = assets::editable_doc_block ( model, "PHYS" );

	if ( block < 0 || !model.blocks [ static_cast < size_t > ( block ) ].structured )
		return false;

	const assets::kv3_tree& phys = model.blocks [ static_cast < size_t > ( block ) ].tree;
	base::list < assets::joint_info > joints;

	assets::read_joints ( phys, joints );

	for ( int32_t j = 0; j < joints.count ( ); j++ ) {

		const assets::joint_info& joint = joints [ static_cast < size_t > ( j ) ];
		const wchar_t* first = assets::body_bone_name ( phys, joint.body1 );
		const wchar_t* second = assets::body_bone_name ( phys, joint.body2 );
		float a [ 3 ] = { };
		float b [ 3 ] = { };
		bool anchored = assets::joint_anchor ( model, phys, joint, 0, a ) && assets::joint_anchor ( model, phys, joint, 1, b );
		float gap = math::sqrt ( ( a [ 0 ] - b [ 0 ] ) * ( a [ 0 ] - b [ 0 ] ) + ( a [ 1 ] - b [ 1 ] ) * ( a [ 1 ] - b [ 1 ] ) + ( a [ 2 ] - b [ 2 ] ) * ( a [ 2 ] - b [ 2 ] ) );

		text.number ( j ).add ( L"  type " ).number ( joint.type ).add ( L"  " ).add ( first ? first : L"?" ).add ( L" -> " ).add ( second ? second : L"?" ).add ( L"  swing " ).fixed ( joint.swing ? joint.swing_max * 57.2957795f : 0.0f, 1 ).add ( L"  twist " ).fixed ( joint.twist_min * 57.2957795f, 1 ).add ( L".." ).fixed ( joint.twist_max * 57.2957795f, 1 ).add ( L" deg" );

		if ( anchored )
			text.add ( L"  anchor " ).fixed ( b [ 0 ], 2 ).add ( L" " ).fixed ( b [ 1 ], 2 ).add ( L" " ).fixed ( b [ 2 ], 2 ).add ( L"  frames agree within " ).fixed ( gap, 3 );

		text.add ( L"\n" );

	}

	text.add ( L"joints " ).number ( joints.count ( ) );

	return true;

}