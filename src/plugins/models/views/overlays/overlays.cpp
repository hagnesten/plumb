#include "plugins/models/views/overlays/overlays.h"
#include "plugins/models/views/viewport/viewport.h"
#include "plugins/models/tools/hitbox/hitbox.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

bool models::tree_vector ( const assets::kv3_tree& tree, int32_t node, const wchar_t* key, float* out ) {

	int32_t list = assets::tree_child ( tree, node, key );

	if ( list < 0 || tree.items [ static_cast < size_t > ( list ) ].children.count ( ) < 3 )
		return false;

	for ( int32_t i = 0; i < 3; i++ ) {

		const assets::kv3_item& part = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( i ) ] ) ];

		out [ i ] = static_cast < float > ( part.kind == assets::kv3_kind::REAL ? part.real : static_cast < double > ( part.integer ) );

	}

	return true;

}

void models::push_overlay_box ( base::list < float >& lines, const float* world, const float* low, const float* high, render::color tint ) {

	float corners [ 8 ] [ 3 ] = { };

	for ( int32_t c = 0; c < 8; c++ ) {

		float local [ 3 ] = { ( c & 1 ) ? high [ 0 ] : low [ 0 ], ( c & 2 ) ? high [ 1 ] : low [ 1 ], ( c & 4 ) ? high [ 2 ] : low [ 2 ] };

		stage::transform_point ( world, local, corners [ c ] );

	}

	for ( int32_t c = 0; c < 8; c++ ) {

		for ( int32_t bit = 1; bit < 8; bit <<= 1 ) {

			if ( !( c & bit ) )
				push_overlay_line ( lines, corners [ c ], corners [ c | bit ], tint );

		}

	}

}

