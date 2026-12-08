#include "assets/ragdoll/ragdoll.h"
#include "assets/ik/ik.h"
#include "base/math/math.h"

int32_t assets::ragdoll_particle ( const ragdoll_state& state, int32_t bone ) {

	for ( int32_t i = 0; i < state.bones.count ( ); i++ )
		if ( state.bones [ static_cast < size_t > ( i ) ] == bone )
			return i;

	return -1;

}

bool assets::setup_ragdoll ( const model_mesh& mesh, const base::list < float >& world, const int32_t* pairs, int32_t pair_count, const float* swings, ragdoll_state& out ) {

	out = ragdoll_state ( );

	if ( world.count ( ) != mesh.bones.count ( ) * 16 )
		return false;

	auto add_bone = [ & ] ( int32_t bone ) {

		int32_t at = ragdoll_particle ( out, bone );

		if ( at >= 0 )
			return at;

		out.bones.push ( bone );

		for ( int32_t k = 0; k < 3; k++ ) {

			out.current.push ( world [ static_cast < size_t > ( bone * 16 + 12 + k ) ] );
			out.previous.push ( world [ static_cast < size_t > ( bone * 16 + 12 + k ) ] );

		}

		return out.bones.count ( ) - 1;

	};

	auto is_ancestor = [ & ] ( int32_t ancestor, int32_t bone ) {

		for ( int32_t at = mesh.bones [ static_cast < size_t > ( bone ) ].parent, guard = 0; at >= 0 && guard < 1024; at = mesh.bones [ static_cast < size_t > ( at ) ].parent, guard++ )
			if ( at == ancestor )
				return true;

		return false;

	};

	for ( int32_t i = 0; i < pair_count; i++ ) {

		int32_t a = pairs [ i * 2 ];
		int32_t b = pairs [ i * 2 + 1 ];

		if ( a < 0 || b < 0 || a >= mesh.bones.count ( ) || b >= mesh.bones.count ( ) || a == b )
			continue;

		if ( is_ancestor ( b, a ) ) {

			int32_t swap = a;

			a = b;
			b = swap;

		}

		ragdoll_link& link = out.links.emplace ( );

		link.parent = add_bone ( a );
		link.child = add_bone ( b );
		link.swing = swings ? swings [ i ] : 0.5f;

		const float* p = out.current.data ( ) + link.parent * 3;
		const float* c = out.current.data ( ) + link.child * 3;

		link.rest = math::sqrt ( ( c [ 0 ] - p [ 0 ] ) * ( c [ 0 ] - p [ 0 ] ) + ( c [ 1 ] - p [ 1 ] ) * ( c [ 1 ] - p [ 1 ] ) + ( c [ 2 ] - p [ 2 ] ) * ( c [ 2 ] - p [ 2 ] ) );

	}

	for ( ragdoll_link& link : out.links ) {

		for ( int32_t j = 0; j < out.links.count ( ); j++ )
			if ( out.links [ static_cast < size_t > ( j ) ].child == link.parent )
				link.above = out.links [ static_cast < size_t > ( j ) ].parent;

		if ( link.above >= 0 )
			link.bend = segment_angle ( out.current.data ( ) + link.above * 3, out.current.data ( ) + link.parent * 3, out.current.data ( ) + link.child * 3 );

	}

	out.ground = 1e30f;

	for ( const model_vertex& vertex : mesh.vertices )
		out.ground = base::min ( out.ground, vertex.position [ 1 ] );

	if ( mesh.vertices.empty ( ) )
		for ( int32_t i = 0; i < out.bones.count ( ); i++ )
			out.ground = base::min ( out.ground, out.current [ static_cast < size_t > ( i * 3 + 1 ) ] );

	if ( !out.bones.empty ( ) )
		out.previous [ 0 ] -= 0.6f;

	return !out.links.empty ( );

}

