#include "assets/nm_blend/nm_blend.h"
#include "assets/nm_layout/nm_layout.h"
#include "assets/keys/keys.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

bool assets::subtree_mask ( const nm_skeleton& skeleton, const wchar_t* root, base::list < float >& out ) {

	out.clear ( );

	int32_t count = skeleton.bones.count ( );
	int32_t top = -1;

	for ( int32_t b = 0; b < count && root && *root; b++ )
		if ( base::compare_folded ( skeleton.bones [ static_cast < size_t > ( b ) ].get ( ), root ) == 0 )
			top = b;

	for ( int32_t b = 0; b < count; b++ ) {

		bool inside = !root || !*root;

		for ( int32_t at = b; !inside && at >= 0 && at < count; ) {

			inside = at == top;

			int32_t parent = skeleton.parents [ static_cast < size_t > ( at ) ];

			if ( parent >= at )
				break;

			at = parent;

		}

		out.push ( inside ? 1.0f : 0.0f );

	}

	return !root || !*root || top >= 0;

}

int32_t assets::blend_source_frame ( int32_t frame, int32_t frames, int32_t other_frames ) {

	if ( other_frames <= 1 || frames <= 1 )
		return 0;

	float share = static_cast < float > ( frame ) / static_cast < float > ( frames - 1 );

	return base::clamp ( static_cast < int32_t > ( math::floor ( share * static_cast < float > ( other_frames - 1 ) + 0.5f ) ), 0, other_frames - 1 );

}

bool assets::blend_parts ( const nm_clip_data& a, const nm_clip_data& b, float weight, const base::list < float >& mask, blend_mode mode, nm_clip_data& out ) {

	int32_t count = a.tracks.count ( );

	if ( b.tracks.count ( ) != count || a.frames <= 0 || b.frames <= 0 || ( !mask.empty ( ) && mask.count ( ) != count ) )
		return false;

	base::list < nm_transform > poses;
	base::list < nm_transform > pose_a;
	base::list < nm_transform > pose_b;
	base::list < nm_transform > base_b;

	if ( mode == blend_mode::ADDITIVE && !sample_nm_part ( b, 0, base_b ) )
		return false;

	for ( int32_t f = 0; f < a.frames; f++ ) {

		if ( !sample_nm_part ( a, f, pose_a ) || !sample_nm_part ( b, blend_source_frame ( f, a.frames, b.frames ), pose_b ) )
			return false;

		for ( int32_t t = 0; t < count; t++ ) {

			const nm_transform& left = pose_a [ static_cast < size_t > ( t ) ];
			const nm_transform& right = pose_b [ static_cast < size_t > ( t ) ];
			float w = weight * ( mask.empty ( ) ? 1.0f : mask [ static_cast < size_t > ( t ) ] );
			nm_transform made = left;

			if ( mode == blend_mode::OVERRIDE ) {

				slerp ( left.rotation, right.rotation, w, made.rotation );

				for ( int32_t k = 0; k < 3; k++ )
					made.translation [ k ] = left.translation [ k ] + ( right.translation [ k ] - left.translation [ k ] ) * w;

				made.scale = left.scale + ( right.scale - left.scale ) * w;

			} else {

				const nm_transform& rest = base_b [ static_cast < size_t > ( t ) ];
				float inverse [ 4 ] = { -rest.rotation [ 0 ], -rest.rotation [ 1 ], -rest.rotation [ 2 ], rest.rotation [ 3 ] };
				float change [ 4 ] = { };
				float none [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
				float partial [ 4 ] = { };

				quaternion_multiply ( inverse, right.rotation, change );
				slerp ( none, change, w, partial );
				quaternion_multiply ( left.rotation, partial, made.rotation );

				for ( int32_t k = 0; k < 3; k++ )
					made.translation [ k ] = left.translation [ k ] + ( right.translation [ k ] - rest.translation [ k ] ) * w;

			}

			poses.push ( made );

		}

	}

	out = a;

	if ( !build_nm_part ( out, poses, a.frames ) )
		return false;

	out.duration = a.duration;

	return true;

}