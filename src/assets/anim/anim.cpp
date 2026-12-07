#include "assets/anim/anim.h"
#include "assets/model/model.h"
#include "assets/source2/source2.h"
#include "assets/texture/texture.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

float assets::read_float_bits ( const uint8_t* bytes ) {

	uint32_t bits = read_u32 ( bytes );
	float value = 0.0f;

	for ( int32_t i = 0; i < 4; i++ )
		reinterpret_cast < uint8_t* > ( &value ) [ i ] = static_cast < uint8_t > ( bits >> ( i * 8 ) );

	return value;

}

void assets::read_packed_quaternion ( const uint8_t* bytes, float* out ) {

	int32_t i1 = bytes [ 0 ] + ( ( bytes [ 1 ] & 63 ) << 8 );
	int32_t i2 = bytes [ 2 ] + ( ( bytes [ 3 ] & 63 ) << 8 );
	int32_t i3 = bytes [ 4 ] + ( ( bytes [ 5 ] & 63 ) << 8 );
	float scale = 0.70710678f / 16384.0f;
	float x = bytes [ 1 ] & 64 ? scale * static_cast < float > ( i1 ) : scale * static_cast < float > ( i1 - 16384 );
	float y = bytes [ 3 ] & 64 ? scale * static_cast < float > ( i2 ) : scale * static_cast < float > ( i2 - 16384 );
	float z = bytes [ 5 ] & 64 ? scale * static_cast < float > ( i3 ) : scale * static_cast < float > ( i3 - 16384 );
	float rest = 1.0f - x * x - y * y - z * z;
	float w = math::sqrt ( rest > 0.0f ? rest : 0.0f );

	if ( bytes [ 5 ] & 128 )
		w = -w;

	bool first = ( bytes [ 1 ] & 128 ) != 0;
	bool second = ( bytes [ 3 ] & 128 ) != 0;

	if ( first && second ) {

		out [ 0 ] = y;
		out [ 1 ] = z;
		out [ 2 ] = w;
		out [ 3 ] = x;

	} else if ( first ) {

		out [ 0 ] = z;
		out [ 1 ] = w;
		out [ 2 ] = x;
		out [ 3 ] = y;

	} else if ( second ) {

		out [ 0 ] = w;
		out [ 1 ] = x;
		out [ 2 ] = y;
		out [ 3 ] = z;

	} else {

		out [ 0 ] = x;
		out [ 1 ] = y;
		out [ 2 ] = z;
		out [ 3 ] = w;

	}

}

