#include "plugins/models/tools/body/body.h"
#include "plugins/shared/disk/disk.h"
#include "base/strings/strings.h"
#include "base/math/math.h"
#include "base/utility/utility.h"
#include "base/random/random.h"

bool models::read_body_spec ( const wchar_t* spec, base::list < wchar_t >& out ) {

	out.clear ( );

	if ( !spec || !*spec )
		return false;

	if ( base::ends_with_folded ( spec, L".txt" ) ) {

		base::list < uint8_t > bytes;

		if ( !disk::read_bytes_from_disk ( spec, bytes ) || bytes.count ( ) > body_spec_limit )
			return false;

		int32_t start = bytes.count ( ) >= 3 && bytes [ 0 ] == 0xEF && bytes [ 1 ] == 0xBB && bytes [ 2 ] == 0xBF ? 3 : 0;

		for ( int32_t i = start; i < bytes.count ( ); i++ )
			out.push ( static_cast < wchar_t > ( bytes [ static_cast < size_t > ( i ) ] ) );

	} else {

		for ( const wchar_t* at = spec; *at; at++ )
			out.push ( *at == L';' ? L'\n' : *at );

	}

	out.push ( 0 );

	return true;

}

bool models::model_triangles_face_normals ( const assets::model_mesh& mesh ) {

	int64_t agree = 0;

	for ( int32_t t = 0; t + 2 < mesh.indices.count ( ); t += 3 ) {

		uint32_t i0 = mesh.indices [ static_cast < size_t > ( t ) ];
		uint32_t i1 = mesh.indices [ static_cast < size_t > ( t + 1 ) ];
		uint32_t i2 = mesh.indices [ static_cast < size_t > ( t + 2 ) ];

		if ( i0 >= static_cast < uint32_t > ( mesh.vertices.count ( ) ) || i1 >= static_cast < uint32_t > ( mesh.vertices.count ( ) ) || i2 >= static_cast < uint32_t > ( mesh.vertices.count ( ) ) || i0 == i1 || i1 == i2 || i0 == i2 )
			continue;

		const assets::model_vertex& a = mesh.vertices [ i0 ];
		const assets::model_vertex& b = mesh.vertices [ i1 ];
		const assets::model_vertex& c = mesh.vertices [ i2 ];
		math::vec3 face = math::cross ( math::vec3 ( b.position [ 0 ] - a.position [ 0 ], b.position [ 1 ] - a.position [ 1 ], b.position [ 2 ] - a.position [ 2 ] ), math::vec3 ( c.position [ 0 ] - a.position [ 0 ], c.position [ 1 ] - a.position [ 1 ], c.position [ 2 ] - a.position [ 2 ] ) );
		math::vec3 normal ( a.normal [ 0 ] + b.normal [ 0 ] + c.normal [ 0 ], a.normal [ 1 ] + b.normal [ 1 ] + c.normal [ 1 ], a.normal [ 2 ] + b.normal [ 2 ] + c.normal [ 2 ] );
		float dot = math::dot ( face, normal );

		if ( dot > 0.0f )
			agree++;
		else if ( dot < 0.0f )
			agree--;

	}

	return agree >= 0;

}

void models::flip_import_winding ( assets::import_mesh& mesh ) {

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		uint32_t swap = mesh.triangles [ static_cast < size_t > ( t + 1 ) ];

		mesh.triangles [ static_cast < size_t > ( t + 1 ) ] = mesh.triangles [ static_cast < size_t > ( t + 2 ) ];
		mesh.triangles [ static_cast < size_t > ( t + 2 ) ] = swap;

	}

}

