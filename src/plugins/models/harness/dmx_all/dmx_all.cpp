#ifdef PLUMB_HARNESS

#include "plugins/models/harness/dmx_all/dmx_all.h"
#include "plugins/shared/harness/harness.h"
#include "assets/dmx_model/dmx_model.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_dmx_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-dmx-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t tested = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int64_t vertices = 0;
	int64_t triangles = 0;
	int64_t text_bytes = 0;
	int64_t binary_bytes = 0;
	int64_t odd_uvs = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"dmx", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) || ( argument ( L"--model-filter" ) && !base::contains_folded ( entry.path.get ( ), argument ( L"--model-filter" ) ) ) )
			continue;

		base::list < uint8_t > bytes;
		assets::model_mesh mesh;
		base::text problem;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, problem ) || mesh.vertices.empty ( ) )
			continue;

		int32_t lod_triangles = 0;

		for ( const assets::model_part& part : mesh.parts )
			if ( part.lod_mask & 1 )
				lod_triangles += static_cast < int32_t > ( part.index_count / 3 );

		if ( !lod_triangles )
			continue;

		tested++;

		assets::dmx_document doc;
		base::list < char > text;
		base::list < uint8_t > binary;
		const wchar_t* failure = nullptr;

		assets::model_to_dmx ( mesh, doc );
		assets::write_dmx_text ( doc, text );
		assets::write_dmx_binary ( doc, binary );
		text_bytes += text.count ( );

		if ( argument ( L"--model-dmx-dump" ) && tested == 1 )
			write_text ( argument ( L"--model-dmx-dump" ), text );
		binary_bytes += binary.count ( );

		for ( int32_t pass = 0; pass < 2 && !failure; pass++ ) {

			assets::dmx_document read;
			assets::import_mesh imported;
			bool ok = pass == 0 ? assets::read_dmx ( reinterpret_cast < const uint8_t* > ( text.data ( ) ), static_cast < uint64_t > ( text.count ( ) ), read, problem ) : assets::read_dmx ( binary.data ( ), static_cast < uint64_t > ( binary.count ( ) ), read, problem );

			if ( !ok ) {

				failure = pass == 0 ? L"the keyvalues2 text does not read back" : L"the binary DMX does not read back";

				if ( listed < 30 )
					append ( report, base::writer ( ).add ( L"read problem: " ).add ( problem.get ( ) ? problem.get ( ) : L"" ) );

				break;

			}

			if ( !assets::import_from_dmx ( read, imported ) ) {

				failure = L"the read DMX has no mesh";

				break;

			}

			float tolerance = pass == 0 ? 2e-3f : 0.0f;

			if ( assets::import_vertex_count ( imported ) != mesh.vertices.count ( ) )
				failure = L"the vertex count changed";
			else if ( imported.triangles.count ( ) != lod_triangles * 3 ) {

				failure = L"the LOD 0 triangle count changed";

				if ( listed < 30 )
					append ( report, base::writer ( ).add ( L"triangles read " ).number ( imported.triangles.count ( ) / 3 ).add ( L" written " ).number ( lod_triangles ).add ( L" pass " ).number ( pass ).add ( L" elements " ).number ( read.elements.count ( ) ).add ( L" of " ).number ( doc.elements.count ( ) ) );

			}
			else if ( imported.bone_names.count ( ) != mesh.bones.count ( ) )
				failure = L"the joint count changed";

			for ( int32_t b = 0; !failure && b < mesh.bones.count ( ); b++ )
				if ( !base::same_text ( imported.bone_names [ static_cast < size_t > ( b ) ].get ( ), mesh.bones [ static_cast < size_t > ( b ) ].name.get ( ) ) || imported.bone_parents [ static_cast < size_t > ( b ) ] != mesh.bones [ static_cast < size_t > ( b ) ].parent )
					failure = L"a joint name or parent changed";

			for ( int32_t v = 0; !failure && v < mesh.vertices.count ( ); v++ ) {

				const assets::model_vertex& vertex = mesh.vertices [ static_cast < size_t > ( v ) ];
				float source [ 3 ] = { };

				assets::view_to_source ( vertex.position, source );

				for ( int32_t k = 0; k < 3 && !failure; k++ )
					if ( math::abs ( imported.positions [ static_cast < size_t > ( v ) * 3 + k ] - source [ k ] ) > tolerance * base::max ( 1.0f, math::abs ( source [ k ] ) ) )
						failure = L"a position changed";

				for ( int32_t k = 0; k < 2 && !failure; k++ ) {

					if ( !( vertex.uv [ k ] == vertex.uv [ k ] ) || math::abs ( vertex.uv [ k ] ) > 1e30f ) {

						odd_uvs++;

						continue;

					}

					if ( math::abs ( imported.uvs [ static_cast < size_t > ( v ) * 2 + k ] - vertex.uv [ k ] ) > tolerance * base::max ( 1.0f, math::abs ( vertex.uv [ k ] ) ) )
						failure = L"a UV changed";

				}

				for ( int32_t k = 0; mesh.skinned && k < 4 && !failure; k++ ) {

					bool live = vertex.weights [ k ] > 0.0f;
					int32_t joint = imported.joints [ static_cast < size_t > ( v ) * 4 + k ];

					if ( live && ( joint != vertex.bones [ k ] || math::abs ( imported.weights [ static_cast < size_t > ( v ) * 4 + k ] - vertex.weights [ k ] ) > tolerance + 1e-6f ) )
						failure = L"a skin weight changed";

				}

			}

		}

		if ( failure ) {

			if ( listed++ < 30 )
				append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

		} else {

			passed++;
			vertices += mesh.vertices.count ( );
			triangles += lod_triangles;

		}

	}

	append ( report, base::writer ( ).add ( L"models with a mesh " ).number ( tested ).add ( L" written as keyvalues2 and binary 5 DMX, read back and turned into an import with every vertex, UV, LOD 0 triangle, joint and weight " ).number ( passed ).add ( L" vertices " ).number ( vertices ).add ( L" triangles " ).number ( triangles ).add ( L" text bytes " ).number ( text_bytes ).add ( L" binary bytes " ).number ( binary_bytes ).add ( L" stored UV values that are not finite numbers " ).number ( odd_uvs ) );
	write_text ( out_path, report );

	return true;

}

#endif