bool assets::load_animations ( const uint8_t* data, uint64_t size, const model_mesh& model, anim_set& out ) {

	out = anim_set ( );

	uint64_t offset = 0;
	uint64_t length = 0;
	kv3_document animation;
	kv3_document group;

	if ( !find_resource_block ( data, size, "ANIM", offset, length ) || !parse_kv3 ( data + offset, length, animation ) )
		return false;

	if ( !find_resource_block ( data, size, "AGRP", offset, length ) || !parse_kv3 ( data + offset, length, group ) )
		return false;

	int32_t channels = kv3_child ( group, kv3_child ( group, 0, L"m_decodeKey" ), L"m_dataChannelArray" );

	for ( int32_t c = 0; c < kv3_count ( group, channels ); c++ ) {

		int32_t item = kv3_element ( group, channels, c );
		int32_t names = kv3_child ( group, item, L"m_szElementNameArray" );
		const wchar_t* variable = kv3_string ( group, item, L"m_szVariableName" );
		anim_channel& made = out.channels.emplace ( );

		made.kind = !base::compare_folded ( variable, L"Position" ) ? anim_channel_position : ( !base::compare_folded ( variable, L"Angle" ) ? anim_channel_angle : 0 );

		for ( int32_t e = 0; e < kv3_count ( group, names ); e++ ) {

			const wchar_t* name = kv3_string ( group, kv3_element ( group, names, e ), nullptr );
			int32_t bone = -1;

			for ( int32_t b = 0; b < model.bones.count ( ) && bone < 0; b++ ) {

				if ( !base::compare_folded ( model.bones [ static_cast < size_t > ( b ) ].name.get ( ), name ) )
					bone = b;

			}

			made.bones.push ( bone );

		}

	}

	int32_t decoders = kv3_child ( animation, 0, L"m_decoderArray" );

	for ( int32_t d = 0; d < kv3_count ( animation, decoders ); d++ )
		out.decoders.push ( base::text ( kv3_string ( animation, kv3_element ( animation, decoders, d ), L"m_szName" ) ) );

	int32_t segments = kv3_child ( animation, 0, L"m_segmentArray" );

	for ( int32_t s = 0; s < kv3_count ( animation, segments ); s++ ) {

		int32_t item = kv3_element ( animation, segments, s );
		const base::list < uint8_t >* container = kv3_blob ( animation, item, L"m_container" );
		anim_segment& made = out.segments.emplace ( );

		made.channel = static_cast < int32_t > ( kv3_integer ( animation, item, L"m_nLocalChannel", 0 ) );

		if ( container )
			made.container = *container;

	}

	int32_t clips = kv3_child ( animation, 0, L"m_animArray" );

	for ( int32_t a = 0; a < kv3_count ( animation, clips ); a++ ) {

		int32_t item = kv3_element ( animation, clips, a );
		int32_t clip_data = kv3_child ( animation, item, L"m_pData" );
		int32_t flags = kv3_child ( animation, item, L"m_flags" );
		int32_t blocks = kv3_child ( animation, clip_data, L"m_frameblockArray" );
		anim_clip& made = out.clips.emplace ( );

		made.name.set ( kv3_string ( animation, item, L"m_name" ) );
		made.fps = static_cast < float > ( kv3_real ( animation, item, L"fps", 30.0 ) );
		made.frames = base::max ( static_cast < int32_t > ( kv3_integer ( animation, clip_data, L"m_nFrames", 1 ) ), 1 );
		made.looping = kv3_integer ( animation, flags, L"m_bLooping", 0 ) != 0;
		made.delta = kv3_integer ( animation, flags, L"m_bDelta", 0 ) != 0;

		for ( int32_t b = 0; b < kv3_count ( animation, blocks ); b++ ) {

			int32_t block = kv3_element ( animation, blocks, b );
			int32_t indices = kv3_child ( animation, block, L"m_segmentIndexArray" );
			anim_block& piece = made.blocks.emplace ( );

			piece.start = static_cast < int32_t > ( kv3_integer ( animation, block, L"m_nStartFrame", 0 ) );
			piece.end = static_cast < int32_t > ( kv3_integer ( animation, block, L"m_nEndFrame", 0 ) );

			for ( int32_t k = 0; k < kv3_count ( animation, indices ); k++ )
				piece.segments.push ( static_cast < int32_t > ( kv3_integer ( animation, kv3_element ( animation, indices, k ), nullptr, -1 ) ) );

		}

	}

	return !out.clips.empty ( );

}

