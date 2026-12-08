#include "assets/anim_import/anim_import.h"
#include "assets/nm_layout/nm_layout.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "base/strings/strings.h"

bool assets::clip_to_smd_frames ( const nm_clip_data& part, base::list < float >& out ) {

	out.clear ( );

	base::list < nm_transform > pose;

	for ( int32_t f = 0; f < part.frames; f++ ) {

		if ( !sample_nm_part ( part, f, pose ) )
			return false;

		for ( const nm_transform& value : pose ) {

			float euler [ 3 ] = { };

			euler_from_quaternion_smd ( value.rotation, euler );

			for ( int32_t k = 0; k < 3; k++ )
				out.push ( value.translation [ k ] );

			for ( int32_t k = 0; k < 3; k++ )
				out.push ( euler [ k ] );

		}

	}

	return true;

}

bool assets::clip_poses ( const nm_clip_data& part, base::list < nm_transform >& out ) {

	out.clear ( );

	base::list < nm_transform > pose;

	for ( int32_t f = 0; f < part.frames; f++ ) {

		if ( !sample_nm_part ( part, f, pose ) )
			return false;

		for ( const nm_transform& value : pose )
			out.push ( value );

	}

	return true;

}

float assets::clip_step ( const nm_clip_data& part ) {

	return part.frames > 1 && part.duration > 0.0f ? part.duration / static_cast < float > ( part.frames - 1 ) : 1.0f / 30.0f;

}

int32_t assets::motion_to_clip ( const base::list < base::text >& names, const base::list < nm_transform >& poses, int32_t frames, const nm_skeleton& skeleton, const nm_clip_data& template_part, nm_clip_data& out ) {

	int32_t tracks = template_part.tracks.count ( );
	int32_t count = names.count ( );

	if ( frames <= 0 || count <= 0 || poses.count ( ) < frames * count || tracks <= 0 || skeleton.bones.count ( ) != tracks )
		return -1;

	base::list < int32_t > source;
	base::list < nm_transform > rest;
	int32_t matched = 0;

	if ( !sample_nm_part ( template_part, 0, rest ) || rest.count ( ) != tracks )
		return -1;

	for ( int32_t t = 0; t < tracks; t++ ) {

		int32_t found = -1;

		for ( int32_t b = 0; b < count && found < 0; b++ )
			if ( base::compare_folded ( names [ static_cast < size_t > ( b ) ].get ( ), skeleton.bones [ static_cast < size_t > ( t ) ].get ( ) ) == 0 )
				found = b;

		source.push ( found );
		matched += found >= 0 ? 1 : 0;

	}

	if ( !matched )
		return 0;

	base::list < nm_transform > made;

	for ( int32_t f = 0; f < frames; f++ )
		for ( int32_t t = 0; t < tracks; t++ ) {

			int32_t b = source [ static_cast < size_t > ( t ) ];

			made.push ( b >= 0 ? poses [ static_cast < size_t > ( f * count + b ) ] : rest [ static_cast < size_t > ( t ) ] );

		}

	out = template_part;

	if ( !build_nm_part ( out, made, frames ) )
		return -1;

	out.duration = clip_step ( template_part ) * static_cast < float > ( frames > 1 ? frames - 1 : 1 );

	return matched;

}

int32_t assets::smd_to_clip ( const smd_scene& scene, const nm_skeleton& skeleton, const nm_clip_data& template_part, nm_clip_data& out ) {

	int32_t tracks = template_part.tracks.count ( );

	if ( scene.frame_count <= 0 || tracks <= 0 || skeleton.bones.count ( ) != tracks )
		return -1;

	base::list < int32_t > source;
	base::list < nm_transform > rest;
	int32_t matched = 0;

	if ( !sample_nm_part ( template_part, 0, rest ) || rest.count ( ) != tracks )
		return -1;

	for ( int32_t t = 0; t < tracks; t++ ) {

		int32_t found = -1;

		for ( int32_t b = 0; b < scene.bones.count ( ) && found < 0; b++ )
			if ( base::compare_folded ( scene.bones [ static_cast < size_t > ( b ) ].name.get ( ), skeleton.bones [ static_cast < size_t > ( t ) ].get ( ) ) == 0 )
				found = b;

		source.push ( found );
		matched += found >= 0 ? 1 : 0;

	}

	if ( !matched )
		return 0;

	base::list < nm_transform > poses;
	int32_t bones = scene.bones.count ( );

	for ( int32_t f = 0; f < scene.frame_count; f++ )
		for ( int32_t t = 0; t < tracks; t++ ) {

			int32_t b = source [ static_cast < size_t > ( t ) ];
			nm_transform made = rest [ static_cast < size_t > ( t ) ];

			if ( b >= 0 ) {

				const float* value = scene.frames.data ( ) + static_cast < size_t > ( ( f * bones + b ) * 6 );
				float degrees [ 3 ] = { value [ 3 ] * 57.2957795f, value [ 4 ] * 57.2957795f, value [ 5 ] * 57.2957795f };

				for ( int32_t k = 0; k < 3; k++ )
					made.translation [ k ] = value [ k ];

				euler_to_quaternion ( degrees, made.rotation );

			}

			poses.push ( made );

		}

	out = template_part;

	if ( !build_nm_part ( out, poses, scene.frame_count ) )
		return -1;

	float step = template_part.frames > 1 && template_part.duration > 0.0f ? template_part.duration / static_cast < float > ( template_part.frames - 1 ) : 1.0f / 30.0f;

	out.duration = step * static_cast < float > ( scene.frame_count > 1 ? scene.frame_count - 1 : 1 );

	return matched;

}