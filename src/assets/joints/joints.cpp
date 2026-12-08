#include "assets/joints/joints.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "base/math/math.h"

int32_t assets::joint_list ( const kv3_tree& phys ) {

	return tree_child ( phys, phys.root, L"m_joints" );

}

bool assets::read_joints ( const kv3_tree& phys, base::list < joint_info >& out ) {

	out.clear ( );

	int32_t list = joint_list ( phys );

	if ( list < 0 )
		return false;

	auto read_frame = [ & ] ( int32_t node, float* frame ) {

		for ( int32_t k = 0; k < 8; k++ ) {

			frame [ k ] = k == 3 || k == 7 ? 1.0f : 0.0f;

			if ( node >= 0 && k < phys.items [ static_cast < size_t > ( node ) ].children.count ( ) ) {

				const kv3_item& value = phys.items [ static_cast < size_t > ( phys.items [ static_cast < size_t > ( node ) ].children [ static_cast < size_t > ( k ) ] ) ];

				frame [ k ] = static_cast < float > ( value.kind == kv3_kind::REAL ? value.real : static_cast < double > ( value.integer ) );

			}

		}

	};

	for ( int32_t node : phys.items [ static_cast < size_t > ( list ) ].children ) {

		joint_info& made = out.emplace ( );
		int32_t swing = tree_child ( phys, node, L"m_SwingLimit" );
		int32_t twist = tree_child ( phys, node, L"m_TwistLimit" );

		made.node = node;
		made.type = static_cast < int32_t > ( tree_number ( phys, node, L"m_nType", 0.0 ) );
		made.body1 = static_cast < int32_t > ( tree_number ( phys, node, L"m_nBody1", -1.0 ) );
		made.body2 = static_cast < int32_t > ( tree_number ( phys, node, L"m_nBody2", -1.0 ) );
		made.swing = tree_number ( phys, node, L"m_bEnableSwingLimit", 0.0 ) > 0.5;
		made.twist = tree_number ( phys, node, L"m_bEnableTwistLimit", 0.0 ) > 0.5;
		made.swing_max = static_cast < float > ( tree_number ( phys, swing, L"m_flMax", 0.0 ) );
		made.twist_min = static_cast < float > ( tree_number ( phys, twist, L"m_flMin", 0.0 ) );
		made.twist_max = static_cast < float > ( tree_number ( phys, twist, L"m_flMax", 0.0 ) );
		read_frame ( tree_child ( phys, node, L"m_Frame1" ), made.frame1 );
		read_frame ( tree_child ( phys, node, L"m_Frame2" ), made.frame2 );

	}

	return true;

}

const wchar_t* assets::body_bone_name ( const kv3_tree& phys, int32_t body ) {

	int32_t names = tree_child ( phys, phys.root, L"m_boneNames" );

	if ( names < 0 || body < 0 || body >= phys.items [ static_cast < size_t > ( names ) ].children.count ( ) )
		return nullptr;

	return phys.items [ static_cast < size_t > ( phys.items [ static_cast < size_t > ( names ) ].children [ static_cast < size_t > ( body ) ] ) ].text.get ( );

}

bool assets::frame_matrix ( const float* frame, float* out ) {

	bone_transform value;

	for ( int32_t k = 0; k < 3; k++ )
		value.position [ k ] = frame [ k ];

	for ( int32_t k = 0; k < 4; k++ )
		value.rotation [ k ] = frame [ 4 + k ];

	float length = math::sqrt ( value.rotation [ 0 ] * value.rotation [ 0 ] + value.rotation [ 1 ] * value.rotation [ 1 ] + value.rotation [ 2 ] * value.rotation [ 2 ] + value.rotation [ 3 ] * value.rotation [ 3 ] );

	if ( length < 0.5f || length > 1.5f )
		return false;

	transform_to_matrix ( value, out );

	return true;

}

bool assets::joint_anchor ( const editable_doc& doc, const kv3_tree& phys, const joint_info& joint, int32_t side, float* out ) {

	int32_t bone = skeleton_bone_index ( doc, body_bone_name ( phys, side == 0 ? joint.body1 : joint.body2 ) );
	float world [ 12 ];
	float frame [ 12 ];
	float placed [ 12 ];

	if ( bone < 0 || !bone_world ( doc, bone, world ) || !frame_matrix ( side == 0 ? joint.frame1 : joint.frame2, frame ) )
		return false;

	matrix_multiply ( world, frame, placed );
	out [ 0 ] = placed [ 3 ];
	out [ 1 ] = placed [ 7 ];
	out [ 2 ] = placed [ 11 ];

	return true;

}

