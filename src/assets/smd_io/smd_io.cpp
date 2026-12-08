#include "assets/smd_io/smd_io.h"
#include "assets/obj_io/obj_io.h"
#include "base/scan/scan.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void assets::view_to_smd ( const float* view, float* out ) {

	float x = view [ 0 ];
	float y = view [ 1 ];
	float z = view [ 2 ];

	out [ 0 ] = x;
	out [ 1 ] = -z;
	out [ 2 ] = y;

}

void assets::smd_to_view ( const float* source, float* out ) {

	float x = source [ 0 ];
	float y = source [ 1 ];
	float z = source [ 2 ];

	out [ 0 ] = x;
	out [ 1 ] = z;
	out [ 2 ] = -y;

}

void assets::smd_euler_matrix ( const float* euler, float* out ) {

	float sx = math::sin ( euler [ 0 ] ), cx = math::cos ( euler [ 0 ] );
	float sy = math::sin ( euler [ 1 ] ), cy = math::cos ( euler [ 1 ] );
	float sz = math::sin ( euler [ 2 ] ), cz = math::cos ( euler [ 2 ] );

	out [ 0 ] = cy * cz;
	out [ 1 ] = sx * sy * cz - cx * sz;
	out [ 2 ] = cx * sy * cz + sx * sz;
	out [ 3 ] = cy * sz;
	out [ 4 ] = sx * sy * sz + cx * cz;
	out [ 5 ] = cx * sy * sz - sx * cz;
	out [ 6 ] = -sy;
	out [ 7 ] = sx * cy;
	out [ 8 ] = cx * cy;

}

void assets::smd_bone_worlds ( const smd_scene& scene, base::list < float >& out ) {

	out.clear ( );
	out.resize ( scene.bones.count ( ) * 12 );

	for ( int32_t b = 0; b < scene.bones.count ( ); b++ ) {

		const smd_bone& bone = scene.bones [ static_cast < size_t > ( b ) ];
		float local [ 9 ] = { };
		float* world = out.data ( ) + b * 12;

		smd_euler_matrix ( bone.euler, local );

		if ( bone.parent < 0 || bone.parent >= b ) {

			for ( int32_t k = 0; k < 9; k++ )
				world [ k ] = local [ k ];

			for ( int32_t k = 0; k < 3; k++ )
				world [ 9 + k ] = bone.position [ k ];

			continue;

		}

		const float* parent = out.data ( ) + bone.parent * 12;

		for ( int32_t r = 0; r < 3; r++ ) {

			for ( int32_t c = 0; c < 3; c++ )
				world [ r * 3 + c ] = parent [ r * 3 + 0 ] * local [ 0 * 3 + c ] + parent [ r * 3 + 1 ] * local [ 1 * 3 + c ] + parent [ r * 3 + 2 ] * local [ 2 * 3 + c ];

			world [ 9 + r ] = parent [ r * 3 + 0 ] * bone.position [ 0 ] + parent [ r * 3 + 1 ] * bone.position [ 1 ] + parent [ r * 3 + 2 ] * bone.position [ 2 ] + parent [ 9 + r ];

		}

	}

}