bool models::editor::model_body ( const wchar_t* spec, int32_t mesh, int32_t call, bool only, float margin, base::writer& note ) {

	if ( model.blocks.empty ( ) || model_mesh.bones.empty ( ) ) {

		note.add ( L"Open a model with a skeleton first." );

		return false;

	}

	base::list < wchar_t > text;

	if ( !read_body_spec ( spec, text ) ) {

		note.add ( L"Give a body description: a .txt file or lines separated by ;" );

		return false;

	}

	base::list < assets::body_bone > bones;
	base::list < assets::body_shape > shapes;
	assets::body_options options;
	assets::body_report report;
	assets::import_mesh source;
	base::text problem;

	assets::body_bones_from_mesh ( model_mesh, bones );

	if ( !assets::parse_body_spec ( text.data ( ), model_mesh, bones, shapes, options, problem ) || !assets::build_body_mesh ( shapes, bones, options, source, report, problem ) ) {

		note.add ( L"Body failed: " ).add ( problem.get ( ) );

		return false;

	}

	if ( !model_triangles_face_normals ( model_mesh ) )
		flip_import_winding ( source );

	base::writer imported;

	if ( !model_import_source ( source, mesh, call, false, imported ) ) {

		note.add ( imported.text ( ) );

		return false;

	}

	int32_t removed = 0;

	if ( only ) {

		model_selection.clear ( );

		for ( int32_t other = 0; other < model_mesh.mesh_names.count ( ) + 8; other++ )
			if ( other != mesh )
				model_select_rule ( L"mesh", static_cast < double > ( other ), true );

		if ( !model_selection.empty ( ) )
			removed = model_delete_faces ( );

		model_selection.clear ( );

	}

	base::writer unwrapped;

	model_unwrap ( mesh, call, margin, unwrapped );
	note.add ( L"Body built from " ).number ( report.shapes ).add ( L" shapes on a " ).number ( report.cells ).add ( L"-cell grid: " ).number ( report.vertices ).add ( L" vertices, " ).number ( report.triangles ).add ( L" triangles, surface within " ).fixed ( report.worst_surface, 3 ).add ( L" units. " ).add ( imported.text ( ) ).add ( L". " ).add ( unwrapped.text ( ) );

	if ( removed )
		note.add ( L" Emptied the other meshes: " ).number ( removed ).add ( L" faces." );

	return true;

}

