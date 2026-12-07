#include "plugins/models/tools/hitbox/hitbox.h"
#include "base/math/math.h"
#include "base/writer/writer.h"

bool models::invert_affine ( const float* m, float* out ) {

	float a = m [ 0 ], b = m [ 4 ], c = m [ 8 ];
	float d = m [ 1 ], e = m [ 5 ], f = m [ 9 ];
	float g = m [ 2 ], h = m [ 6 ], k = m [ 10 ];
	float co0 = e * k - f * h;
	float co1 = f * g - d * k;
	float co2 = d * h - e * g;
	float det = a * co0 + b * co1 + c * co2;

	if ( math::abs ( det ) < 1e-12f )
		return false;

	float inv = 1.0f / det;
	float r [ 9 ] = { co0 * inv, ( c * h - b * k ) * inv, ( b * f - c * e ) * inv, co1 * inv, ( a * k - c * g ) * inv, ( c * d - a * f ) * inv, co2 * inv, ( b * g - a * h ) * inv, ( a * e - b * d ) * inv };

	for ( int32_t i = 0; i < 16; i++ )
		out [ i ] = 0.0f;

	for ( int32_t row = 0; row < 3; row++ )
		for ( int32_t col = 0; col < 3; col++ )
			out [ col * 4 + row ] = r [ row * 3 + col ];

	for ( int32_t row = 0; row < 3; row++ )
		out [ 12 + row ] = -( r [ row * 3 + 0 ] * m [ 12 ] + r [ row * 3 + 1 ] * m [ 13 ] + r [ row * 3 + 2 ] * m [ 14 ] );

	out [ 15 ] = 1.0f;

	return true;

}

void models::source_to_view ( const float* source, float* out ) {

	float x = source [ 0 ];
	float y = source [ 1 ];
	float z = source [ 2 ];

	out [ 0 ] = x;
	out [ 1 ] = z;
	out [ 2 ] = -y;

}

void models::view_to_source ( const float* view, float* out ) {

	float x = view [ 0 ];
	float y = view [ 1 ];
	float z = view [ 2 ];

	out [ 0 ] = x;
	out [ 1 ] = -z;
	out [ 2 ] = y;

}

int32_t models::dominant_bone ( const assets::model_vertex& vertex ) {

	int32_t best = 0;

	for ( int32_t k = 1; k < 4; k++ )
		if ( vertex.weights [ k ] > vertex.weights [ best ] )
			best = k;

	return vertex.weights [ best ] > 0.0f ? static_cast < int32_t > ( vertex.bones [ best ] ) : -1;

}

void models::fit_capsule ( const float* low, const float* high, float* a, float* b, float& radius ) {

	float extent [ 3 ] = { high [ 0 ] - low [ 0 ], high [ 1 ] - low [ 1 ], high [ 2 ] - low [ 2 ] };
	int32_t axis = extent [ 0 ] >= extent [ 1 ] && extent [ 0 ] >= extent [ 2 ] ? 0 : ( extent [ 1 ] >= extent [ 2 ] ? 1 : 2 );
	float across = 0.0f;

	for ( int32_t i = 0; i < 3; i++ )
		if ( i != axis )
			across = base::max ( across, extent [ i ] );

	radius = across * 0.5f;

	for ( int32_t i = 0; i < 3; i++ ) {

		a [ i ] = ( low [ i ] + high [ i ] ) * 0.5f;
		b [ i ] = a [ i ];

	}

	if ( extent [ axis ] > radius * 2.0f ) {

		a [ axis ] = low [ axis ] + radius;
		b [ axis ] = high [ axis ] - radius;

	}

}

bool models::editor::model_transform_physics ( int32_t row, const float* offset, float scale ) {

	if ( row < 0 || row >= model_outline.count ( ) || model_outline [ static_cast < size_t > ( row ) ].kind != assets::outline_kind::PHYSICS )
		return false;

	const assets::outline_item& item = model_outline [ static_cast < size_t > ( row ) ];

	if ( item.block < 0 || item.node < 0 )
		return false;

	assets::kv3_tree& tree = model.blocks [ static_cast < size_t > ( item.block ) ].tree;
	doc_history::doc_step step;

	step.block = item.block;
	step.before = tree;

	if ( !assets::transform_physics_part ( tree, item.node, offset, scale ) ) {

		tree = step.before;

		return false;

	}

	step.after = tree;
	step.label = base::text ( base::writer ( ).add ( L"Transform physics " ).add ( item.name.get ( ) ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}

bool models::editor::model_fit_hitbox ( int32_t row ) {

	if ( row < 0 || row >= model_outline.count ( ) || model_outline [ static_cast < size_t > ( row ) ].kind != assets::outline_kind::HITBOX )
		return false;

	const assets::outline_item& item = model_outline [ static_cast < size_t > ( row ) ];
	assets::kv3_tree& tree = model.blocks [ static_cast < size_t > ( item.block ) ].tree;
	int32_t bone = model_bone_index ( assets::tree_string ( tree, item.node, L"m_sBoneName" ) );
	float inverse [ 16 ] = { };

	if ( bone < 0 || !invert_affine ( model_mesh.bones [ static_cast < size_t > ( bone ) ].world, inverse ) )
		return false;

	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };
	int32_t used = 0;

	for ( int32_t pass = 0; pass < 2 && !used; pass++ ) {

		for ( const assets::model_vertex& vertex : model_mesh.vertices ) {

			bool touched = false;

			for ( int32_t k = 0; k < 4; k++ )
				touched = touched || ( vertex.bones [ k ] == bone && vertex.weights [ k ] > 0.0f );

			if ( model_mesh.skinned ? ( pass == 0 ? dominant_bone ( vertex ) != bone : !touched ) : bone != 0 )
				continue;

			float view [ 3 ] = { };
			float local [ 3 ] = { };

			stage::transform_point ( inverse, vertex.position, view );
			view_to_source ( view, local );

			for ( int32_t i = 0; i < 3; i++ ) {

				low [ i ] = base::min ( low [ i ], local [ i ] );
				high [ i ] = base::max ( high [ i ], local [ i ] );

			}

			used++;

		}

	}

	if ( !used )
		return false;

	float radius = static_cast < float > ( assets::tree_number ( tree, item.node, L"m_flShapeRadius", 0.0 ) );
	int32_t radius_item = assets::tree_child ( tree, item.node, L"m_flShapeRadius" );
	float first [ 3 ] = { low [ 0 ], low [ 1 ], low [ 2 ] };
	float second [ 3 ] = { high [ 0 ], high [ 1 ], high [ 2 ] };

	if ( radius > 0.0f )
		fit_capsule ( low, high, first, second, radius );

	doc_history::doc_step step;

	step.block = item.block;
	step.before = tree;
	step.label = base::text ( base::writer ( ).add ( L"Fit " ).add ( item.name.get ( ) ).text ( ) );

	const wchar_t* keys [ 2 ] = { L"m_vMinBounds", L"m_vMaxBounds" };
	const float* values [ 2 ] = { first, second };

	for ( int32_t v = 0; v < 2; v++ ) {

		int32_t list = assets::tree_child ( tree, item.node, keys [ v ] );

		for ( int32_t i = 0; list >= 0 && i < 3 && i < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); i++ )
			assets::tree_set_number ( tree, tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( i ) ], static_cast < double > ( values [ v ] [ i ] ) );

	}

	if ( radius > 0.0f && radius_item >= 0 )
		assets::tree_set_number ( tree, radius_item, static_cast < double > ( radius ) );

	step.after = tree;
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}