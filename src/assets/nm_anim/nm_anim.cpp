#include "assets/nm_anim/nm_anim.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

bool assets::read_nm_transform ( const kv3_tree& tree, int32_t node, nm_transform& out ) {

	if ( node < 0 || tree.items [ static_cast < size_t > ( node ) ].children.count ( ) < 8 )
		return false;

	float values [ 8 ] = { };

	for ( int32_t k = 0; k < 8; k++ ) {

		const kv3_item& part = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( node ) ].children [ static_cast < size_t > ( k ) ] ) ];

		values [ k ] = static_cast < float > ( part.kind == kv3_kind::REAL ? part.real : static_cast < double > ( part.integer ) );

	}

	for ( int32_t k = 0; k < 3; k++ )
		out.translation [ k ] = values [ k ];

	out.scale = values [ 3 ];

	for ( int32_t k = 0; k < 4; k++ )
		out.rotation [ k ] = values [ 4 + k ];

	return true;

}

bool assets::decode_nm_quaternion ( uint16_t a, uint16_t b, uint16_t c, float* out ) {

	int32_t largest = ( ( a >> 14 ) & 2 ) | ( ( b >> 15 ) & 1 );
	float small [ 3 ] = { static_cast < float > ( a & 0x7FFF ), static_cast < float > ( b & 0x7FFF ), static_cast < float > ( c & 0x7FFF ) };
	float sum = 0.0f;

	for ( int32_t k = 0; k < 3; k++ ) {

		small [ k ] = small [ k ] / 32767.0f * nm_quaternion_range + nm_quaternion_low;
		sum += small [ k ] * small [ k ];

	}

	float big = sum < 1.0f ? math::sqrt ( 1.0f - sum ) : 0.0f;
	int32_t next = 0;

	for ( int32_t k = 0; k < 4; k++ )
		out [ k ] = k == largest ? big : small [ next++ ];

	bool valid = sum <= 1.0001f;

	for ( int32_t k = 0; k < 3; k++ )
		valid = valid && math::abs ( small [ k ] ) <= big + 0.001f;

	return valid;

}

