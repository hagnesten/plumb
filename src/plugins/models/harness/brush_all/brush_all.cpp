#ifdef PLUMB_HARNESS

#include "plugins/models/harness/brush_all/brush_all.h"
#include "plugins/models/tools/brush/brush.h"
#include "plugins/models/tools/weights/weights.h"
#include "plugins/models/tools/mesh/mesh.h"
#include "plugins/shared/harness/harness.h"
#include "plugins/shared/doc_history/doc_history.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_brush_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-brush-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t skinned = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int64_t painted = 0;
	int32_t one_bone = 0;
	int32_t unmatched = 0;
	int32_t unwritable = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"brush", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) )
			continue;

		base::list < uint8_t > bytes;
		assets::editable_doc doc;
		assets::model_mesh mesh;
		base::text problem;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) || !assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, problem ) || !mesh.skinned )
			continue;

		if ( mesh.bones.count ( ) < 2 ) {

			one_bone++;

			continue;

		}

		base::list < models::vertex_span > spans;
		int32_t total = 0;

		if ( !models::build_vertex_spans ( doc, spans, total ) || total != mesh.vertices.count ( ) || spans.empty ( ) ) {

			unmatched++;

			continue;

		}

		base::list < uint8_t > writable;

		writable.fill ( static_cast < size_t > ( total ), 0 );

		for ( int32_t m = 0; m < assets::embedded_mesh_count ( doc ); m++ ) {

			base::list < assets::mesh_vertex_data > buffers;

			assets::read_mesh_vertices ( doc, m, buffers );

			for ( const assets::mesh_vertex_data& data : buffers )
				for ( const models::vertex_span& span : spans )
					if ( span.mesh == m && span.buffer == data.buffer && data.index_offset >= 0 && data.weight_offset >= 0 )
						for ( int32_t v = span.first; v < span.first + span.count && v < total; v++ )
							writable [ static_cast < size_t > ( v ) ] = 1;

		}

		int32_t center = -1;

		for ( int32_t v = 0; v < total && center < 0; v++ )
			if ( writable [ static_cast < size_t > ( v ) ] )
				center = v;

		if ( center < 0 ) {

			unwritable++;

			continue;

		}

		skinned++;

		float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
		float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

		for ( const assets::model_vertex& vertex : mesh.vertices )
			for ( int32_t k = 0; k < 3; k++ ) {

				low [ k ] = base::min ( low [ k ], vertex.position [ k ] );
				high [ k ] = base::max ( high [ k ], vertex.position [ k ] );

			}

		float radius = base::max ( base::max ( high [ 0 ] - low [ 0 ], high [ 1 ] - low [ 1 ] ), high [ 2 ] - low [ 2 ] ) * 0.2f + 0.01f;
		int32_t bone = mesh.bones.count ( ) - 1;
		base::list < assets::vertex_weights > before;
		base::list < assets::vertex_weights > values;
		base::list < int32_t > touched;
		const float* c = mesh.vertices [ static_cast < size_t > ( center ) ].position;
		float middle [ 3 ] = { c [ 0 ], c [ 1 ], c [ 2 ] };
		const wchar_t* failure = nullptr;

		models::read_mesh_weights ( mesh, before );
		values = before;

		for ( int32_t pass = 0; pass < 2 && !failure; pass++ ) {

			bool subtract = pass == 1;
			base::list < assets::vertex_weights > start = values;

			if ( models::paint_weights ( mesh, middle, radius, bone, 0.3f, subtract, values, touched ) <= 0 ) {

				failure = L"the brush touched nothing";

				break;

			}

			for ( int32_t v = 0; v < total && !failure; v++ ) {

				const float* p = mesh.vertices [ static_cast < size_t > ( v ) ].position;
				float d = math::sqrt ( ( p [ 0 ] - middle [ 0 ] ) * ( p [ 0 ] - middle [ 0 ] ) + ( p [ 1 ] - middle [ 1 ] ) * ( p [ 1 ] - middle [ 1 ] ) + ( p [ 2 ] - middle [ 2 ] ) * ( p [ 2 ] - middle [ 2 ] ) );
				float was = assets::weight_of ( start [ static_cast < size_t > ( v ) ], bone );
				float now = assets::weight_of ( values [ static_cast < size_t > ( v ) ], bone );

				if ( d >= radius && !assets::same_weights ( start [ static_cast < size_t > ( v ) ], values [ static_cast < size_t > ( v ) ], 0.0f ) )
					failure = L"a vertex outside the brush changed";
				else if ( d < radius * 0.5f && ( subtract ? now > was + 1e-4f : now < was - 1e-4f ) )
					failure = L"the bone's weight moved the wrong way inside the brush";
				else if ( d < radius && math::abs ( assets::weight_sum ( values [ static_cast < size_t > ( v ) ] ) - 1.0f ) > 0.002f && assets::weight_sum ( values [ static_cast < size_t > ( v ) ] ) > 0.0f )
					failure = L"painted weights do not sum to one";

			}

		}

		base::list < int32_t > all;

		for ( int32_t v = 0; v < total; v++ )
			if ( !assets::same_weights ( before [ static_cast < size_t > ( v ) ], values [ static_cast < size_t > ( v ) ], 0.0f ) && writable [ static_cast < size_t > ( v ) ] )
				all.push ( v );

		base::list < uint8_t > original;

		for ( assets::editable_block& block : doc.blocks )
			block.changed = false;

		assets::save_editable_doc ( doc, original );

		if ( !failure && !all.empty ( ) ) {

			doc_history::history history;
			doc_history::doc_step step;
			int32_t written = models::write_weights_doc ( doc, spans, all, values, &step );
			base::list < uint8_t > saved;
			assets::model_mesh after;
			base::list < assets::vertex_weights > reloaded;

			history.commit ( doc, static_cast < doc_history::doc_step&& > ( step ) );
			assets::save_editable_doc ( doc, saved );

			if ( written <= 0 || !assets::load_vmdl ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), after, problem ) )
				failure = L"the painted model does not reload";
			else {

				models::read_mesh_weights ( after, reloaded );

				for ( int32_t v : all )
					if ( !failure && !assets::same_weights ( reloaded [ static_cast < size_t > ( v ) ], values [ static_cast < size_t > ( v ) ], 0.6f / 255.0f ) )
						failure = L"reloaded weights differ from the painted ones";

				for ( int32_t v = 0; v < total && !failure; v++ )
					if ( !writable [ static_cast < size_t > ( v ) ] && !assets::same_weights ( reloaded [ static_cast < size_t > ( v ) ], before [ static_cast < size_t > ( v ) ], 0.0001f ) )
						failure = L"a vertex without weight data changed";

				painted += all.count ( );

			}

			history.undo ( doc );

			base::list < uint8_t > restored;

			assets::save_editable_doc ( doc, restored );

			bool same = restored.count ( ) == original.count ( );

			for ( int32_t b = 0; same && b < restored.count ( ); b++ )
				same = restored [ static_cast < size_t > ( b ) ] == original [ static_cast < size_t > ( b ) ];

			if ( !failure && !same )
				failure = L"undo does not restore the original bytes";

		}

		if ( failure ) {

			if ( listed++ < 40 )
				append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

		} else
			passed++;

	}

	append ( report, base::writer ( ).add ( L"skinned models " ).number ( skinned ).add ( L" painted, subtracted, reloaded and undone exactly " ).number ( passed ).add ( L" vertices painted " ).number ( painted ).add ( L" skipped: one bone " ).number ( one_bone ).add ( L" vertex count mismatch " ).number ( unmatched ).add ( L" no weight data " ).number ( unwritable ) );
	write_text ( out_path, report );

	return true;

}

#endif