void assets::write_smd ( const model_mesh& mesh, base::list < char >& out ) {

	base::writer line;
	base::list < float > worlds;

	auto emit = [ & ] ( ) {

		narrow_text ( line.text ( ), out );
		line.clear ( );

	};

	auto reals = [ & ] ( const float* value, int32_t count ) {

		for ( int32_t k = 0; k < count; k++ ) {

			line.add ( L" " );
			write_real ( line, value [ k ] );

		}

	};

	line.add ( L"version 1\nnodes\n" );
	emit ( );

	for ( int32_t b = 0; b < mesh.bones.count ( ); b++ ) {

		line.number ( b ).add ( L" \"" ).add ( mesh.bones [ static_cast < size_t > ( b ) ].name.get ( ) ).add ( L"\" " ).number ( mesh.bones [ static_cast < size_t > ( b ) ].parent ).add ( L"\n" );
		emit ( );

	}

	if ( mesh.bones.empty ( ) ) {

		line.add ( L"0 \"root\" -1\n" );
		emit ( );

	}

	line.add ( L"end\nskeleton\ntime 0\n" );
	emit ( );

	worlds.resize ( mesh.bones.count ( ) * 12 );

	for ( int32_t b = 0; b < mesh.bones.count ( ); b++ ) {

		const model_bone& bone = mesh.bones [ static_cast < size_t > ( b ) ];
		float* world = worlds.data ( ) + b * 12;

		const float view_columns [ 3 ] [ 3 ] = {
			{ bone.world [ 0 ], bone.world [ 1 ], bone.world [ 2 ] },
			{ -bone.world [ 8 ], -bone.world [ 9 ], -bone.world [ 10 ] },
			{ bone.world [ 4 ], bone.world [ 5 ], bone.world [ 6 ] }
		};

		for ( int32_t c = 0; c < 3; c++ ) {

			float column [ 3 ] = { };

			view_to_smd ( view_columns [ c ], column );

			for ( int32_t r = 0; r < 3; r++ )
				world [ r * 3 + c ] = column [ r ];

		}

		view_to_smd ( bone.world + 12, world + 9 );

		for ( int32_t c = 0; c < 3; c++ ) {

			float length = math::sqrt ( world [ c ] * world [ c ] + world [ 3 + c ] * world [ 3 + c ] + world [ 6 + c ] * world [ 6 + c ] );

			for ( int32_t r = 0; r < 3 && length > 1e-8f; r++ )
				world [ r * 3 + c ] /= length;

		}

		float local [ 12 ] = { };

		if ( bone.parent >= 0 && bone.parent < b ) {

			const float* parent = worlds.data ( ) + bone.parent * 12;
			float delta [ 3 ] = { world [ 9 ] - parent [ 9 ], world [ 10 ] - parent [ 10 ], world [ 11 ] - parent [ 11 ] };

			for ( int32_t r = 0; r < 3; r++ ) {

				for ( int32_t c = 0; c < 3; c++ )
					local [ r * 3 + c ] = parent [ 0 * 3 + r ] * world [ 0 * 3 + c ] + parent [ 1 * 3 + r ] * world [ 1 * 3 + c ] + parent [ 2 * 3 + r ] * world [ 2 * 3 + c ];

				local [ 9 + r ] = parent [ 0 * 3 + r ] * delta [ 0 ] + parent [ 1 * 3 + r ] * delta [ 1 ] + parent [ 2 * 3 + r ] * delta [ 2 ];

			}

		}
		else
			for ( int32_t k = 0; k < 12; k++ )
				local [ k ] = world [ k ];

		float lengths [ 3 ] = { };

		for ( int32_t c = 0; c < 3; c++ )
			lengths [ c ] = math::sqrt ( local [ c ] * local [ c ] + local [ 3 + c ] * local [ 3 + c ] + local [ 6 + c ] * local [ 6 + c ] );

		for ( int32_t c = 0; c < 3; c++ )
			for ( int32_t r = 0; r < 3 && lengths [ c ] > 1e-8f; r++ )
				local [ r * 3 + c ] /= lengths [ c ];

		float cosine = math::sqrt ( local [ 0 ] * local [ 0 ] + local [ 3 ] * local [ 3 ] );
		float euler [ 3 ] = { };

		euler [ 1 ] = math::atan2 ( -local [ 6 ], cosine );
		euler [ 0 ] = math::atan2 ( local [ 7 ], local [ 8 ] );

		float sa = math::sin ( euler [ 0 ] );
		float ca = math::cos ( euler [ 0 ] );

		euler [ 2 ] = math::atan2 ( sa * local [ 2 ] - ca * local [ 1 ], ca * local [ 4 ] - sa * local [ 5 ] );

		line.number ( b );
		reals ( local + 9, 3 );
		reals ( euler, 3 );
		line.add ( L"\n" );
		emit ( );

	}

	if ( mesh.bones.empty ( ) ) {

		line.add ( L"0 0 0 0 0 0 0\n" );
		emit ( );

	}

	line.add ( L"end\ntriangles\n" );
	emit ( );

	for ( int32_t p = 0; p < mesh.parts.count ( ); p++ ) {

		const model_part& part = mesh.parts [ static_cast < size_t > ( p ) ];
		const wchar_t* material = part.material.get ( ) && *part.material.get ( ) ? part.material.get ( ) : L"default";

		if ( !( part.lod_mask & 1 ) || !part.index_count )
			continue;

		for ( uint32_t k = 0; k + 2 < part.index_count; k += 3 ) {

			line.add ( material ).add ( L"\n" );
			emit ( );

			for ( uint32_t c = 0; c < 3; c++ ) {

				const model_vertex& vertex = mesh.vertices [ static_cast < size_t > ( mesh.indices [ static_cast < size_t > ( part.first_index + k + c ) ] ) ];
				float position [ 3 ] = { };
				float normal [ 3 ] = { };
				float uv [ 2 ] = { vertex.uv [ 0 ], 1.0f - vertex.uv [ 1 ] };
				int32_t links = 0;

				view_to_smd ( vertex.position, position );
				view_to_smd ( vertex.normal, normal );

				for ( int32_t w = 0; w < 4; w++ )
					links += mesh.skinned && vertex.weights [ w ] > 0.0f ? 1 : 0;

				line.number ( mesh.skinned ? vertex.bones [ 0 ] : 0 );
				reals ( position, 3 );
				reals ( normal, 3 );
				reals ( uv, 2 );
				line.add ( L" " ).number ( links );

				for ( int32_t w = 0; w < 4; w++ )
					if ( mesh.skinned && vertex.weights [ w ] > 0.0f ) {

						line.add ( L" " ).number ( vertex.bones [ w ] );
						reals ( vertex.weights + w, 1 );

					}

				line.add ( L"\n" );
				emit ( );

			}

		}

	}

	line.add ( L"end\n" );
	emit ( );

}