bool assets::set_joint_limits ( kv3_tree& phys, int32_t index, float swing_max, float twist_min, float twist_max ) {

	int32_t list = joint_list ( phys );

	if ( list < 0 || index < 0 || index >= phys.items [ static_cast < size_t > ( list ) ].children.count ( ) )
		return false;

	int32_t node = phys.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( index ) ];
	int32_t swing = tree_child ( phys, node, L"m_SwingLimit" );
	int32_t twist = tree_child ( phys, node, L"m_TwistLimit" );

	if ( swing < 0 || twist < 0 )
		return false;

	tree_set_number ( phys, tree_child ( phys, swing, L"m_flMax" ), swing_max );
	tree_set_number ( phys, tree_child ( phys, twist, L"m_flMin" ), twist_min );
	tree_set_number ( phys, tree_child ( phys, twist, L"m_flMax" ), twist_max );
	tree_set_bool ( phys, tree_child ( phys, node, L"m_bEnableSwingLimit" ), true );
	tree_set_bool ( phys, tree_child ( phys, node, L"m_bEnableTwistLimit" ), true );

	return true;

}

bool assets::add_joint ( const editable_doc& doc, kv3_tree& phys, int32_t body1, int32_t body2 ) {

	int32_t list = joint_list ( phys );
	int32_t first = skeleton_bone_index ( doc, body_bone_name ( phys, body1 ) );
	int32_t second = skeleton_bone_index ( doc, body_bone_name ( phys, body2 ) );

	if ( list < 0 || phys.items [ static_cast < size_t > ( list ) ].children.empty ( ) || first < 0 || second < 0 || body1 == body2 )
		return false;

	float world1 [ 12 ];
	float world2 [ 12 ];
	float inverse [ 12 ];
	float relative [ 12 ];

	if ( !bone_world ( doc, first, world1 ) || !bone_world ( doc, second, world2 ) || !matrix_invert ( world1, inverse ) )
		return false;

	matrix_multiply ( inverse, world2, relative );

	bone_transform local;

	matrix_to_transform ( relative, local );

	int32_t made = tree_clone ( phys, phys.items [ static_cast < size_t > ( list ) ].children [ 0 ], phys, list, -1 );

	if ( made < 0 )
		return false;

	int32_t frame1 = tree_child ( phys, made, L"m_Frame1" );
	int32_t frame2 = tree_child ( phys, made, L"m_Frame2" );
	const double values1 [ 8 ] = { local.position [ 0 ], local.position [ 1 ], local.position [ 2 ], 1.0, local.rotation [ 0 ], local.rotation [ 1 ], local.rotation [ 2 ], local.rotation [ 3 ] };
	const double values2 [ 8 ] = { 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0 };

	tree_set_number ( phys, tree_child ( phys, made, L"m_nBody1" ), body1 );
	tree_set_number ( phys, tree_child ( phys, made, L"m_nBody2" ), body2 );

	for ( int32_t k = 0; frame1 >= 0 && k < 8 && k < phys.items [ static_cast < size_t > ( frame1 ) ].children.count ( ); k++ )
		tree_set_number ( phys, phys.items [ static_cast < size_t > ( frame1 ) ].children [ static_cast < size_t > ( k ) ], values1 [ k ] );

	for ( int32_t k = 0; frame2 >= 0 && k < 8 && k < phys.items [ static_cast < size_t > ( frame2 ) ].children.count ( ); k++ )
		tree_set_number ( phys, phys.items [ static_cast < size_t > ( frame2 ) ].children [ static_cast < size_t > ( k ) ], values2 [ k ] );

	return true;

}

bool assets::remove_joint ( kv3_tree& phys, int32_t index ) {

	int32_t list = joint_list ( phys );

	if ( list < 0 || index < 0 || index >= phys.items [ static_cast < size_t > ( list ) ].children.count ( ) )
		return false;

	tree_remove ( phys, phys.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( index ) ] );

	return true;

}