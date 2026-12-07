#ifdef PLUMB_HARNESS

#include "plugins/models/harness/meshopt_all/meshopt_all.h"
#include "plugins/shared/harness/harness.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/meshopt/meshopt.h"
#include "assets/meshopt_encode/meshopt_encode.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_meshopt_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-meshopt-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t with_meshes = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int64_t vertex_buffers = 0;
	int64_t index_buffers = 0;
	int64_t vertex_same = 0;
	int64_t index_same = 0;
	int64_t index_exact = 0;
	int64_t vertex_v1 = 0;
	int64_t plain_buffers = 0;
	int64_t original_bytes = 0;
	int64_t encoded_bytes = 0;
	int64_t vertices = 0;
	int64_t indices = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"meshopt", archive ) ) {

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
		assets::editable_doc doc;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
			continue;

		int32_t meshes = assets::embedded_mesh_count ( doc );

		if ( meshes <= 0 )
			continue;

		with_meshes++;

		const wchar_t* failure = nullptr;

		for ( int32_t m = 0; m < meshes && !failure; m++ ) {

			base::list < assets::mesh_vertex_data > vertex_list;
			base::list < assets::mesh_index_data > index_list;

			assets::read_mesh_vertices ( doc, m, vertex_list );
			assets::read_mesh_indices ( doc, m, index_list );

			for ( const assets::mesh_vertex_data& data : vertex_list ) {

				if ( failure )
					break;

				if ( !data.meshopt ) {

					plain_buffers++;
					continue;

				}

				base::list < uint8_t > encoded;
				base::list < uint8_t > decoded;

				assets::encode_vertices ( data.bytes.data ( ), data.count, data.stride, data.version, encoded );

				if ( !assets::decode_vertices ( encoded.data ( ), static_cast < uint64_t > ( encoded.count ( ) ), data.count, data.stride, decoded ) || decoded.count ( ) != data.bytes.count ( ) ) {

					failure = L"vertex buffer did not decode back";
					break;

				}

				for ( int32_t k = 0; k < decoded.count ( ) && !failure; k++ )
					if ( decoded [ static_cast < size_t > ( k ) ] != data.bytes [ static_cast < size_t > ( k ) ] )
						failure = L"vertex buffer decoded to different bytes";

				const base::list < uint8_t >& raw = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;
				int64_t original = data.descriptor >= 0 ? assets::raw_u32 ( raw, static_cast < uint64_t > ( data.descriptor ) + 20 ) : raw.count ( );
				bool same = data.descriptor < 0 && raw.count ( ) == encoded.count ( );

				for ( int32_t k = 0; same && k < raw.count ( ); k++ )
					same = raw [ static_cast < size_t > ( k ) ] == encoded [ static_cast < size_t > ( k ) ];

				vertex_buffers++;
				vertex_v1 += data.version == 1 ? 1 : 0;
				vertex_same += same ? 1 : 0;
				vertices += data.count;
				original_bytes += original;
				encoded_bytes += encoded.count ( );

			}

			for ( const assets::mesh_index_data& data : index_list ) {

				if ( failure )
					break;

				if ( !data.meshopt ) {

					plain_buffers++;
					continue;

				}

				base::list < uint8_t > encoded;
				base::list < uint32_t > decoded;

				assets::encode_indices ( data.values.data ( ), data.values.count ( ), data.version, encoded );

				if ( !assets::decode_indices ( encoded.data ( ), static_cast < uint64_t > ( encoded.count ( ) ), data.count, decoded ) || decoded.count ( ) != data.values.count ( ) ) {

					failure = L"index buffer did not decode back";
					break;

				}

				if ( !assets::same_triangles ( data.values.data ( ), decoded.data ( ), data.values.count ( ) ) )
					failure = L"index buffer decoded to different triangles";

				bool exact = true;

				for ( int32_t k = 0; exact && k < decoded.count ( ); k++ )
					exact = decoded [ static_cast < size_t > ( k ) ] == data.values [ static_cast < size_t > ( k ) ];

				index_exact += exact ? 1 : 0;

				const base::list < uint8_t >& raw = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;
				int64_t original = data.descriptor >= 0 ? assets::raw_u32 ( raw, static_cast < uint64_t > ( data.descriptor ) + 20 ) : raw.count ( );
				bool same = data.descriptor < 0 && raw.count ( ) == encoded.count ( );

				for ( int32_t k = 0; same && k < raw.count ( ); k++ )
					same = raw [ static_cast < size_t > ( k ) ] == encoded [ static_cast < size_t > ( k ) ];

				index_buffers++;
				index_same += same ? 1 : 0;
				indices += data.count;
				original_bytes += original;
				encoded_bytes += encoded.count ( );

			}

		}

		if ( !failure )
			passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" with meshes " ).number ( with_meshes ).add ( L" every meshopt buffer re-encoded and decoded back to the same vertices and triangles " ).number ( passed ).add ( L" vertex buffers " ).number ( vertex_buffers ).add ( L" in version 1 " ).number ( vertex_v1 ).add ( L" byte-identical " ).number ( vertex_same ).add ( L" index buffers " ).number ( index_buffers ).add ( L" byte-identical " ).number ( index_same ).add ( L" same triangles in the same rotation " ).number ( index_exact ).add ( L" plain buffers " ).number ( plain_buffers ).add ( L" vertices " ).number ( vertices ).add ( L" indices " ).number ( indices ).add ( L" bytes original " ).number ( original_bytes ).add ( L" encoded " ).number ( encoded_bytes ) );
	write_text ( out_path, report );

	return true;

}

#endif