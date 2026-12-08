#ifdef PLUMB_HARNESS

#include "plugins/models/harness/interchange_all/interchange_all.h"
#include "plugins/models/tools/interchange/interchange.h"
#include "plugins/models/tools/gltf_io/gltf_io.h"
#include "plugins/models/tools/mesh/mesh.h"
#include "plugins/shared/harness/harness.h"
#include "assets/model/model.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_interchange_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-interchange-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t meshes = 0;
	int32_t obj_passed = 0;
	int32_t smd_passed = 0;
	int32_t imported = 0;
	int32_t listed = 0;
	int64_t vertices = 0;
	int64_t corners = 0;
	int64_t bones = 0;
	int64_t obj_bytes = 0;
	int64_t smd_bytes = 0;
	int64_t mirrored = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"interchange", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		const wchar_t* only = argument ( L"--model-filter" );

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) || ( only && !base::contains_folded ( entry.path.get ( ), only ) ) )
			continue;

		models++;

		base::list < uint8_t > bytes;
		assets::model_mesh mesh;
		base::text problem;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, problem ) || mesh.vertices.empty ( ) )
			continue;

		meshes++;

		const wchar_t* failure = nullptr;
		base::list < char > obj_text;
		assets::obj_scene obj;
		int32_t lod_corners = models::lod_corner_count ( mesh );

		assets::write_obj ( mesh, entry.path.get ( ), obj_text );
		obj_bytes += obj_text.count ( );

		if ( !assets::read_obj ( reinterpret_cast < const uint8_t* > ( obj_text.data ( ) ), static_cast < uint64_t > ( obj_text.count ( ) ), obj ) || obj.bad_lines )
			failure = L"the .obj does not read back";
		else if ( obj.positions.count ( ) / 3 != mesh.vertices.count ( ) || obj.triangles.count ( ) != lod_corners || obj.normals.count ( ) != obj.positions.count ( ) )
			failure = L".obj counts differ";
		else if ( models::snap_positions ( mesh, obj.positions ) )
			failure = L"an .obj position moved";

		int32_t at = 0;

		for ( const assets::model_part& part : mesh.parts ) {

			if ( failure || !( part.lod_mask & 1 ) || !part.index_count )
				continue;

			for ( uint32_t k = 0; k < part.index_count / 3 * 3 && !failure; k++, at++ )
				if ( obj.triangles [ static_cast < size_t > ( at ) ] != static_cast < int32_t > ( mesh.indices [ static_cast < size_t > ( part.first_index + k ) ] ) )
					failure = L"an .obj face differs";

		}

		for ( int32_t v = 0; !failure && v < mesh.vertices.count ( ); v++ )
			for ( int32_t k = 0; k < 2; k++ )
				if ( math::abs ( obj.uvs [ static_cast < size_t > ( v * 2 + k ) ] - mesh.vertices [ static_cast < size_t > ( v ) ].uv [ k ] ) > 1e-4f * ( 1.0f + math::abs ( mesh.vertices [ static_cast < size_t > ( v ) ].uv [ k ] ) ) ) {

					failure = L"an .obj uv differs";
					append ( report, base::writer ( ).add ( L"note: uv " ).fixed ( mesh.vertices [ static_cast < size_t > ( v ) ].uv [ k ], 6 ).add ( L" read as " ).fixed ( obj.uvs [ static_cast < size_t > ( v * 2 + k ) ], 6 ) );

				}

		if ( !failure )
			obj_passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

		failure = nullptr;

		base::list < char > smd_text;
		assets::smd_scene smd;
		base::list < float > wanted;

		assets::write_smd ( mesh, smd_text );
		smd_bytes += smd_text.count ( );

		if ( !assets::read_smd ( reinterpret_cast < const uint8_t* > ( smd_text.data ( ) ), static_cast < uint64_t > ( smd_text.count ( ) ), smd ) || smd.bad_lines )
			failure = L"the .smd does not read back";
		else if ( smd.corners.count ( ) != lod_corners || smd.bones.count ( ) != ( mesh.bones.empty ( ) ? 1 : mesh.bones.count ( ) ) )
			failure = L".smd counts differ";
		else if ( !models::smd_positions ( mesh, smd, wanted ) || models::snap_positions ( mesh, wanted ) )
			failure = L"an .smd position moved";

		for ( int32_t b = 0; !failure && b < mesh.bones.count ( ); b++ )
			if ( !base::same_text ( smd.bones [ static_cast < size_t > ( b ) ].name.get ( ), mesh.bones [ static_cast < size_t > ( b ) ].name.get ( ) ) || smd.bones [ static_cast < size_t > ( b ) ].parent != mesh.bones [ static_cast < size_t > ( b ) ].parent )
				failure = L"an .smd bone name or parent differs";

		base::list < float > worlds;

		if ( !failure )
			assets::smd_bone_worlds ( smd, worlds );

		for ( int32_t b = 0; !failure && b < mesh.bones.count ( ); b++ ) {

			bool flipped = false;

			for ( int32_t up = b; up >= 0 && up < mesh.bones.count ( ) && !flipped; up = mesh.bones [ static_cast < size_t > ( up ) ].parent ) {

				const float* m = mesh.bones [ static_cast < size_t > ( up ) ].world;
				float det = m [ 0 ] * ( m [ 5 ] * m [ 10 ] - m [ 9 ] * m [ 6 ] ) - m [ 4 ] * ( m [ 1 ] * m [ 10 ] - m [ 9 ] * m [ 2 ] ) + m [ 8 ] * ( m [ 1 ] * m [ 6 ] - m [ 5 ] * m [ 2 ] );

				flipped = det < 0.0f;

				if ( mesh.bones [ static_cast < size_t > ( up ) ].parent >= up )
					break;

			}

			if ( flipped ) {

				mirrored++;

				continue;

			}

			float expected [ 3 ] = { };

			assets::view_to_smd ( mesh.bones [ static_cast < size_t > ( b ) ].world + 12, expected );

			for ( int32_t k = 0; k < 3; k++ )
				if ( !failure && math::abs ( worlds [ static_cast < size_t > ( b * 12 + 9 + k ) ] - expected [ k ] ) > 0.01f * ( 1.0f + math::abs ( expected [ k ] ) ) ) {

					failure = L"an .smd bone does not land where the model's bone is";
					append ( report, base::writer ( ).add ( L"note: bone " ).number ( b ).add ( L" axis " ).number ( k ).add ( L" wanted " ).fixed ( expected [ k ], 4 ).add ( L" got " ).fixed ( worlds [ static_cast < size_t > ( b * 12 + 9 + k ) ], 4 ) );

				}

		}

		at = 0;

		for ( const assets::model_part& part : mesh.parts ) {

			if ( failure || !mesh.skinned || !( part.lod_mask & 1 ) || !part.index_count )
				continue;

			for ( uint32_t k = 0; k < part.index_count / 3 * 3 && !failure; k++, at++ ) {

				const assets::model_vertex& vertex = mesh.vertices [ static_cast < size_t > ( mesh.indices [ static_cast < size_t > ( part.first_index + k ) ] ) ];
				const assets::smd_corner& corner = smd.corners [ static_cast < size_t > ( at ) ];

				for ( int32_t w = 0; w < 4 && !failure; w++ ) {

					float found = 0.0f;

					for ( int32_t l = 0; l < corner.links; l++ )
						found += corner.bones [ l ] == vertex.bones [ w ] ? corner.weights [ l ] : 0.0f;

					float wanted_weight = 0.0f;

					for ( int32_t o = 0; o < 4; o++ )
						wanted_weight += vertex.bones [ o ] == vertex.bones [ w ] ? vertex.weights [ o ] : 0.0f;

					if ( math::abs ( found - wanted_weight ) > 1e-4f )
						failure = L"an .smd weight differs";

				}

			}

		}

		if ( !failure )
			smd_passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

		if ( !failure && models % 10 == 0 ) {

			assets::editable_doc doc;
			base::list < models::vertex_span > spans;
			int32_t total = 0;

			if ( assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) && models::build_vertex_spans ( doc, spans, total ) && total == mesh.vertices.count ( ) ) {

				for ( assets::smd_corner& corner : smd.corners )
					corner.position [ 2 ] += 3.0f;

				doc_history::doc_step step;
				base::list < uint8_t > saved;
				assets::model_mesh after;
				base::text after_problem;
				int32_t changed = 0;

				models::smd_positions ( mesh, smd, wanted );
				models::snap_positions ( mesh, wanted );

				bool ok = models::set_vertex_positions_doc ( doc, spans, wanted.data ( ), total, &step, changed ) && assets::save_editable_doc ( doc, saved ) && assets::load_vmdl ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), after, after_problem ) && after.vertices.count ( ) == total;

				for ( int32_t c = 0; ok && c < lod_corners; c++ ) {

					int32_t found = 0;
					int32_t cursor = 0;

					for ( const assets::model_part& part : mesh.parts ) {

						if ( !( part.lod_mask & 1 ) || !part.index_count )
							continue;

						uint32_t usable = part.index_count / 3 * 3;

						if ( c < cursor + static_cast < int32_t > ( usable ) ) {

							found = static_cast < int32_t > ( mesh.indices [ static_cast < size_t > ( part.first_index + static_cast < uint32_t > ( c - cursor ) ) ] );

							break;

						}

						cursor += static_cast < int32_t > ( usable );

					}

					float lifted = mesh.vertices [ static_cast < size_t > ( found ) ].position [ 1 ] + 3.0f;

					ok = math::abs ( after.vertices [ static_cast < size_t > ( found ) ].position [ 1 ] - lifted ) <= 0.001f * base::max ( 1.0f, math::abs ( lifted ) );

					c += lod_corners > 3000 ? 97 : 0;

				}

				if ( ok )
					imported++;
				else if ( listed++ < 40 )
					append ( report, base::writer ( ).add ( L"FAIL an .smd lifted by 3 units did not import and reload lifted " ).add ( entry.path.get ( ) ) );

			}

		}

		vertices += mesh.vertices.count ( );
		corners += lod_corners;
		bones += mesh.bones.count ( );

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" with meshes " ).number ( meshes ).add ( L" .obj written and read back with every vertex, uv and LOD 0 face " ).number ( obj_passed ).add ( L" .smd written and read back with every triangle, bone and weight " ).number ( smd_passed ).add ( L" .smd lifted, imported and reloaded (every 10th) " ).number ( imported ).add ( L" vertices " ).number ( vertices ).add ( L" triangles " ).number ( corners / 3 ).add ( L" bones " ).number ( bones ).add ( L" under a mirrored bone, which SMD angles cannot hold " ).number ( mirrored ).add ( L" obj bytes " ).number ( obj_bytes ).add ( L" smd bytes " ).number ( smd_bytes ) );
	write_text ( out_path, report );

	return true;

}

#endif