bool assets::load_nm_part ( const kv3_tree& tree, int32_t node, int32_t parent, int32_t depth, nm_clip& out ) {

	if ( node < 0 || depth > nm_secondary_depth )
		return false;

	int32_t index = out.parts.count ( );
	nm_clip_data& part = out.parts.emplace ( );
	const wchar_t* skeleton = tree_string ( tree, node, L"m_skeleton" );
	int32_t data = tree_child ( tree, node, L"m_compressedPoseData" );
	int32_t settings = tree_child ( tree, node, L"m_trackCompressionSettings" );
	int32_t offsets = tree_child ( tree, node, L"m_compressedPoseOffsets" );
	int32_t root = tree_child ( tree, node, L"m_rootMotion" );
	int32_t events = tree_child ( tree, node, L"m_events" );

	part.node = node;
	part.skeleton.set ( skeleton ? skeleton : L"" );
	part.frames = static_cast < int32_t > ( tree_number ( tree, node, L"m_nNumFrames", 0.0 ) );
	part.duration = static_cast < float > ( tree_number ( tree, node, L"m_flDuration", 0.0 ) );
	part.additive = tree_number ( tree, node, L"m_bIsAdditive", 0.0 ) > 0.5;
	part.parent = parent;

	if ( data >= 0 ) {

		const base::list < uint8_t >& blob = tree.items [ static_cast < size_t > ( data ) ].blob;

		for ( int32_t k = 0; k + 1 < blob.count ( ); k += 2 )
			part.data.push ( static_cast < uint16_t > ( blob [ static_cast < size_t > ( k ) ] | ( blob [ static_cast < size_t > ( k + 1 ) ] << 8 ) ) );

	}

	for ( int32_t k = 0; offsets >= 0 && k < tree.items [ static_cast < size_t > ( offsets ) ].children.count ( ); k++ )
		part.frame_offsets.push ( static_cast < int32_t > ( tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( offsets ) ].children [ static_cast < size_t > ( k ) ] ) ].integer ) );

	const wchar_t* range_keys [ 4 ] = { L"m_translationRangeX", L"m_translationRangeY", L"m_translationRangeZ", L"m_scaleRange" };

	for ( int32_t k = 0; settings >= 0 && k < tree.items [ static_cast < size_t > ( settings ) ].children.count ( ); k++ ) {

		int32_t setting = tree.items [ static_cast < size_t > ( settings ) ].children [ static_cast < size_t > ( k ) ];
		nm_track& track = part.tracks.emplace ( );
		int32_t constant = tree_child ( tree, setting, L"m_constantRotation" );

		for ( int32_t r = 0; r < 4; r++ ) {

			int32_t range = tree_child ( tree, setting, range_keys [ r ] );

			track.start [ r ] = static_cast < float > ( tree_number ( tree, range, L"m_flRangeStart", 0.0 ) );
			track.length [ r ] = static_cast < float > ( tree_number ( tree, range, L"m_flRangeLength", 0.0 ) );

		}

		for ( int32_t r = 0; constant >= 0 && r < 4 && r < tree.items [ static_cast < size_t > ( constant ) ].children.count ( ); r++ ) {

			const kv3_item& value = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( constant ) ].children [ static_cast < size_t > ( r ) ] ) ];

			track.constant_rotation [ r ] = static_cast < float > ( value.kind == kv3_kind::REAL ? value.real : static_cast < double > ( value.integer ) );

		}

		track.rotation_static = tree_number ( tree, setting, L"m_bIsRotationStatic", 1.0 ) > 0.5;
		track.translation_static = tree_number ( tree, setting, L"m_bIsTranslationStatic", 1.0 ) > 0.5;
		track.scale_static = tree_number ( tree, setting, L"m_bIsScaleStatic", 1.0 ) > 0.5;
		track.offset = static_cast < int32_t > ( tree_number ( tree, setting, L"m_nTrackReadOffset", 0.0 ) );

	}

	int32_t transforms = root >= 0 ? tree_child ( tree, root, L"m_transforms" ) : -1;

	for ( int32_t k = 0; transforms >= 0 && k < tree.items [ static_cast < size_t > ( transforms ) ].children.count ( ); k++ ) {

		nm_transform motion;

		if ( read_nm_transform ( tree, tree.items [ static_cast < size_t > ( transforms ) ].children [ static_cast < size_t > ( k ) ], motion ) ) {

			for ( int32_t i = 0; i < 3; i++ )
				out.parts [ static_cast < size_t > ( index ) ].root_motion.push ( motion.translation [ i ] );

		}

	}

	for ( int32_t k = 0; events >= 0 && k < tree.items [ static_cast < size_t > ( events ) ].children.count ( ); k++ ) {

		int32_t event = tree.items [ static_cast < size_t > ( events ) ].children [ static_cast < size_t > ( k ) ];
		const wchar_t* name = tree_string ( tree, event, L"m_name" );
		const wchar_t* id = tree_string ( tree, event, L"m_ID" );
		const wchar_t* kind = tree_string ( tree, event, L"_class" );

		out.parts [ static_cast < size_t > ( index ) ].events.push ( base::text ( name && *name ? name : ( id && *id ? id : ( kind ? kind : L"event" ) ) ) );

	}

	int32_t secondary = tree_child ( tree, node, L"m_secondaryAnimations" );

	for ( int32_t k = 0; secondary >= 0 && k < tree.items [ static_cast < size_t > ( secondary ) ].children.count ( ); k++ )
		load_nm_part ( tree, tree.items [ static_cast < size_t > ( secondary ) ].children [ static_cast < size_t > ( k ) ], index, depth + 1, out );

	return true;

}

bool assets::load_nm_clip ( const uint8_t* data, uint64_t size, nm_clip& out ) {

	out = nm_clip ( );

	editable_doc doc;

	if ( !load_editable_doc ( data, size, doc ) )
		return false;

	int32_t block = editable_doc_block ( doc, "DATA" );

	if ( block < 0 || !doc.blocks [ static_cast < size_t > ( block ) ].structured || doc.blocks [ static_cast < size_t > ( block ) ].tree.root < 0 )
		return false;

	const kv3_tree& tree = doc.blocks [ static_cast < size_t > ( block ) ].tree;

	return load_nm_part ( tree, tree.root, -1, 0, out ) && !out.parts.empty ( );

}