void assets::sample_clip ( const anim_set& set, const anim_clip& clip, int32_t frame, const model_mesh& model, base::list < bone_pose >& pose ) {

	pose.clear ( );

	for ( const model_bone& bone : model.bones ) {

		bone_pose& made = pose.emplace ( );

		for ( int32_t k = 0; k < 3; k++ )
			made.position [ k ] = bone.position [ k ];

		for ( int32_t k = 0; k < 4; k++ )
			made.rotation [ k ] = bone.rotation [ k ];

	}

	const anim_block* block = nullptr;

	for ( const anim_block& candidate : clip.blocks ) {

		if ( frame >= candidate.start && frame <= candidate.end )
			block = &candidate;

	}

	if ( !block )
		return;

	int32_t local = frame - block->start;

	for ( int32_t index : block->segments ) {

		if ( index < 0 || index >= set.segments.count ( ) )
			continue;

		const anim_segment& segment = set.segments [ static_cast < size_t > ( index ) ];

		if ( segment.channel < 0 || segment.channel >= set.channels.count ( ) || segment.container.count ( ) < 8 )
			continue;

		const anim_channel& channel = set.channels [ static_cast < size_t > ( segment.channel ) ];
		const uint8_t* bytes = segment.container.data ( );
		uint64_t size = static_cast < uint64_t > ( segment.container.count ( ) );
		int32_t decoder = static_cast < int16_t > ( read_u16 ( bytes ) );
		int32_t count = static_cast < int16_t > ( read_u16 ( bytes + 4 ) );
		uint64_t data_at = 8 + static_cast < uint64_t > ( count ) * 2;

		if ( decoder < 0 || decoder >= set.decoders.count ( ) || count <= 0 || data_at > size )
			continue;

		const wchar_t* name = set.decoders [ static_cast < size_t > ( decoder ) ].get ( );
		const uint8_t* values = bytes + data_at;
		uint64_t room = size - data_at;

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t element = static_cast < int16_t > ( read_u16 ( bytes + 8 + i * 2 ) );
			int32_t bone = element >= 0 && element < channel.bones.count ( ) ? channel.bones [ static_cast < size_t > ( element ) ] : -1;
			uint64_t frame_index = static_cast < uint64_t > ( local ) * static_cast < uint64_t > ( count ) + static_cast < uint64_t > ( i );
			float vector [ 3 ] = { };
			float quaternion [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
			bool have_vector = false;
			bool have_quaternion = false;

			if ( bone < 0 || bone >= pose.count ( ) )
				continue;

			if ( !base::compare_folded ( name, L"CCompressedStaticFullVector3" ) && static_cast < uint64_t > ( i ) * 12 + 12 <= room ) {

				for ( int32_t k = 0; k < 3; k++ )
					vector [ k ] = read_float_bits ( values + i * 12 + k * 4 );

				have_vector = true;

			} else if ( !base::compare_folded ( name, L"CCompressedFullVector3" ) && frame_index * 12 + 12 <= room ) {

				for ( int32_t k = 0; k < 3; k++ )
					vector [ k ] = read_float_bits ( values + frame_index * 12 + k * 4 );

				have_vector = true;

			} else if ( !base::compare_folded ( name, L"CCompressedStaticVector3" ) && static_cast < uint64_t > ( i ) * 6 + 6 <= room ) {

				for ( int32_t k = 0; k < 3; k++ )
					vector [ k ] = half_bits_to_float ( read_u16 ( values + i * 6 + k * 2 ) );

				have_vector = true;

			} else if ( !base::compare_folded ( name, L"CCompressedAnimVector3" ) && frame_index * 6 + 6 <= room ) {

				for ( int32_t k = 0; k < 3; k++ )
					vector [ k ] = half_bits_to_float ( read_u16 ( values + frame_index * 6 + k * 2 ) );

				have_vector = true;

			} else if ( !base::compare_folded ( name, L"CCompressedDeltaVector3" ) ) {

				uint64_t base_at = static_cast < uint64_t > ( i ) * 12;
				uint64_t delta_at = static_cast < uint64_t > ( count ) * 12 + frame_index * 6;

				if ( base_at + 12 <= room && delta_at + 6 <= room ) {

					for ( int32_t k = 0; k < 3; k++ )
						vector [ k ] = read_float_bits ( values + base_at + k * 4 ) + half_bits_to_float ( read_u16 ( values + delta_at + k * 2 ) );

					have_vector = true;

				}

			} else if ( !base::compare_folded ( name, L"CCompressedStaticQuaternion" ) && static_cast < uint64_t > ( i ) * 6 + 6 <= room ) {

				read_packed_quaternion ( values + i * 6, quaternion );
				have_quaternion = true;

			} else if ( !base::compare_folded ( name, L"CCompressedAnimQuaternion" ) && frame_index * 6 + 6 <= room ) {

				read_packed_quaternion ( values + frame_index * 6, quaternion );
				have_quaternion = true;

			} else if ( !base::compare_folded ( name, L"CCompressedFullQuaternion" ) && frame_index * 16 + 16 <= room ) {

				for ( int32_t k = 0; k < 4; k++ )
					quaternion [ k ] = read_float_bits ( values + frame_index * 16 + k * 4 );

				have_quaternion = true;

			}

			bone_pose& target = pose [ static_cast < size_t > ( bone ) ];

			if ( have_vector && channel.kind == anim_channel_position ) {

				target.position [ 0 ] = vector [ 0 ];
				target.position [ 1 ] = vector [ 2 ];
				target.position [ 2 ] = -vector [ 1 ];

			}

			if ( have_quaternion && channel.kind == anim_channel_angle ) {

				target.rotation [ 0 ] = quaternion [ 0 ];
				target.rotation [ 1 ] = quaternion [ 2 ];
				target.rotation [ 2 ] = -quaternion [ 1 ];
				target.rotation [ 3 ] = quaternion [ 3 ];

			}

		}

	}

}