float assets::segment_angle ( const float* a, const float* b, const float* c ) {

	float u [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
	float v [ 3 ] = { c [ 0 ] - b [ 0 ], c [ 1 ] - b [ 1 ], c [ 2 ] - b [ 2 ] };
	float lu = math::sqrt ( u [ 0 ] * u [ 0 ] + u [ 1 ] * u [ 1 ] + u [ 2 ] * u [ 2 ] );
	float lv = math::sqrt ( v [ 0 ] * v [ 0 ] + v [ 1 ] * v [ 1 ] + v [ 2 ] * v [ 2 ] );

	if ( lu < 1e-6f || lv < 1e-6f )
		return 0.0f;

	float dot = ( u [ 0 ] * v [ 0 ] + u [ 1 ] * v [ 1 ] + u [ 2 ] * v [ 2 ] ) / ( lu * lv );

	return math::acos ( base::max ( -1.0f, base::min ( 1.0f, dot ) ) );

}

void assets::step_ragdoll ( ragdoll_state& state ) {

	int32_t count = state.bones.count ( );
	float pull = state.gravity * ragdoll_step * ragdoll_step;

	for ( int32_t i = 0; i < count; i++ ) {

		float* p = state.current.data ( ) + i * 3;
		float* q = state.previous.data ( ) + i * 3;

		for ( int32_t k = 0; k < 3; k++ ) {

			float velocity = ( p [ k ] - q [ k ] ) * 0.995f;

			q [ k ] = p [ k ];
			p [ k ] += velocity - ( k == 1 ? pull : 0.0f );

		}

	}

	for ( int32_t pass = 0; pass < ragdoll_iterations; pass++ ) {

		for ( const ragdoll_link& link : state.links ) {

			float* p = state.current.data ( ) + link.parent * 3;
			float* c = state.current.data ( ) + link.child * 3;

			if ( link.above >= 0 ) {

				const float* a = state.current.data ( ) + link.above * 3;
				float limit = link.bend + base::max ( link.swing, 0.15f );
				float angle = segment_angle ( a, p, c );

				if ( angle > limit ) {

					float axis [ 3 ];
					float turned = 0.0f;
					float along [ 3 ] = { p [ 0 ] - a [ 0 ], p [ 1 ] - a [ 1 ], p [ 2 ] - a [ 2 ] };
					float out_of [ 3 ] = { c [ 0 ] - p [ 0 ], c [ 1 ] - p [ 1 ], c [ 2 ] - p [ 2 ] };

					if ( arc_between ( along, out_of, axis, turned ) ) {

						float back [ 3 ];

						rotate_vector ( axis, limit - angle, out_of, back );

						for ( int32_t k = 0; k < 3; k++ )
							c [ k ] = p [ k ] + back [ k ];

					}

				}

			}

			float d [ 3 ] = { c [ 0 ] - p [ 0 ], c [ 1 ] - p [ 1 ], c [ 2 ] - p [ 2 ] };
			float length = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

			if ( length < 1e-6f )
				continue;

			float correction = ( length - link.rest ) / length * 0.5f;

			for ( int32_t k = 0; k < 3; k++ ) {

				p [ k ] += d [ k ] * correction;
				c [ k ] -= d [ k ] * correction;

			}

		}

		for ( int32_t i = 0; i < count; i++ ) {

			float* p = state.current.data ( ) + i * 3;

			if ( p [ 1 ] < state.ground ) {

				float* q = state.previous.data ( ) + i * 3;

				p [ 1 ] = state.ground;
				q [ 0 ] = p [ 0 ] - ( p [ 0 ] - q [ 0 ] ) * 0.5f;
				q [ 2 ] = p [ 2 ] - ( p [ 2 ] - q [ 2 ] ) * 0.5f;

			}

		}

	}

	state.steps++;

}

void assets::pose_ragdoll ( const model_mesh& mesh, const base::list < float >& start, const ragdoll_state& state, base::list < float >& out ) {

	out = start;

	if ( state.bones.empty ( ) )
		return;

	int32_t root = state.bones [ 0 ];
	float shift [ 3 ];

	for ( int32_t k = 0; k < 3; k++ )
		shift [ k ] = state.current [ static_cast < size_t > ( k ) ] - start [ static_cast < size_t > ( root * 16 + 12 + k ) ];

	for ( int32_t b = 0; b < mesh.bones.count ( ); b++ )
		for ( int32_t k = 0; k < 3; k++ )
			out [ static_cast < size_t > ( b * 16 + 12 + k ) ] += shift [ k ];

	base::list < int32_t > order;

	for ( int32_t i = 0; i < state.links.count ( ); i++ )
		order.push ( i );

	for ( int32_t i = 1; i < order.count ( ); i++ )
		for ( int32_t j = i; j > 0 && state.bones [ static_cast < size_t > ( state.links [ static_cast < size_t > ( order [ static_cast < size_t > ( j - 1 ) ] ) ].parent ) ] > state.bones [ static_cast < size_t > ( state.links [ static_cast < size_t > ( order [ static_cast < size_t > ( j ) ] ) ].parent ) ]; j-- ) {

			int32_t swap = order [ static_cast < size_t > ( j ) ];

			order [ static_cast < size_t > ( j ) ] = order [ static_cast < size_t > ( j - 1 ) ];
			order [ static_cast < size_t > ( j - 1 ) ] = swap;

		}

	base::list < int32_t > turned;

	for ( int32_t index : order ) {

		const ragdoll_link& link = state.links [ static_cast < size_t > ( index ) ];
		int32_t parent_bone = state.bones [ static_cast < size_t > ( link.parent ) ];
		int32_t child_bone = state.bones [ static_cast < size_t > ( link.child ) ];
		bool done = false;

		for ( int32_t bone : turned )
			done = done || bone == parent_bone;

		if ( done )
			continue;

		turned.push ( parent_bone );

		const float* pivot = out.data ( ) + parent_bone * 16 + 12;
		const float* tip = out.data ( ) + child_bone * 16 + 12;
		const float* target = state.current.data ( ) + link.child * 3;
		const float* base_point = state.current.data ( ) + link.parent * 3;
		float now [ 3 ] = { tip [ 0 ] - pivot [ 0 ], tip [ 1 ] - pivot [ 1 ], tip [ 2 ] - pivot [ 2 ] };
		float want [ 3 ] = { target [ 0 ] - base_point [ 0 ], target [ 1 ] - base_point [ 1 ], target [ 2 ] - base_point [ 2 ] };
		float axis [ 3 ];
		float angle = 0.0f;
		float center [ 3 ] = { pivot [ 0 ], pivot [ 1 ], pivot [ 2 ] };

		if ( arc_between ( now, want, axis, angle ) )
			rotate_subtree ( mesh, out, parent_bone, center, axis, angle );

	}

}

float assets::ragdoll_stretch ( const ragdoll_state& state ) {

	float worst = 0.0f;

	for ( const ragdoll_link& link : state.links ) {

		const float* p = state.current.data ( ) + link.parent * 3;
		const float* c = state.current.data ( ) + link.child * 3;
		float length = math::sqrt ( ( c [ 0 ] - p [ 0 ] ) * ( c [ 0 ] - p [ 0 ] ) + ( c [ 1 ] - p [ 1 ] ) * ( c [ 1 ] - p [ 1 ] ) + ( c [ 2 ] - p [ 2 ] ) * ( c [ 2 ] - p [ 2 ] ) );

		if ( link.rest > 1e-4f )
			worst = base::max ( worst, math::abs ( length - link.rest ) / link.rest );

	}

	return worst;

}