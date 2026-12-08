#include "assets/nm_motion/nm_motion.h"
#include "assets/kv3_edit/kv3_edit.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

bool assets::read_root_motion ( const kv3_tree& tree, int32_t part, nm_root_motion& out ) {

	out = nm_root_motion ( );

	int32_t root = tree_child ( tree, part, L"m_rootMotion" );
	int32_t transforms = root >= 0 ? tree_child ( tree, root, L"m_transforms" ) : -1;

	if ( transforms < 0 )
		return false;

	for ( int32_t frame : tree.items [ static_cast < size_t > ( transforms ) ].children ) {

		nm_transform& made = out.transforms.emplace ( );

		read_nm_transform ( tree, frame, made );

	}

	out.linear = static_cast < float > ( tree_number ( tree, root, L"m_flAverageLinearVelocity", 0.0 ) );
	out.angular = static_cast < float > ( tree_number ( tree, root, L"m_flAverageAngularVelocityRadians", 0.0 ) );
	read_nm_transform ( tree, tree_child ( tree, root, L"m_totalDelta" ), out.delta );

	return true;

}

void assets::root_motion_derived ( const base::list < nm_transform >& transforms, float duration, float& linear, float& angular, nm_transform& delta ) {

	linear = 0.0f;
	angular = 0.0f;
	delta = nm_transform ( );

	if ( transforms.empty ( ) )
		return;

	const nm_transform& last = transforms [ static_cast < size_t > ( transforms.count ( ) - 1 ) ];
	float distance = 0.0f;
	float turned = 0.0f;

	delta = last;

	for ( int32_t f = 1; f < transforms.count ( ); f++ ) {

		const nm_transform& a = transforms [ static_cast < size_t > ( f - 1 ) ];
		const nm_transform& b = transforms [ static_cast < size_t > ( f ) ];
		float d [ 3 ] = { b.translation [ 0 ] - a.translation [ 0 ], b.translation [ 1 ] - a.translation [ 1 ], b.translation [ 2 ] - a.translation [ 2 ] };

		auto yaw = [ ] ( const float* q ) {

			return math::atan2 ( 2.0f * ( q [ 3 ] * q [ 2 ] + q [ 0 ] * q [ 1 ] ), 1.0f - 2.0f * ( q [ 1 ] * q [ 1 ] + q [ 2 ] * q [ 2 ] ) );

		};

		float step = yaw ( b.rotation ) - yaw ( a.rotation );

		while ( step > math::pi )
			step -= 2.0f * math::pi;

		while ( step < -math::pi )
			step += 2.0f * math::pi;

		distance += math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );
		turned += math::abs ( step );

	}

	if ( duration > 0.0f ) {

		linear = distance / duration;
		angular = turned / duration;

	}

}

bool assets::write_root_motion ( kv3_tree& tree, int32_t part, const base::list < nm_transform >& transforms ) {

	int32_t root = tree_child ( tree, part, L"m_rootMotion" );
	int32_t list = root >= 0 ? tree_child ( tree, root, L"m_transforms" ) : -1;

	if ( list < 0 || tree.items [ static_cast < size_t > ( list ) ].children.count ( ) != transforms.count ( ) )
		return false;

	nm_root_motion before;
	float old_linear = 0.0f;
	float old_angular = 0.0f;
	nm_transform old_delta;
	float duration = static_cast < float > ( tree_number ( tree, part, L"m_flDuration", 0.0 ) );

	read_root_motion ( tree, part, before );
	root_motion_derived ( before.transforms, duration, old_linear, old_angular, old_delta );

	auto store = [ & ] ( int32_t node, const nm_transform& value ) {

		if ( node < 0 || tree.items [ static_cast < size_t > ( node ) ].children.count ( ) < 8 )
			return;

		float values [ 8 ] = { value.translation [ 0 ], value.translation [ 1 ], value.translation [ 2 ], value.scale, value.rotation [ 0 ], value.rotation [ 1 ], value.rotation [ 2 ], value.rotation [ 3 ] };

		for ( int32_t k = 0; k < 8; k++ ) {

			int32_t item = tree.items [ static_cast < size_t > ( node ) ].children [ static_cast < size_t > ( k ) ];

			if ( static_cast < float > ( tree.items [ static_cast < size_t > ( item ) ].real ) != values [ k ] )
				tree_set_number ( tree, item, static_cast < double > ( values [ k ] ) );

		}

	};

	for ( int32_t f = 0; f < transforms.count ( ); f++ )
		store ( tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( f ) ], transforms [ static_cast < size_t > ( f ) ] );

	float linear = 0.0f;
	float angular = 0.0f;
	nm_transform delta;

	root_motion_derived ( transforms, duration, linear, angular, delta );
	store ( tree_child ( tree, root, L"m_totalDelta" ), delta );

	if ( old_angular > 1e-6f )
		angular = before.angular * ( angular / old_angular );

	int32_t linear_item = tree_child ( tree, root, L"m_flAverageLinearVelocity" );
	int32_t angular_item = tree_child ( tree, root, L"m_flAverageAngularVelocityRadians" );

	if ( linear_item >= 0 && static_cast < float > ( tree.items [ static_cast < size_t > ( linear_item ) ].real ) != linear )
		tree_set_number ( tree, linear_item, static_cast < double > ( linear ) );

	if ( angular_item >= 0 && static_cast < float > ( tree.items [ static_cast < size_t > ( angular_item ) ].real ) != angular )
		tree_set_number ( tree, angular_item, static_cast < double > ( angular ) );

	return true;

}