void assets::pose_matrices ( const model_mesh& model, const base::list < bone_pose >& pose, base::list < float >& world ) {

	world.resize_raw ( static_cast < size_t > ( model.bones.count ( ) ) * 16 );

	for ( int32_t i = 0; i < model.bones.count ( ) && i < pose.count ( ); i++ ) {

		float local [ 16 ];
		int32_t parent = model.bones [ static_cast < size_t > ( i ) ].parent;
		float* out = world.data ( ) + static_cast < size_t > ( i ) * 16;

		quaternion_matrix ( pose [ static_cast < size_t > ( i ) ].rotation, pose [ static_cast < size_t > ( i ) ].position, local );

		if ( parent < 0 || parent >= i ) {

			for ( int32_t k = 0; k < 16; k++ )
				out [ k ] = local [ k ];

			continue;

		}

		const float* above = world.data ( ) + static_cast < size_t > ( parent ) * 16;

		for ( int32_t row = 0; row < 4; row++ ) {

			for ( int32_t column = 0; column < 4; column++ ) {

				float sum = 0.0f;

				for ( int32_t k = 0; k < 4; k++ )
					sum += local [ row * 4 + k ] * above [ k * 4 + column ];

				out [ row * 4 + column ] = sum;

			}

		}

	}

}

void assets::skin_vertices ( const model_mesh& model, const base::list < float >& world, base::list < float >& packed ) {

	int32_t bones = model.bones.count ( );
	base::list < float > skin;

	skin.resize_raw ( static_cast < size_t > ( bones ) * 16 );

	for ( int32_t b = 0; b < bones; b++ ) {

		const float* bind = model.bones [ static_cast < size_t > ( b ) ].world;
		const float* now = world.data ( ) + static_cast < size_t > ( b ) * 16;
		float inverse [ 16 ] = { };
		float* out = skin.data ( ) + static_cast < size_t > ( b ) * 16;

		for ( int32_t row = 0; row < 3; row++ ) {

			for ( int32_t column = 0; column < 3; column++ )
				inverse [ row * 4 + column ] = bind [ column * 4 + row ];

		}

		for ( int32_t column = 0; column < 3; column++ )
			inverse [ 12 + column ] = -( bind [ 12 ] * inverse [ column ] + bind [ 13 ] * inverse [ 4 + column ] + bind [ 14 ] * inverse [ 8 + column ] );

		inverse [ 15 ] = 1.0f;

		for ( int32_t row = 0; row < 4; row++ ) {

			for ( int32_t column = 0; column < 4; column++ ) {

				float sum = 0.0f;

				for ( int32_t k = 0; k < 4; k++ )
					sum += inverse [ row * 4 + k ] * now [ k * 4 + column ];

				out [ row * 4 + column ] = sum;

			}

		}

	}

	packed.resize_raw ( static_cast < size_t > ( model.vertices.count ( ) ) * 8 );

	for ( int32_t v = 0; v < model.vertices.count ( ); v++ ) {

		const model_vertex& vertex = model.vertices [ static_cast < size_t > ( v ) ];
		float position [ 3 ] = { };
		float normal [ 3 ] = { };
		float total = 0.0f;
		float* out = packed.data ( ) + static_cast < size_t > ( v ) * 8;

		for ( int32_t i = 0; i < 4; i++ ) {

			float weight = vertex.weights [ i ];
			int32_t bone = vertex.bones [ i ];

			if ( weight <= 0.0f || bone >= bones )
				continue;

			const float* m = skin.data ( ) + static_cast < size_t > ( bone ) * 16;

			for ( int32_t k = 0; k < 3; k++ ) {

				position [ k ] += weight * ( vertex.position [ 0 ] * m [ k ] + vertex.position [ 1 ] * m [ 4 + k ] + vertex.position [ 2 ] * m [ 8 + k ] + m [ 12 + k ] );
				normal [ k ] += weight * ( vertex.normal [ 0 ] * m [ k ] + vertex.normal [ 1 ] * m [ 4 + k ] + vertex.normal [ 2 ] * m [ 8 + k ] );

			}

			total += weight;

		}

		if ( total <= 0.0f || !bones ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				position [ k ] = vertex.position [ k ];
				normal [ k ] = vertex.normal [ k ];

			}

			total = 1.0f;

		}

		for ( int32_t k = 0; k < 3; k++ ) {

			out [ k ] = position [ k ] / total;
			out [ 3 + k ] = normal [ k ] / total;

		}

		out [ 6 ] = vertex.uv [ 0 ];
		out [ 7 ] = vertex.uv [ 1 ];

	}

}