#ifdef PLUMB_HARNESS

#include "plugins/models/harness/normals_all/normals_all.h"
#include "plugins/shared/harness/harness.h"
#include "assets/normals/normals.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_normals_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-normals-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	normal_tally tallies [ normal_format_slots ];
	int32_t models = 0;
	int32_t with_normals = 0;
	int32_t listed = 0;
	int64_t total_calls = 0;
	int64_t meshlet_calls = 0;
	int64_t morph_calls = 0;
	int32_t meshlet_examples = 0;
	int32_t morph_examples = 0;
	int32_t morph_meshes = 0;
	int32_t morph_fit_largest = 0;
	int32_t morph_fit_total = 0;
	int32_t morph_listed = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"normals", archive ) ) {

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

		bool any = false;
		int32_t control = assets::control_block ( doc );

		for ( int32_t m = 0; control >= 0 && m < assets::embedded_mesh_count ( doc ); m++ ) {

			const assets::kv3_tree& ctrl = doc.blocks [ static_cast < size_t > ( control ) ].tree;
			int32_t meshes_node = assets::tree_child ( ctrl, ctrl.root, L"embedded_meshes" );
			int32_t embedded = ctrl.items [ static_cast < size_t > ( meshes_node ) ].children [ static_cast < size_t > ( m ) ];
			int32_t morph = static_cast < int32_t > ( assets::tree_number ( ctrl, embedded, L"m_nMorphBlock", assets::tree_number ( ctrl, embedded, L"morph_block", -1.0 ) ) );
			base::list < assets::mesh_vertex_data > buffers;

			if ( morph < 0 || morph >= doc.blocks.count ( ) || !doc.blocks [ static_cast < size_t > ( morph ) ].structured || !assets::read_mesh_vertices ( doc, m, buffers ) )
				continue;

			const assets::kv3_tree& morph_tree = doc.blocks [ static_cast < size_t > ( morph ) ].tree;
			int64_t cells = static_cast < int64_t > ( assets::tree_number ( morph_tree, morph_tree.root, L"m_nWidth", 0.0 ) ) * static_cast < int64_t > ( assets::tree_number ( morph_tree, morph_tree.root, L"m_nHeight", 0.0 ) );
			int64_t largest = 0;
			int64_t total = 0;

			for ( const assets::mesh_vertex_data& data : buffers ) {

				largest = base::max ( largest, static_cast < int64_t > ( data.count ) );
				total += data.count;

			}

			morph_meshes++;
			morph_fit_largest += largest <= cells ? 1 : 0;
			morph_fit_total += total <= cells ? 1 : 0;

			if ( morph_listed++ < 8 )
				append ( report, base::writer ( ).add ( L"morph mesh cells " ).number ( cells ).add ( L" largest buffer " ).number ( largest ).add ( L" all buffers " ).number ( total ).add ( L" buffers " ).number ( buffers.count ( ) ).add ( L" " ).add ( entry.path.get ( ) ) );

		}

		for ( int32_t m = 0; m < assets::embedded_mesh_count ( doc ); m++ ) {

			base::list < assets::mesh_vertex_data > vertex_list;
			base::list < assets::topology_call > calls;

			if ( !assets::read_mesh_vertices ( doc, m, vertex_list ) || !assets::read_topology_calls ( doc, m, calls ) )
				continue;

			for ( const assets::topology_call& call : calls ) {

				total_calls++;
				meshlet_calls += call.meshlets ? 1 : 0;
				morph_calls += call.morphs ? 1 : 0;

				if ( call.meshlets && meshlet_examples < 5 ) {

					meshlet_examples++;
					append ( report, base::writer ( ).add ( L"meshlet call in " ).add ( entry.path.get ( ) ) );

				}

				if ( call.morphs && morph_examples < 5 ) {

					morph_examples++;
					append ( report, base::writer ( ).add ( L"morph call in " ).add ( entry.path.get ( ) ) );

				}

				const assets::mesh_vertex_data* data = nullptr;
				assets::topology_mesh mesh;
				base::list < float > geometric;

				for ( const assets::mesh_vertex_data& candidate : vertex_list )
					if ( candidate.buffer == call.vertex_buffer )
						data = &candidate;

				if ( !data || data->normal_offset < 0 || !assets::read_topology_mesh ( doc, call, mesh ) )
					continue;

				assets::geometric_normals ( mesh, geometric );

				normal_tally& tally = tallies [ base::clamp ( data->normal_format, 0, normal_format_slots - 1 ) ];
				base::list < uint8_t > used;

				used.fill ( static_cast < size_t > ( data->count ), 0 );

				for ( uint32_t corner : mesh.triangles )
					if ( corner < static_cast < uint32_t > ( data->count ) )
						used [ corner ] = 1;

				for ( int32_t v = 0; v < data->count; v++ ) {

					if ( !used [ static_cast < size_t > ( v ) ] )
						continue;

					const float* g = geometric.data ( ) + static_cast < size_t > ( v ) * 3;
					float g_length = g [ 0 ] * g [ 0 ] + g [ 1 ] * g [ 1 ] + g [ 2 ] * g [ 2 ];

					if ( g_length < 0.5f )
						continue;

					const uint8_t* vertex = data->bytes.data ( ) + static_cast < size_t > ( v ) * data->stride;
					float normal [ 3 ] = { };
					float tangent [ 3 ] = { };
					float sign = 1.0f;

					if ( !assets::decode_vertex_normal ( vertex, data->normal_offset, data->normal_format, normal, tangent, sign ) )
						continue;

					float dot = normal [ 0 ] * g [ 0 ] + normal [ 1 ] * g [ 1 ] + normal [ 2 ] * g [ 2 ];
					uint8_t copy [ 16 ] = { };

					for ( int32_t b = 0; b < 16 && data->normal_offset + b < data->stride; b++ )
						copy [ b ] = vertex [ data->normal_offset + b ];

					assets::encode_vertex_normal ( copy, 0, data->normal_format, normal, tangent, sign );

					bool same = true;
					int32_t width = data->normal_format == assets::format_r32_uint || data->normal_format == assets::format_rgba8_unorm || data->normal_format == assets::format_rgba8_uint ? 4 : 12;

					for ( int32_t b = 0; b < width && data->normal_offset + b < data->stride; b++ )
						same = same && copy [ b ] == vertex [ data->normal_offset + b ];

					float again [ 3 ] = { };
					float again_tangent [ 3 ] = { };
					float again_sign = 1.0f;

					assets::decode_vertex_normal ( copy, 0, data->normal_format, again, again_tangent, again_sign );

					float normal_gap = 0.0f;
					float tangent_gap = 0.0f;

					for ( int32_t k = 0; k < 3; k++ ) {

						normal_gap = base::max ( normal_gap, math::abs ( again [ k ] - normal [ k ] ) );
						tangent_gap = base::max ( tangent_gap, math::abs ( again_tangent [ k ] - tangent [ k ] ) );

					}

					bool equivalent = normal_gap < 1e-4f && tangent_gap < 1e-3f && again_sign == sign;
					bool compressed = data->normal_format == assets::format_rgba8_unorm || data->normal_format == assets::format_rgba8_uint;

					if ( compressed && ( !assets::compressed_pair_canonical ( vertex [ data->normal_offset ], vertex [ data->normal_offset + 1 ] ) || !assets::compressed_pair_canonical ( vertex [ data->normal_offset + 2 ], vertex [ data->normal_offset + 3 ] ) ) ) {

						tally.outside++;

						continue;

					}

					tally.equivalent += equivalent ? 1 : 0;
					tally.orthogonal += math::abs ( normal [ 0 ] * tangent [ 0 ] + normal [ 1 ] * tangent [ 1 ] + normal [ 2 ] * tangent [ 2 ] ) < 0.05f ? 1 : 0;
					tally.vertices++;
					tally.agree += dot > 0.5f ? 1 : 0;
					tally.flipped += dot < -0.5f ? 1 : 0;
					tally.exact += same ? 1 : 0;
					tally.dot_total += dot;
					any = true;

					if ( !equivalent && listed < 12 ) {

						listed++;
						append ( report, base::writer ( ).add ( L"reencode differs format " ).number ( data->normal_format ).add ( L" bytes " ).hex ( vertex [ data->normal_offset ], 2 ).add ( L" " ).hex ( vertex [ data->normal_offset + 1 ], 2 ).add ( L" " ).hex ( vertex [ data->normal_offset + 2 ], 2 ).add ( L" " ).hex ( vertex [ data->normal_offset + 3 ], 2 ).add ( L" -> " ).hex ( copy [ 0 ], 2 ).add ( L" " ).hex ( copy [ 1 ], 2 ).add ( L" " ).hex ( copy [ 2 ], 2 ).add ( L" " ).hex ( copy [ 3 ], 2 ).add ( L" " ).add ( entry.path.get ( ) ) );

					}

				}

			}

		}

		with_normals += any ? 1 : 0;

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" with decoded normals " ).number ( with_normals ).add ( L" draw calls " ).number ( total_calls ).add ( L" with meshlets " ).number ( meshlet_calls ).add ( L" on morphing meshes " ).number ( morph_calls ).add ( L" morph meshes " ).number ( morph_meshes ).add ( L" whose largest buffer fits the morph grid " ).number ( morph_fit_largest ).add ( L" whose buffers together fit " ).number ( morph_fit_total ) );

	for ( int32_t f = 0; f < normal_format_slots; f++ ) {

		const normal_tally& tally = tallies [ f ];

		if ( !tally.vertices )
			continue;

		append ( report, base::writer ( ).add ( L"format " ).number ( f ).add ( L" vertices " ).number ( tally.vertices ).add ( L" agree " ).number ( tally.agree ).add ( L" flipped " ).number ( tally.flipped ).add ( L" mean dot " ).fixed ( tally.dot_total / static_cast < double > ( tally.vertices ), 4 ).add ( L" reencoded byte for byte " ).number ( tally.exact ).add ( L" decoding the same " ).number ( tally.equivalent ).add ( L" tangent orthogonal " ).number ( tally.orthogonal ).add ( L" stored outside the encodable range " ).number ( tally.outside ) );

	}

	write_text ( out_path, report );

	return true;

}

#endif