bool assets::read_nm_events ( const kv3_tree& tree, int32_t part, base::list < nm_event >& out ) {

	out.clear ( );

	int32_t list = tree_child ( tree, part, L"m_events" );

	if ( list < 0 )
		return false;

	for ( int32_t node : tree.items [ static_cast < size_t > ( list ) ].children ) {

		nm_event& made = out.emplace ( );
		const wchar_t* kind = tree_string ( tree, node, L"_class" );
		const wchar_t* keys [ 5 ] = { L"m_ID", L"m_name", L"m_animEventClassName", L"m_tags", L"m_syncID" };

		made.node = node;
		made.kind = base::text ( kind ? kind : L"" );
		made.start = static_cast < float > ( tree_number ( tree, tree_child ( tree, node, L"m_flStartTime" ), L"m_flValue", 0.0 ) );
		made.duration = static_cast < float > ( tree_number ( tree, tree_child ( tree, node, L"m_flDuration" ), L"m_flValue", 0.0 ) );

		for ( const wchar_t* key : keys ) {

			const wchar_t* value = tree_string ( tree, node, key );

			if ( value && *value ) {

				made.label = base::text ( value );

				break;

			}

		}

	}

	return true;

}

bool assets::set_nm_event_time ( kv3_tree& tree, int32_t part, int32_t index, float start, float duration ) {

	int32_t list = tree_child ( tree, part, L"m_events" );

	if ( list < 0 || index < 0 || index >= tree.items [ static_cast < size_t > ( list ) ].children.count ( ) )
		return false;

	int32_t node = tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( index ) ];
	int32_t start_item = tree_child ( tree, tree_child ( tree, node, L"m_flStartTime" ), L"m_flValue" );
	int32_t duration_item = tree_child ( tree, tree_child ( tree, node, L"m_flDuration" ), L"m_flValue" );

	if ( start_item < 0 || duration_item < 0 )
		return false;

	tree_set_number ( tree, start_item, static_cast < double > ( start ) );
	tree_set_number ( tree, duration_item, static_cast < double > ( duration ) );

	return true;

}

int32_t assets::add_nm_event ( kv3_tree& tree, int32_t part, const wchar_t* id, float start, float duration ) {

	int32_t list = tree_child ( tree, part, L"m_events" );

	if ( list < 0 )
		list = tree_add ( tree, part, -1, kv3_kind::ARRAY, L"m_events" );

	int32_t node = tree_add ( tree, list, -1, kv3_kind::OBJECT, nullptr );

	tree_set_string ( tree, tree_add ( tree, node, -1, kv3_kind::STRING, L"_class" ), L"CNmIDEvent" );

	int32_t start_node = tree_add ( tree, node, -1, kv3_kind::OBJECT, L"m_flStartTime" );
	int32_t duration_node = tree_add ( tree, node, -1, kv3_kind::OBJECT, L"m_flDuration" );

	tree_set_number ( tree, tree_add ( tree, start_node, -1, kv3_kind::REAL, L"m_flValue" ), static_cast < double > ( start ) );
	tree_set_number ( tree, tree_add ( tree, duration_node, -1, kv3_kind::REAL, L"m_flValue" ), static_cast < double > ( duration ) );
	tree_set_string ( tree, tree_add ( tree, node, -1, kv3_kind::STRING, L"m_syncID" ), L"" );
	tree_set_string ( tree, tree_add ( tree, node, -1, kv3_kind::STRING, L"m_ID" ), id ? id : L"" );
	tree_set_string ( tree, tree_add ( tree, node, -1, kv3_kind::STRING, L"m_secondaryID" ), L"" );

	return tree.items [ static_cast < size_t > ( list ) ].children.count ( ) - 1;

}

bool assets::remove_nm_event ( kv3_tree& tree, int32_t part, int32_t index ) {

	int32_t list = tree_child ( tree, part, L"m_events" );

	if ( list < 0 || index < 0 || index >= tree.items [ static_cast < size_t > ( list ) ].children.count ( ) )
		return false;

	tree_remove ( tree, tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( index ) ] );

	return true;

}