bool models::body_self_test ( base::writer& report ) {

	base::list < assets::body_bone > bones;
	assets::body_bone& root = bones.emplace ( );
	assets::body_bone& tip = bones.emplace ( );

	root.name = base::text ( L"root" );
	tip.name = base::text ( L"tip" );
	tip.parent = 0;
	tip.position [ 2 ] = 20.0f;

	assets::model_mesh empty;
	base::list < assets::body_shape > shapes;
	assets::body_options options;
	base::text problem;

	if ( !assets::parse_body_spec ( L"cell 0.5\nblend 0\nsmooth 0\ncapsule root 0 0 0 tip 0 0 0 3 3\n", empty, bones, shapes, options, problem ) || shapes.count ( ) != 1 ) {

		report.add ( L"a one-capsule body description does not read" );

		return false;

	}

	assets::import_mesh out;
	assets::body_report built;

	if ( !assets::build_body_mesh ( shapes, bones, options, out, built, problem ) || built.triangles < 100 ) {

		report.add ( L"a capsule does not mesh" );

		return false;

	}

	float worst = 0.0f;
	float weight_gap = 0.0f;

	for ( int32_t v = 0; v < assets::import_vertex_count ( out ); v++ ) {

		const float* p = out.positions.data ( ) + static_cast < size_t > ( v ) * 3;
		float t = math::saturate ( p [ 2 ] / 20.0f );
		float radial = math::sqrt ( p [ 0 ] * p [ 0 ] + p [ 1 ] * p [ 1 ] + ( p [ 2 ] - t * 20.0f ) * ( p [ 2 ] - t * 20.0f ) );
		float sum = 0.0f;

		worst = base::max ( worst, math::abs ( radial - 3.0f ) );

		for ( int32_t k = 0; k < 4; k++ )
			sum += out.weights [ static_cast < size_t > ( v ) * 4 + static_cast < size_t > ( k ) ];

		weight_gap = base::max ( weight_gap, math::abs ( sum - 1.0f ) );

	}

	if ( worst > 0.02f || weight_gap > 1e-4f ) {

		report.add ( L"capsule vertices are off the surface or their weights do not sum to one" );

		return false;

	}

	int32_t outward = 0;

	for ( int32_t t = 0; t + 2 < out.triangles.count ( ); t += 3 ) {

		const float* a = out.positions.data ( ) + static_cast < size_t > ( out.triangles [ static_cast < size_t > ( t ) ] ) * 3;
		const float* b = out.positions.data ( ) + static_cast < size_t > ( out.triangles [ static_cast < size_t > ( t + 1 ) ] ) * 3;
		const float* c = out.positions.data ( ) + static_cast < size_t > ( out.triangles [ static_cast < size_t > ( t + 2 ) ] ) * 3;
		math::vec3 face = math::cross ( math::vec3 ( b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] ), math::vec3 ( c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] ) );
		float mid_t = math::saturate ( ( a [ 2 ] + b [ 2 ] + c [ 2 ] ) / 60.0f );
		math::vec3 away ( ( a [ 0 ] + b [ 0 ] + c [ 0 ] ) / 3.0f, ( a [ 1 ] + b [ 1 ] + c [ 1 ] ) / 3.0f, ( a [ 2 ] + b [ 2 ] + c [ 2 ] ) / 3.0f - mid_t * 20.0f );

		outward += math::dot ( face, away ) > 0.0f ? 1 : 0;

	}

	if ( outward * 100 < ( out.triangles.count ( ) / 3 ) * 99 ) {

		report.add ( L"capsule triangles do not all face outward" );

		return false;

	}

	int32_t near_tip = 0;
	int32_t tip_bound = 0;

	for ( int32_t v = 0; v < assets::import_vertex_count ( out ); v++ ) {

		if ( out.positions [ static_cast < size_t > ( v ) * 3 + 2 ] < 21.0f )
			continue;

		near_tip++;
		tip_bound += out.joints [ static_cast < size_t > ( v ) * 4 ] == 0 ? 1 : 0;

	}

	if ( !near_tip || tip_bound != near_tip ) {

		report.add ( L"a one-bone body is not weighted to its bone" );

		return false;

	}

	base::list < assets::body_shape > turned;
	base::list < assets::body_shape > plain;
	assets::body_options turned_options;
	assets::body_options plain_options;

	bool framed_ok = assets::parse_body_spec ( L"box root 1 2 3 2 1 0.5 0.2 0.4 frame 0 1 0 -1 0 0\n", empty, bones, turned, turned_options, problem ) && turned.count ( ) == 1 && turned [ 0 ].framed;
	bool plain_ok = assets::parse_body_spec ( L"box root 1 2 3 1 2 0.5 0.2 0.4\n", empty, bones, plain, plain_options, problem ) && plain.count ( ) == 1;

	float frame_gap = 0.0f;
	base::random random;

	random.seed ( 11 );

	for ( int32_t i = 0; framed_ok && plain_ok && i < 400; i++ ) {

		float p [ 3 ] = { random.unit ( ) * 8.0f - 3.0f, random.unit ( ) * 8.0f - 2.0f, random.unit ( ) * 4.0f + 1.0f };

		frame_gap = base::max ( frame_gap, math::abs ( assets::body_shape_distance ( turned [ 0 ], p ) - assets::body_shape_distance ( plain [ 0 ], p ) ) );

	}

	if ( !framed_ok || !plain_ok || frame_gap > 1e-4f || assets::parse_body_spec ( L"box root 0 0 0 1 1 1 0 0 frame 1 0 0 2 0 0\n", empty, bones, turned, turned_options, problem ) ) {

		report.add ( L"a box turned by its frame does not match the same box with swapped sizes, or parallel frame axes are accepted" );

		return false;

	}

	base::list < assets::body_bone > pair;
	assets::body_bone& left = pair.emplace ( );
	assets::body_bone& right = pair.emplace ( );

	left.name = base::text ( L"arm_l" );
	left.position [ 1 ] = 5.0f;
	right.name = base::text ( L"arm_r" );
	right.position [ 1 ] = -5.0f;

	base::list < assets::body_shape > mirrored;
	assets::body_options mirrored_options;
	float mirror_gap = 0.0f;

	bool mirror_ok = assets::parse_body_spec ( L"mirror\nellipsoid arm_l 1 1 0 3 1 0.5 0 0.3 frame 0.6 0.8 0 -0.8 0.6 0\n", empty, pair, mirrored, mirrored_options, problem ) && mirrored.count ( ) == 2;

	for ( int32_t i = 0; mirror_ok && i < 400; i++ ) {

		float p [ 3 ] = { random.unit ( ) * 8.0f - 4.0f, random.unit ( ) * 8.0f + 2.0f, random.unit ( ) * 2.0f - 1.0f };
		float q [ 3 ] = { p [ 0 ], -p [ 1 ], p [ 2 ] };

		mirror_gap = base::max ( mirror_gap, math::abs ( assets::body_shape_distance ( mirrored [ 0 ], p ) - assets::body_shape_distance ( mirrored [ 1 ], q ) ) );

	}

	if ( !mirror_ok || mirror_gap > 1e-4f ) {

		report.add ( L"a mirrored framed ellipsoid is not the mirror image of the original" );

		return false;

	}

	base::list < assets::body_shape > many;
	assets::body_options many_options;

	if ( !assets::parse_body_spec ( L"cell 0.4\nblend 0.8\nsmooth 0\ncapsule root 0 0 0 tip 0 0 0 3 2\nsphere root 4 0 6 2.5 0.5\nbox root -3 0 12 1.5 2 1 0.3 0.6 frame 0.7 0.7 0 -0.7 0.7 0\ncut sphere root 2.5 0 9 1 0.3\n", empty, bones, many, many_options, problem ) ) {

		report.add ( L"a mixed body description does not read" );

		return false;

	}

	assets::import_mesh many_out;
	assets::body_report many_report;

	if ( !assets::build_body_mesh ( many, bones, many_options, many_out, many_report, problem ) || many_report.triangles < 100 || many_report.worst_surface > 0.02f ) {

		report.add ( L"a mixed body with a framed box and a cut does not mesh onto the blended surface (the field filled shape by shape must match the whole distance)" );

		return false;

	}

	return true;

}