bool assets::load_nm_skeleton ( const uint8_t* data, uint64_t size, nm_skeleton& out ) {

	out = nm_skeleton ( );

	editable_doc doc;

	if ( !load_editable_doc ( data, size, doc ) )
		return false;

	int32_t block = editable_doc_block ( doc, "DATA" );

	if ( block < 0 || !doc.blocks [ static_cast < size_t > ( block ) ].structured || doc.blocks [ static_cast < size_t > ( block ) ].tree.root < 0 )
		return false;

	const kv3_tree& tree = doc.blocks [ static_cast < size_t > ( block ) ].tree;
	int32_t root = tree.root;
	const wchar_t* id = tree_string ( tree, root, L"m_ID" );
	int32_t bones = tree_child ( tree, root, L"m_boneIDs" );
	int32_t parents = tree_child ( tree, root, L"m_parentIndices" );
	int32_t pose = tree_child ( tree, root, L"m_parentSpaceReferencePose" );
	int32_t secondary = tree_child ( tree, root, L"m_secondarySkeletons" );

	out.id.set ( id ? id : L"" );

	for ( int32_t k = 0; bones >= 0 && k < tree.items [ static_cast < size_t > ( bones ) ].children.count ( ); k++ )
		out.bones.push ( tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( bones ) ].children [ static_cast < size_t > ( k ) ] ) ].text );

	for ( int32_t k = 0; parents >= 0 && k < tree.items [ static_cast < size_t > ( parents ) ].children.count ( ); k++ )
		out.parents.push ( static_cast < int32_t > ( tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( parents ) ].children [ static_cast < size_t > ( k ) ] ) ].integer ) );

	for ( int32_t k = 0; pose >= 0 && k < tree.items [ static_cast < size_t > ( pose ) ].children.count ( ); k++ ) {

		nm_transform made;

		read_nm_transform ( tree, tree.items [ static_cast < size_t > ( pose ) ].children [ static_cast < size_t > ( k ) ], made );
		out.reference.push ( made );

	}

	for ( int32_t k = 0; secondary >= 0 && k < tree.items [ static_cast < size_t > ( secondary ) ].children.count ( ); k++ ) {

		int32_t item = tree.items [ static_cast < size_t > ( secondary ) ].children [ static_cast < size_t > ( k ) ];
		const wchar_t* path = tree_string ( tree, item, L"m_skeleton" );
		const wchar_t* bone = tree_string ( tree, item, L"m_attachToBoneID" );

		out.secondary_skeletons.push ( base::text ( path ? path : L"" ) );
		out.secondary_bones.push ( base::text ( bone ? bone : L"" ) );

	}

	return !out.bones.empty ( ) && out.bones.count ( ) == out.parents.count ( );

}

void assets::encode_nm_quaternion ( const float* rotation, uint16_t* out ) {

	float q [ 4 ] = { rotation [ 0 ], rotation [ 1 ], rotation [ 2 ], rotation [ 3 ] };
	float length = math::sqrt ( q [ 0 ] * q [ 0 ] + q [ 1 ] * q [ 1 ] + q [ 2 ] * q [ 2 ] + q [ 3 ] * q [ 3 ] );
	int32_t largest = 0;

	for ( int32_t k = 0; k < 4; k++ )
		q [ k ] = length > 0.0f ? q [ k ] / length : ( k == 3 ? 1.0f : 0.0f );

	for ( int32_t k = 1; k < 4; k++ )
		if ( math::abs ( q [ k ] ) >= math::abs ( q [ largest ] ) )
			largest = k;

	if ( q [ largest ] < 0.0f )
		for ( int32_t k = 0; k < 4; k++ )
			q [ k ] = -q [ k ];

	uint16_t small [ 3 ] = { };
	int32_t next = 0;

	for ( int32_t k = 0; k < 4; k++ ) {

		if ( k == largest )
			continue;

		float scaled = ( q [ k ] - nm_quaternion_low ) / nm_quaternion_range * 32767.0f + 0.5f;

		small [ next++ ] = static_cast < uint16_t > ( base::clamp ( scaled, 0.0f, 32767.0f ) );

	}

	out [ 0 ] = static_cast < uint16_t > ( small [ 0 ] | ( ( largest >> 1 ) & 1 ) << 15 );
	out [ 1 ] = static_cast < uint16_t > ( small [ 1 ] | ( largest & 1 ) << 15 );
	out [ 2 ] = small [ 2 ];

}