void models::push_overlay_capsule ( base::list < float >& lines, const float* world, const float* a, const float* b, float radius, render::color tint ) {

	float axis [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
	float length = math::sqrt ( axis [ 0 ] * axis [ 0 ] + axis [ 1 ] * axis [ 1 ] + axis [ 2 ] * axis [ 2 ] );
	float dir [ 3 ] = { 0.0f, 0.0f, 1.0f };

	if ( length > 0.0001f )
		for ( int32_t i = 0; i < 3; i++ )
			dir [ i ] = axis [ i ] / length;

	float helper [ 3 ] = { math::abs ( dir [ 0 ] ) < 0.9f ? 1.0f : 0.0f, math::abs ( dir [ 0 ] ) < 0.9f ? 0.0f : 1.0f, 0.0f };
	float side [ 3 ] = { dir [ 1 ] * helper [ 2 ] - dir [ 2 ] * helper [ 1 ], dir [ 2 ] * helper [ 0 ] - dir [ 0 ] * helper [ 2 ], dir [ 0 ] * helper [ 1 ] - dir [ 1 ] * helper [ 0 ] };
	float side_length = math::sqrt ( side [ 0 ] * side [ 0 ] + side [ 1 ] * side [ 1 ] + side [ 2 ] * side [ 2 ] );

	for ( int32_t i = 0; i < 3; i++ )
		side [ i ] /= side_length > 0.0001f ? side_length : 1.0f;

	float up [ 3 ] = { dir [ 1 ] * side [ 2 ] - dir [ 2 ] * side [ 1 ], dir [ 2 ] * side [ 0 ] - dir [ 0 ] * side [ 2 ], dir [ 0 ] * side [ 1 ] - dir [ 1 ] * side [ 0 ] };
	const float* ends [ 2 ] = { a, b };

	for ( int32_t e = 0; e < 2; e++ ) {

		float previous [ 3 ] = { };

		for ( int32_t s = 0; s <= capsule_ring_segments; s++ ) {

			float sine = 0.0f;
			float cosine = 1.0f;
			float local [ 3 ] = { };
			float point [ 3 ] = { };

			math::sin_cos ( 6.2831853f * static_cast < float > ( s ) / static_cast < float > ( capsule_ring_segments ), sine, cosine );

			for ( int32_t i = 0; i < 3; i++ )
				local [ i ] = ends [ e ] [ i ] + ( side [ i ] * cosine + up [ i ] * sine ) * radius;

			stage::transform_point ( world, local, point );

			if ( s )
				push_overlay_line ( lines, previous, point, tint );

			for ( int32_t i = 0; i < 3; i++ )
				previous [ i ] = point [ i ];

		}

	}

	for ( int32_t k = 0; k < 4; k++ ) {

		float sine = 0.0f;
		float cosine = 1.0f;
		float from [ 3 ] = { };
		float to [ 3 ] = { };
		float start [ 3 ] = { };
		float end [ 3 ] = { };

		math::sin_cos ( 1.5707963f * static_cast < float > ( k ), sine, cosine );

		for ( int32_t i = 0; i < 3; i++ ) {

			start [ i ] = a [ i ] + ( side [ i ] * cosine + up [ i ] * sine ) * radius;
			end [ i ] = b [ i ] + ( side [ i ] * cosine + up [ i ] * sine ) * radius;

		}

		stage::transform_point ( world, start, from );
		stage::transform_point ( world, end, to );
		push_overlay_line ( lines, from, to, tint );

	}

	const float* across [ 2 ] = { side, up };

	for ( int32_t e = 0; e < 2; e++ ) {

		float outward = e ? 1.0f : -1.0f;

		for ( const float* plane : across ) {

			float previous [ 3 ] = { };

			for ( int32_t s = 0; s <= capsule_ring_segments / 2; s++ ) {

				float sine = 0.0f;
				float cosine = 1.0f;
				float local [ 3 ] = { };
				float point [ 3 ] = { };

				math::sin_cos ( 3.14159265f * static_cast < float > ( s ) / static_cast < float > ( capsule_ring_segments / 2 ) - 1.5707963f, sine, cosine );

				for ( int32_t i = 0; i < 3; i++ )
					local [ i ] = ends [ e ] [ i ] + ( plane [ i ] * sine + dir [ i ] * cosine * outward ) * radius;

				stage::transform_point ( world, local, point );

				if ( s )
					push_overlay_line ( lines, previous, point, tint );

				for ( int32_t i = 0; i < 3; i++ )
					previous [ i ] = point [ i ];

			}

		}

	}

}

void models::editor::build_hitbox_overlay ( ) {

	int32_t picked_set = -1;
	int32_t picked_box = -1;

	if ( outline_pick >= 0 && outline_pick < model_outline.count ( ) ) {

		const assets::outline_item& item = model_outline [ static_cast < size_t > ( outline_pick ) ];

		if ( item.kind == assets::outline_kind::HITBOX ) {

			picked_box = outline_pick;
			picked_set = item.parent;

		} else if ( item.kind == assets::outline_kind::HITBOX_SET )
			picked_set = outline_pick;

	}

	int32_t first_set = -1;

	for ( int32_t r = 0; r < model_outline.count ( ) && first_set < 0; r++ )
		if ( model_outline [ static_cast < size_t > ( r ) ].kind == assets::outline_kind::HITBOX_SET )
			first_set = r;

	int32_t shown_set = picked_set >= 0 ? picked_set : first_set;
	render::color faint = ink ( tone::NUMBER );
	render::color accent = ink ( tone::ACCENT );

	for ( int32_t r = 0; r < model_outline.count ( ); r++ ) {

		const assets::outline_item& item = model_outline [ static_cast < size_t > ( r ) ];

		if ( item.kind != assets::outline_kind::HITBOX || item.parent != shown_set || item.block < 0 || item.node < 0 )
			continue;

		const assets::kv3_tree& tree = model.blocks [ static_cast < size_t > ( item.block ) ].tree;
		float low [ 3 ] = { };
		float high [ 3 ] = { };
		const wchar_t* bone_name = assets::tree_string ( tree, item.node, L"m_sBoneName" );
		int32_t bone = model_bone_index ( bone_name );
		float identity [ 16 ] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
		const float* world = bone >= 0 ? model_mesh.bones [ static_cast < size_t > ( bone ) ].world : identity;
		float radius = static_cast < float > ( assets::tree_number ( tree, item.node, L"m_flShapeRadius", 0.0 ) );

		if ( !tree_vector ( tree, item.node, L"m_vMinBounds", low ) || !tree_vector ( tree, item.node, L"m_vMaxBounds", high ) )
			continue;

		render::color tint = r == picked_box ? accent : faint;
		float first [ 3 ] = { };
		float second [ 3 ] = { };

		source_to_view ( low, first );
		source_to_view ( high, second );

		if ( radius > 0.0f )
			push_overlay_capsule ( model_lines, world, first, second, radius, tint );
		else
			push_overlay_box ( model_lines, world, first, second, tint );

	}

}