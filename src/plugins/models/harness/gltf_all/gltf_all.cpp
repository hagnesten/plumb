#ifdef PLUMB_HARNESS

#include "plugins/models/harness/gltf_all/gltf_all.h"
#include "plugins/models/tools/gltf_io/gltf_io.h"
#include "plugins/models/tools/mesh/mesh.h"
#include "plugins/shared/harness/harness.h"
#include "plugins/shared/doc_history/doc_history.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_gltf_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-gltf-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t exported = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int32_t imported = 0;
	int64_t vertices = 0;
	int64_t triangles = 0;
	int64_t skinned_checked = 0;
	uint64_t glb_bytes = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"gltf", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) )
			continue;

		models++;

		base::list < uint8_t > bytes;
		assets::model_mesh mesh;
		base::text problem;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, problem ) || mesh.vertices.empty ( ) )
			continue;

		assets::gltf_input input;
		base::list < uint8_t > glb;

		models::model_gltf_input ( mesh, nullptr, entry.path.get ( ), input );

		if ( input.parts.empty ( ) || !assets::build_glb ( input, glb ) )
			continue;

		exported++;
		glb_bytes += static_cast < uint64_t > ( glb.count ( ) );

		const wchar_t* failure = nullptr;
		assets::gltf_scene scene;

		if ( !assets::read_glb ( glb.data ( ), static_cast < uint64_t > ( glb.count ( ) ), scene, problem ) )
			failure = L"the exported .glb does not read back";
		else if ( scene.positions.count ( ) != mesh.vertices.count ( ) * 3 )
			failure = L"vertex count changed";

		for ( int32_t v = 0; !failure && v < mesh.vertices.count ( ); v++ ) {

			const assets::model_vertex& vertex = mesh.vertices [ static_cast < size_t > ( v ) ];

			for ( int32_t k = 0; k < 3 && !failure; k++ )
				if ( scene.positions [ static_cast < size_t > ( v * 3 + k ) ] != vertex.position [ k ] )
					failure = L"a position changed";

			for ( int32_t k = 0; k < 2 && !failure; k++ )
				if ( scene.uvs [ static_cast < size_t > ( v * 2 + k ) ] != vertex.uv [ k ] )
					failure = L"a texture coordinate changed";

		}

		uint32_t expected_indices = 0;

		for ( int32_t p : input.parts )
			expected_indices += mesh.parts [ static_cast < size_t > ( p ) ].index_count;

		if ( !failure && scene.indices.count ( ) != static_cast < int32_t > ( expected_indices ) )
			failure = L"triangle count changed";

		for ( int32_t at = 0, part = 0; !failure && part < input.parts.count ( ); part++ ) {

			const assets::model_part& item = mesh.parts [ static_cast < size_t > ( input.parts [ static_cast < size_t > ( part ) ] ) ];

			for ( uint32_t k = 0; k < item.index_count && !failure; k++, at++ )
				if ( scene.indices [ static_cast < size_t > ( at ) ] != mesh.indices [ static_cast < size_t > ( item.first_index + k ) ] )
					failure = L"an index changed";

		}

		if ( !failure && mesh.skinned && !mesh.bones.empty ( ) ) {

			if ( scene.skin_joints.count ( ) != mesh.bones.count ( ) )
				failure = L"skin joint count differs from the bones";

			for ( int32_t j = 0; !failure && j < scene.skin_joints.count ( ); j++ ) {

				int32_t node = scene.skin_joints [ static_cast < size_t > ( j ) ];

				if ( node < 0 || node >= scene.node_names.count ( ) || !base::same_text ( scene.node_names [ static_cast < size_t > ( node ) ].get ( ), mesh.bones [ static_cast < size_t > ( j ) ].name.get ( ) ) )
					failure = L"a joint lost its bone name";

			}

			for ( int32_t v = 0; !failure && v < mesh.vertices.count ( ); v++ ) {

				const assets::model_vertex& vertex = mesh.vertices [ static_cast < size_t > ( v ) ];
				int32_t strongest = 0;

				for ( int32_t k = 1; k < 4; k++ )
					if ( vertex.weights [ k ] > vertex.weights [ strongest ] )
						strongest = k;

				if ( vertex.weights [ strongest ] <= 0.0f )
					continue;

				float total = 0.0f;
				float found = 0.0f;

				for ( int32_t k = 0; k < 4; k++ ) {

					total += scene.weights [ static_cast < size_t > ( v * 4 + k ) ];

					if ( scene.joints [ static_cast < size_t > ( v * 4 + k ) ] == vertex.bones [ strongest ] )
						found += scene.weights [ static_cast < size_t > ( v * 4 + k ) ];

				}

				skinned_checked++;

				if ( total > 0.0f && math::abs ( found / total - vertex.weights [ strongest ] / ( vertex.weights [ 0 ] + vertex.weights [ 1 ] + vertex.weights [ 2 ] + vertex.weights [ 3 ] ) ) > 0.01f )
					failure = L"a skin weight changed";

			}

		}

		if ( !failure ) {

			assets::editable_doc doc;
			base::list < models::vertex_span > spans;
			int32_t total = 0;

			if ( assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) && models::build_vertex_spans ( doc, spans, total ) && total == mesh.vertices.count ( ) ) {

				base::list < float > moved = scene.positions;
				doc_history::doc_step step;
				int32_t changed = 0;
				assets::editable_doc original = doc;

				for ( int32_t v = 0; v < total; v++ )
					moved [ static_cast < size_t > ( v * 3 + 1 ) ] += 2.0f;

				base::list < uint8_t > saved;
				assets::model_mesh after;
				base::text after_problem;

				if ( !models::set_vertex_positions_doc ( doc, spans, moved.data ( ), total, &step, changed ) || !assets::save_editable_doc ( doc, saved ) || !assets::load_vmdl ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), after, after_problem ) || after.vertices.count ( ) != total )
					failure = L"imported positions did not reload";

				for ( int32_t v = 0; !failure && v < total; v++ )
					for ( int32_t k = 0; k < 3 && !failure; k++ )
						if ( math::abs ( after.vertices [ static_cast < size_t > ( v ) ].position [ k ] - moved [ static_cast < size_t > ( v * 3 + k ) ] ) > 0.001f * base::max ( 1.0f, math::abs ( moved [ static_cast < size_t > ( v * 3 + k ) ] ) ) )
							failure = L"an imported position is wrong after reload";

				if ( !failure ) {

					doc_history::history undo;
					assets::editable_compare back;

					undo.commit ( doc, static_cast < doc_history::doc_step&& > ( step ) );

					if ( !undo.undo ( doc ) || !assets::compare_editable_docs ( original, doc, back ) )
						failure = L"import undo differs";
					else
						imported++;

				}

			}

		}

		vertices += mesh.vertices.count ( );
		triangles += static_cast < int64_t > ( expected_indices / 3 );

		if ( !failure )
			passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" exported as .glb " ).number ( exported ).add ( L" read back with the same positions, UVs, triangles, bone names and skin weights " ).number ( passed ).add ( L" imported back with moved positions, reloaded exactly and undone " ).number ( imported ).add ( L" vertices " ).number ( vertices ).add ( L" triangles " ).number ( triangles ).add ( L" skinned vertices checked " ).number ( skinned_checked ).add ( L" glb bytes " ).number ( static_cast < int64_t > ( glb_bytes ) ) );
	write_text ( out_path, report );

	return true;

}

#endif