uint16_t assets::quantize_nm ( float value, float start, float length ) {

	if ( length <= 0.0f )
		return 0;

	float scaled = ( value - start ) / length * 65535.0f + 0.5f;

	return static_cast < uint16_t > ( base::clamp ( scaled, 0.0f, 65535.0f ) );

}

bool assets::encode_nm_part ( nm_clip_data& part, int32_t frame, const base::list < nm_transform >& pose ) {

	if ( frame < 0 || frame >= part.frames || pose.count ( ) < part.tracks.count ( ) )
		return false;

	int64_t base_at = frame < part.frame_offsets.count ( ) ? part.frame_offsets [ static_cast < size_t > ( frame ) ] : 0;

	for ( int32_t t = 0; t < part.tracks.count ( ); t++ ) {

		const nm_track& track = part.tracks [ static_cast < size_t > ( t ) ];
		const nm_transform& value = pose [ static_cast < size_t > ( t ) ];
		int64_t at = base_at + track.offset;
		uint16_t packed [ 7 ] = { };
		int32_t count = 0;

		if ( !track.rotation_static ) {

			encode_nm_quaternion ( value.rotation, packed );
			count = 3;

		}

		if ( !track.translation_static )
			for ( int32_t k = 0; k < 3; k++ )
				packed [ count++ ] = quantize_nm ( value.translation [ k ], track.start [ k ], track.length [ k ] );

		if ( !track.scale_static )
			packed [ count++ ] = quantize_nm ( value.scale, track.start [ 3 ], track.length [ 3 ] );

		if ( at < 0 || at + count > part.data.count ( ) )
			return false;

		for ( int32_t k = 0; k < count; k++ )
			part.data [ static_cast < size_t > ( at + k ) ] = packed [ k ];

	}

	return true;

}