void assets::euler_from_quaternion_smd ( const float* q, float* euler ) {

	float x = q [ 0 ];
	float y = q [ 1 ];
	float z = q [ 2 ];
	float w = q [ 3 ];
	float m [ 9 ] = {
		1.0f - 2.0f * ( y * y + z * z ), 2.0f * ( x * y - w * z ), 2.0f * ( x * z + w * y ),
		2.0f * ( x * y + w * z ), 1.0f - 2.0f * ( x * x + z * z ), 2.0f * ( y * z - w * x ),
		2.0f * ( x * z - w * y ), 2.0f * ( y * z + w * x ), 1.0f - 2.0f * ( x * x + y * y )
	};
	float cosine = math::sqrt ( m [ 0 ] * m [ 0 ] + m [ 3 ] * m [ 3 ] );

	euler [ 1 ] = math::atan2 ( -m [ 6 ], cosine );
	euler [ 0 ] = math::atan2 ( m [ 7 ], m [ 8 ] );

	float sa = math::sin ( euler [ 0 ] );
	float ca = math::cos ( euler [ 0 ] );

	euler [ 2 ] = math::atan2 ( sa * m [ 2 ] - ca * m [ 1 ], ca * m [ 4 ] - sa * m [ 5 ] );

}

void assets::write_smd_animation ( const base::list < base::text >& names, const base::list < int32_t >& parents, const base::list < float >& frames, int32_t frame_count, base::list < char >& out ) {

	base::writer line;
	int32_t bones = names.count ( );

	auto emit = [ & ] ( ) {

		narrow_text ( line.text ( ), out );
		line.clear ( );

	};

	line.add ( L"version 1\nnodes\n" );
	emit ( );

	for ( int32_t b = 0; b < bones; b++ ) {

		line.number ( b ).add ( L" \"" ).add ( names [ static_cast < size_t > ( b ) ].get ( ) ).add ( L"\" " ).number ( b < parents.count ( ) ? parents [ static_cast < size_t > ( b ) ] : -1 ).add ( L"\n" );
		emit ( );

	}

	line.add ( L"end\nskeleton\n" );
	emit ( );

	for ( int32_t f = 0; f < frame_count; f++ ) {

		line.add ( L"time " ).number ( f ).add ( L"\n" );
		emit ( );

		for ( int32_t b = 0; b < bones; b++ ) {

			line.number ( b );

			for ( int32_t k = 0; k < 6; k++ ) {

				line.add ( L" " );
				write_real ( line, frames [ static_cast < size_t > ( ( f * bones + b ) * 6 + k ) ] );

			}

			line.add ( L"\n" );
			emit ( );

		}

	}

	line.add ( L"end\n" );
	emit ( );

}

