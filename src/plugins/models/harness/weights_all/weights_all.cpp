#ifdef PLUMB_HARNESS

#include "plugins/models/harness/weights_all/weights_all.h"
#include "plugins/models/tools/weights/weights.h"
#include "plugins/models/tools/mesh/mesh.h"
#include "plugins/shared/harness/harness.h"
#include "plugins/shared/doc_history/doc_history.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_weights_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-weights-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models_seen = 0;
	int32_t skinned = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int64_t checked = 0;
	int64_t not_writable = 0;
	int64_t transfers_exact = 0;
	int64_t mirrored = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"weights", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	const models::weight_op ops [ 8 ] = { models::weight_op::NORMALIZE, models::weight_op::ADD, models::weight_op::SUBTRACT, models::weight_op::SET, models::weight_op::SMOOTH, models::weight_op::MIRROR, models::weight_op::AUTO, models::weight_op::TRANSFER };

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) )
			continue;

		models_seen++;

		base::list < uint8_t > bytes;
		assets::editable_doc doc;
		assets::model_mesh mesh;
		base::text problem;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) || !assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, problem ) || !mesh.skinned )
			continue;

		base::list < models::vertex_span > spans;
		int32_t total = 0;

		if ( !models::build_vertex_spans ( doc, spans, total ) || total != mesh.vertices.count ( ) )
			continue;

		skinned++;

		base::list < int32_t > selection;
		base::list < bool > writable;

		for ( int32_t v = 0; v < total; v++ )
			writable.push ( false );

		for ( int32_t m = 0; m < assets::embedded_mesh_count ( doc ); m++ ) {

			base::list < assets::mesh_vertex_data > buffers;

			assets::read_mesh_vertices ( doc, m, buffers );

			for ( const assets::mesh_vertex_data& data : buffers )
				for ( const models::vertex_span& span : spans )
					if ( span.mesh == m && span.buffer == data.buffer && data.index_offset >= 0 && data.weight_offset >= 0 )
						for ( int32_t v = span.first; v < span.first + span.count && v < total; v++ )
							writable [ static_cast < size_t > ( v ) ] = true;

		}

		for ( const models::vertex_span& span : spans )
			if ( span.mesh == 0 )
				for ( int32_t v = span.first; v < span.first + span.count && v < total; v++ )
					selection.push ( v );

		base::list < float > bone_totals;

		for ( int32_t b = 0; b < mesh.bones.count ( ); b++ )
			bone_totals.push ( 0.0f );

		for ( int32_t v : selection )
			for ( int32_t k = 0; k < 4; k++ )
				if ( mesh.vertices [ static_cast < size_t > ( v ) ].bones [ k ] < mesh.bones.count ( ) )
					bone_totals [ mesh.vertices [ static_cast < size_t > ( v ) ].bones [ k ] ] += mesh.vertices [ static_cast < size_t > ( v ) ].weights [ k ];

		int32_t bone = 0;

		for ( int32_t b = 1; b < bone_totals.count ( ); b++ )
			if ( bone_totals [ static_cast < size_t > ( b ) ] > bone_totals [ static_cast < size_t > ( bone ) ] )
				bone = b;

		for ( assets::editable_block& block : doc.blocks )
			block.changed = false;

		assets::editable_doc original = doc;
		doc_history::history history;
		const wchar_t* failure = nullptr;

		for ( int32_t o = 0; o < 8 && !failure; o++ ) {

			base::list < assets::vertex_weights > before;
			base::list < assets::vertex_weights > expected;

			models::read_mesh_weights ( mesh, before );

			if ( !models::compute_weight_op ( mesh, spans, selection, ops [ o ], bone, o == 3 ? 0.5f : 0.25f, 0, expected ) ) {

				failure = L"a weight edit could not be computed";

				break;

			}

			if ( ops [ o ] == models::weight_op::TRANSFER ) {

				for ( int32_t v : selection )
					if ( writable [ static_cast < size_t > ( v ) ] && assets::same_weights ( expected [ static_cast < size_t > ( v ) ], before [ static_cast < size_t > ( v ) ], 0.0001f ) )
						transfers_exact++;
					else if ( writable [ static_cast < size_t > ( v ) ] )
						failure = L"transfer from the same mesh changed a weight";

			}

			doc_history::doc_step step;

			models::write_weights_doc ( doc, spans, selection, expected, &step );
			history.commit ( doc, static_cast < doc_history::doc_step&& > ( step ) );

			base::list < uint8_t > saved;
			assets::model_mesh after;
			base::text after_problem;

			if ( !assets::save_editable_doc ( doc, saved ) || !assets::load_vmdl ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), after, after_problem ) || after.vertices.count ( ) != total ) {

				failure = L"model did not reload after a weight edit";

				break;

			}

			base::list < assets::vertex_weights > reloaded;

			models::read_mesh_weights ( after, reloaded );

			for ( int32_t v : selection ) {

				if ( failure )
					break;

				const assets::vertex_weights& got = reloaded [ static_cast < size_t > ( v ) ];

				if ( !writable [ static_cast < size_t > ( v ) ] ) {

					not_writable += o == 0 ? 1 : 0;

					if ( !assets::same_weights ( got, before [ static_cast < size_t > ( v ) ], 0.0001f ) )
						failure = L"a vertex without weight data changed";

					continue;

				}

				checked++;

				if ( !assets::same_weights ( got, expected [ static_cast < size_t > ( v ) ], 0.6f / 255.0f ) )
					failure = L"reloaded weights differ from the edit";
				else if ( math::abs ( assets::weight_sum ( got ) - 1.0f ) > 0.002f )
					failure = L"weights do not sum to one";

				if ( !failure && ops [ o ] == models::weight_op::ADD && assets::weight_of ( got, bone ) + 2.0f / 255.0f < base::min ( 1.0f, assets::weight_of ( before [ static_cast < size_t > ( v ) ], bone ) + 0.25f ) && assets::weight_of ( before [ static_cast < size_t > ( v ) ], bone ) > 0.0f )
					failure = L"add did not raise the bone's weight";

				if ( !failure && ops [ o ] == models::weight_op::SET && assets::weight_of ( before [ static_cast < size_t > ( v ) ], bone ) < 1.0f - 0.5f / 255.0f && math::abs ( assets::weight_of ( got, bone ) - 0.5f ) > 2.0f / 255.0f )
					failure = L"set did not give the bone half the weight";

				if ( !failure && ops [ o ] == models::weight_op::MIRROR && !assets::same_weights ( got, before [ static_cast < size_t > ( v ) ], 0.0001f ) )
					mirrored++;

			}

			for ( int32_t v = 0; v < total && !failure; v++ ) {

				bool selected = false;

				for ( const models::vertex_span& span : spans )
					selected = selected || ( span.mesh == 0 && v >= span.first && v < span.first + span.count );

				if ( !selected && !assets::same_weights ( reloaded [ static_cast < size_t > ( v ) ], before [ static_cast < size_t > ( v ) ], 0.0001f ) )
					failure = L"an unselected vertex changed";

			}

			mesh = static_cast < assets::model_mesh&& > ( after );

		}

		if ( !failure ) {

			base::list < uint8_t > saved;
			assets::editable_doc reloaded;
			assets::editable_compare compared;

			if ( !assets::save_editable_doc ( doc, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) )
				failure = L"did not reload identically";

		}

		if ( !failure ) {

			assets::editable_compare back;

			bool undoing = true;

			while ( undoing )
				undoing = history.undo ( doc );

			if ( !assets::compare_editable_docs ( original, doc, back ) )
				failure = L"undo differs";

		}

		if ( !failure )
			passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models_seen ).add ( L" skinned " ).number ( skinned ).add ( L" normalized, added to, subtracted from, set, smoothed, mirrored, auto-weighted and transferred, each reloaded with exactly the computed weights summing to one and nothing else changed, saved identically and undone exactly " ).number ( passed ).add ( L" vertex checks " ).number ( checked ).add ( L" vertices without weight data left alone " ).number ( not_writable ).add ( L" self-transfers exact " ).number ( transfers_exact ).add ( L" vertices changed by mirroring " ).number ( mirrored ) );
	write_text ( out_path, report );

	return true;

}

#endif