void assets::store_nm_part ( kv3_tree& tree, const nm_clip_data& part ) {

	int32_t data = tree_child ( tree, part.node, L"m_compressedPoseData" );

	if ( data >= 0 ) {

		base::list < uint8_t >& blob = tree.items [ static_cast < size_t > ( data ) ].blob;

		blob.clear ( );

		for ( uint16_t value : part.data ) {

			blob.push ( static_cast < uint8_t > ( value ) );
			blob.push ( static_cast < uint8_t > ( value >> 8 ) );

		}

	}

	int32_t offsets = tree_child ( tree, part.node, L"m_compressedPoseOffsets" );
	int32_t frame_count = tree_child ( tree, part.node, L"m_nNumFrames" );
	int32_t duration = tree_child ( tree, part.node, L"m_flDuration" );

	if ( frame_count >= 0 && static_cast < int32_t > ( tree_number ( tree, part.node, L"m_nNumFrames", 0.0 ) ) != part.frames )
		tree_set_number ( tree, frame_count, part.frames );

	if ( duration >= 0 && static_cast < float > ( tree_number ( tree, part.node, L"m_flDuration", 0.0 ) ) != part.duration )
		tree_set_number ( tree, duration, static_cast < double > ( part.duration ) );

	while ( offsets >= 0 && tree.items [ static_cast < size_t > ( offsets ) ].children.count ( ) > part.frame_offsets.count ( ) && tree.items [ static_cast < size_t > ( offsets ) ].children.count ( ) > 0 )
		tree_remove ( tree, tree.items [ static_cast < size_t > ( offsets ) ].children [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( offsets ) ].children.count ( ) - 1 ) ] );

	while ( offsets >= 0 && tree.items [ static_cast < size_t > ( offsets ) ].children.count ( ) < part.frame_offsets.count ( ) && tree.items [ static_cast < size_t > ( offsets ) ].children.count ( ) > 0 )
		tree_clone ( tree, tree.items [ static_cast < size_t > ( offsets ) ].children [ 0 ], tree, offsets, -1 );

	int32_t root_motion = tree_child ( tree, part.node, L"m_rootMotion" );
	int32_t root_frames = tree_child ( tree, root_motion, L"m_nNumFrames" );
	int32_t root_transforms = tree_child ( tree, root_motion, L"m_transforms" );

	if ( root_frames >= 0 && static_cast < int32_t > ( tree_number ( tree, root_motion, L"m_nNumFrames", 0.0 ) ) != part.frames ) {

		int32_t old_frames = static_cast < int32_t > ( tree_number ( tree, root_motion, L"m_nNumFrames", 0.0 ) );

		tree_set_number ( tree, root_frames, part.frames );

		if ( root_transforms >= 0 && tree.items [ static_cast < size_t > ( root_transforms ) ].children.count ( ) == old_frames && old_frames > 1 ) {

			while ( tree.items [ static_cast < size_t > ( root_transforms ) ].children.count ( ) > part.frames && tree.items [ static_cast < size_t > ( root_transforms ) ].children.count ( ) > 1 )
				tree_remove ( tree, tree.items [ static_cast < size_t > ( root_transforms ) ].children [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( root_transforms ) ].children.count ( ) - 1 ) ] );

			while ( tree.items [ static_cast < size_t > ( root_transforms ) ].children.count ( ) < part.frames )
				tree_clone ( tree, tree.items [ static_cast < size_t > ( root_transforms ) ].children [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( root_transforms ) ].children.count ( ) - 1 ) ], tree, root_transforms, -1 );

		}

	}

	for ( int32_t f = 0; offsets >= 0 && f < part.frame_offsets.count ( ) && f < tree.items [ static_cast < size_t > ( offsets ) ].children.count ( ); f++ ) {

		int32_t item = tree.items [ static_cast < size_t > ( offsets ) ].children [ static_cast < size_t > ( f ) ];

		if ( tree.items [ static_cast < size_t > ( item ) ].integer != part.frame_offsets [ static_cast < size_t > ( f ) ] )
			tree_set_number ( tree, item, part.frame_offsets [ static_cast < size_t > ( f ) ] );

	}

	int32_t settings = tree_child ( tree, part.node, L"m_trackCompressionSettings" );

	for ( int32_t t = 0; settings >= 0 && t < part.tracks.count ( ) && t < tree.items [ static_cast < size_t > ( settings ) ].children.count ( ); t++ ) {

		const nm_track& track = part.tracks [ static_cast < size_t > ( t ) ];
		int32_t setting = tree.items [ static_cast < size_t > ( settings ) ].children [ static_cast < size_t > ( t ) ];
		int32_t constant = tree_child ( tree, setting, L"m_constantRotation" );

		for ( int32_t k = 0; constant >= 0 && k < 4 && k < tree.items [ static_cast < size_t > ( constant ) ].children.count ( ); k++ ) {

			int32_t item = tree.items [ static_cast < size_t > ( constant ) ].children [ static_cast < size_t > ( k ) ];
			double stored = tree.items [ static_cast < size_t > ( item ) ].kind == kv3_kind::REAL ? tree.items [ static_cast < size_t > ( item ) ].real : static_cast < double > ( tree.items [ static_cast < size_t > ( item ) ].integer );

			if ( math::abs ( static_cast < float > ( stored ) - track.constant_rotation [ k ] ) > 1e-7f )
				tree_set_number ( tree, item, static_cast < double > ( track.constant_rotation [ k ] ) );

		}

		const wchar_t* flag_keys [ 3 ] = { L"m_bIsRotationStatic", L"m_bIsTranslationStatic", L"m_bIsScaleStatic" };
		const bool flags [ 3 ] = { track.rotation_static, track.translation_static, track.scale_static };

		for ( int32_t f = 0; f < 3; f++ ) {

			int32_t item = tree_child ( tree, setting, flag_keys [ f ] );

			if ( item >= 0 && ( tree_number ( tree, setting, flag_keys [ f ], 1.0 ) > 0.5 ) != flags [ f ] )
				tree_set_bool ( tree, item, flags [ f ] );

		}

		int32_t read_offset = tree_child ( tree, setting, L"m_nTrackReadOffset" );

		if ( read_offset >= 0 && static_cast < int32_t > ( tree_number ( tree, setting, L"m_nTrackReadOffset", 0.0 ) ) != track.offset )
			tree_set_number ( tree, read_offset, track.offset );

		const wchar_t* range_keys [ 3 ] = { L"m_translationRangeX", L"m_translationRangeY", L"m_translationRangeZ" };

		for ( int32_t r = 0; r < 3; r++ ) {

			int32_t range = tree_child ( tree, setting, range_keys [ r ] );
			int32_t start = tree_child ( tree, range, L"m_flRangeStart" );
			int32_t length = tree_child ( tree, range, L"m_flRangeLength" );

			if ( start >= 0 && static_cast < float > ( tree_number ( tree, range, L"m_flRangeStart", 0.0 ) ) != track.start [ r ] )
				tree_set_number ( tree, start, static_cast < double > ( track.start [ r ] ) );

			if ( length >= 0 && static_cast < float > ( tree_number ( tree, range, L"m_flRangeLength", 0.0 ) ) != track.length [ r ] )
				tree_set_number ( tree, length, static_cast < double > ( track.length [ r ] ) );

		}

	}

}

