#include "assets/retarget/retarget.h"
#include "assets/nm_layout/nm_layout.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

bool assets::same_bone_name ( const wchar_t* a, const wchar_t* b ) {

	if ( !a || !b )
		return false;

	return base::text_length ( a ) == base::text_length ( b ) && base::ends_with_folded ( a, b );

}

void assets::build_retarget_map ( const nm_skeleton& source, const nm_skeleton& target, retarget_map& out ) {

	out = retarget_map ( );

	for ( int32_t t = 0; t < target.bones.count ( ); t++ ) {

		int32_t found = -1;

		for ( int32_t s = 0; s < source.bones.count ( ) && found < 0; s++ )
			if ( same_bone_name ( source.bones [ static_cast < size_t > ( s ) ].get ( ), target.bones [ static_cast < size_t > ( t ) ].get ( ) ) )
				found = s;

		float scale = 1.0f;

		if ( found >= 0 && found < source.reference.count ( ) && t < target.reference.count ( ) ) {

			const float* a = source.reference [ static_cast < size_t > ( found ) ].translation;
			const float* b = target.reference [ static_cast < size_t > ( t ) ].translation;
			float from = math::sqrt ( a [ 0 ] * a [ 0 ] + a [ 1 ] * a [ 1 ] + a [ 2 ] * a [ 2 ] );
			float to = math::sqrt ( b [ 0 ] * b [ 0 ] + b [ 1 ] * b [ 1 ] + b [ 2 ] * b [ 2 ] );

			scale = from > 1e-5f ? to / from : 1.0f;

		}

		out.source.push ( found );
		out.scale.push ( scale );
		out.mapped += found >= 0 ? 1 : 0;

	}

}

bool assets::retarget_part ( const nm_clip_data& source, const nm_clip_data& target_template, const nm_skeleton& target_skeleton, const retarget_map& map, nm_clip_data& out ) {

	out = target_template;

	int32_t count = out.tracks.count ( );

	if ( map.source.count ( ) != count || source.frames <= 0 )
		return false;

	base::list < nm_transform > rest;
	base::list < nm_transform > poses;
	base::list < nm_transform > pose;

	if ( target_skeleton.reference.count ( ) == count ) {

		for ( const nm_transform& value : target_skeleton.reference )
			rest.push ( value );

	} else if ( !sample_nm_part ( target_template, 0, rest ) || rest.count ( ) != count )
		return false;

	for ( int32_t f = 0; f < source.frames; f++ ) {

		if ( !sample_nm_part ( source, f, pose ) )
			return false;

		for ( int32_t t = 0; t < count; t++ ) {

			int32_t s = map.source [ static_cast < size_t > ( t ) ];

			if ( s < 0 || s >= pose.count ( ) ) {

				poses.push ( rest [ static_cast < size_t > ( t ) ] );

				continue;

			}

			nm_transform value = pose [ static_cast < size_t > ( s ) ];
			float scale = map.scale [ static_cast < size_t > ( t ) ];

			for ( int32_t k = 0; k < 3; k++ )
				value.translation [ k ] *= scale;

			poses.push ( value );

		}

	}

	if ( !build_nm_part ( out, poses, source.frames ) )
		return false;

	out.duration = source.duration;

	return true;

}