bool assets::read_smd ( const uint8_t* data, uint64_t size, smd_scene& out ) {

	out = smd_scene ( );

	base::scanner text;
	int32_t section = 0;
	int32_t time = 0;
	int32_t corner = 3;

	text.at = reinterpret_cast < const char* > ( data );
	text.end = text.at + size;

	while ( !base::scan_done ( text ) ) {

		base::scan_spaces ( text );

		if ( base::scan_line_over ( text ) ) {

			base::scan_line_end ( text );

			continue;

		}

		if ( corner >= 3 && base::scan_word ( text, "end" ) )
			section = 0;
		else if ( section == 0 ) {

			if ( base::scan_word ( text, "nodes" ) )
				section = 1;
			else if ( base::scan_word ( text, "skeleton" ) )
				section = 2;
			else if ( base::scan_word ( text, "triangles" ) )
				section = 3;

		}
		else if ( section == 1 ) {

			int32_t id = 0;
			int32_t parent = -1;
			char name [ 256 ] = { };
			base::writer wide;

			if ( !base::scan_int ( text, id ) || id != out.bones.count ( ) ) {

				out.bad_lines++;
				base::scan_line_end ( text );

				continue;

			}

			base::scan_token ( text, name, 256 );
			base::scan_int ( text, parent );

			for ( const char* at = name; *at; at++ )
				wide.add ( static_cast < wchar_t > ( static_cast < uint8_t > ( *at ) ) );

			smd_bone& bone = out.bones.emplace ( );

			bone.name = base::text ( wide.text ( ) );
			bone.parent = parent;

		}
		else if ( section == 2 ) {

			if ( base::scan_word ( text, "time" ) )
				base::scan_int ( text, time );
			else {

				int32_t id = -1;
				float values [ 6 ] = { };
				bool ok = base::scan_int ( text, id );

				for ( int32_t k = 0; k < 6 && ok; k++ )
					ok = base::scan_float ( text, values [ k ] );

				if ( !ok || id < 0 || id >= out.bones.count ( ) )
					out.bad_lines++;
				else {

					if ( time == 0 )
						for ( int32_t k = 0; k < 3; k++ ) {

							out.bones [ static_cast < size_t > ( id ) ].position [ k ] = values [ k ];
							out.bones [ static_cast < size_t > ( id ) ].euler [ k ] = values [ 3 + k ];

						}

					if ( time >= 0 && time < smd_frame_limit ) {

						int32_t bones = out.bones.count ( );

						while ( out.frame_count <= time ) {

							int32_t start = out.frame_count * bones * 6;

							out.frames.resize ( ( out.frame_count + 1 ) * bones * 6 );

							for ( int32_t k = 0; k < bones * 6; k++ )
								out.frames [ static_cast < size_t > ( start + k ) ] = out.frame_count > 0 ? out.frames [ static_cast < size_t > ( start - bones * 6 + k ) ] : 0.0f;

							out.frame_count++;

						}

						for ( int32_t k = 0; k < 6; k++ )
							out.frames [ static_cast < size_t > ( ( time * bones + id ) * 6 + k ) ] = values [ k ];

					}

				}

			}

		}
		else if ( section == 3 ) {

			if ( corner >= 3 ) {

				base::writer wide;
				int32_t found = -1;

				while ( !base::scan_line_over ( text ) && wide.size ( ) < 500 ) {

					wide.add ( static_cast < wchar_t > ( static_cast < uint8_t > ( *text.at ) ) );
					text.at++;

				}

				for ( int32_t k = 0; k < out.materials.count ( ) && found < 0; k++ )
					if ( base::same_text ( out.materials [ static_cast < size_t > ( k ) ].get ( ), wide.text ( ) ) )
						found = k;

				if ( found < 0 ) {

					out.materials.push ( base::text ( wide.text ( ) ) );
					found = out.materials.count ( ) - 1;

				}

				out.triangle_materials.push ( found );
				corner = 0;

			}
			else {

				smd_corner& made = out.corners.emplace ( );
				bool ok = base::scan_int ( text, made.parent );

				for ( int32_t k = 0; k < 3 && ok; k++ )
					ok = base::scan_float ( text, made.position [ k ] );

				for ( int32_t k = 0; k < 3 && ok; k++ )
					ok = base::scan_float ( text, made.normal [ k ] );

				for ( int32_t k = 0; k < 2 && ok; k++ )
					ok = base::scan_float ( text, made.uv [ k ] );

				made.uv [ 1 ] = 1.0f - made.uv [ 1 ];

				int32_t links = 0;

				if ( ok && base::scan_int ( text, links ) )
					for ( int32_t w = 0; w < links; w++ ) {

						int32_t bone = 0;
						float weight = 0.0f;

						if ( !base::scan_int ( text, bone ) || !base::scan_float ( text, weight ) )
							break;

						if ( made.links < 4 ) {

							made.bones [ made.links ] = bone;
							made.weights [ made.links ] = weight;
							made.links++;

						}

					}

				if ( !made.links ) {

					made.links = 1;
					made.bones [ 0 ] = made.parent;
					made.weights [ 0 ] = 1.0f;

				}

				if ( !ok )
					out.bad_lines++;

				corner++;

			}

		}

		base::scan_line_end ( text );

	}

	return out.corners.count ( ) % 3 == 0 && ( !out.corners.empty ( ) || !out.bones.empty ( ) );

}