bool assets::sample_nm_part ( const nm_clip_data& part, int32_t frame, base::list < nm_transform >& out, nm_sample_check* check ) {

	out.clear ( );

	int32_t clamped = base::clamp ( frame, 0, base::max ( part.frames - 1, 0 ) );
	int64_t base_at = clamped < part.frame_offsets.count ( ) ? part.frame_offsets [ static_cast < size_t > ( clamped ) ] : 0;
	bool ok = true;

	for ( const nm_track& track : part.tracks ) {

		nm_transform& made = out.emplace ( );
		int64_t at = base_at + track.offset;

		auto read = [ & ] ( int32_t count, uint16_t* values ) {

			if ( check )
				check->reads++;

			if ( at < 0 || at + count > part.data.count ( ) ) {

				ok = false;

				if ( check )
					check->bad_reads++;

				return false;

			}

			for ( int32_t k = 0; k < count; k++ )
				values [ k ] = part.data [ static_cast < size_t > ( at + k ) ];

			at += count;

			return true;

		};

		if ( track.rotation_static ) {

			for ( int32_t k = 0; k < 4; k++ )
				made.rotation [ k ] = track.constant_rotation [ k ];

		} else {

			uint16_t values [ 3 ] = { };

			if ( read ( 3, values ) ) {

				bool valid = decode_nm_quaternion ( values [ 0 ], values [ 1 ], values [ 2 ], made.rotation );

				if ( check ) {

					check->rotations++;
					check->bad_rotations += valid ? 0 : 1;

				}

			}

		}

		if ( track.translation_static ) {

			for ( int32_t k = 0; k < 3; k++ )
				made.translation [ k ] = track.start [ k ];

		} else {

			uint16_t values [ 3 ] = { };

			if ( read ( 3, values ) )
				for ( int32_t k = 0; k < 3; k++ )
					made.translation [ k ] = track.start [ k ] + static_cast < float > ( values [ k ] ) / 65535.0f * track.length [ k ];

		}

		if ( track.scale_static )
			made.scale = track.start [ 3 ];
		else {

			uint16_t value = 0;

			if ( read ( 1, &value ) )
				made.scale = track.start [ 3 ] + static_cast < float > ( value ) / 65535.0f * track.length [ 3 ];

		}

	}

	return ok;

}