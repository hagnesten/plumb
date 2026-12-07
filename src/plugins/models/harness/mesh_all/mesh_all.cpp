#ifdef PLUMB_HARNESS

#include "plugins/models/harness/mesh_all/mesh_all.h"
#include "plugins/models/tools/mesh/mesh.h"
#include "plugins/models/tools/save/save.h"
#include "plugins/shared/harness/harness.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_mesh_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-mesh-all" );
	const wchar_t* out_path = argument ( L"--model-out" );
	const wchar_t* work = argument ( L"--model-work" );

	if ( !archive_path || !out_path || !work )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t editable = 0;
	int32_t passed = 0;
	int32_t no_mesh = 0;
	int32_t listed = 0;
	int64_t moved_total = 0;
	int64_t deleted_total = 0;
	int32_t no_embedded = 0;
	int32_t read_failed = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"meshes", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	const float offset [ 3 ] = { 1.0f, 2.0f, 3.0f };
	const float expected [ 3 ] = { 1.0f, 3.0f, -2.0f };

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) )
			continue;

		models++;

		base::list < uint8_t > bytes;
		assets::editable_doc doc;
		assets::editable_doc original;
		assets::model_mesh before;
		base::text problem;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) || !assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), before, problem ) ) {

			no_mesh++;

			if ( listed++ < 40 )
				append ( report, base::writer ( ).add ( L"no mesh loaded " ).add ( entry.path.get ( ) ).add ( L" " ).add ( problem.get ( ) ? problem.get ( ) : L"" ) );

			continue;

		}

		original = doc;

		base::list < assets::mesh_vertex_data > buffers;
		int32_t expected_moves = 0;

		if ( assets::embedded_mesh_count ( doc ) == 0 ) {

			no_mesh++;
			no_embedded++;
			continue;

		}

		if ( !assets::read_mesh_vertices ( doc, 0, buffers ) ) {

			no_mesh++;
			read_failed++;

			if ( listed++ < 15 )
				append ( report, base::writer ( ).add ( L"unreadable mesh " ).add ( entry.path.get ( ) ) );

			continue;

		}

		for ( const assets::mesh_vertex_data& data : buffers )
			expected_moves += data.position_offset >= 0 ? data.count : 0;

		doc_history::doc_step step;

		if ( !expected_moves || !models::transform_mesh_doc ( doc, 0, offset, 1.0f, &step ) ) {

			no_mesh++;

			if ( listed++ < 40 )
				append ( report, base::writer ( ).add ( expected_moves ? L"transform failed " : L"no float positions " ).add ( entry.path.get ( ) ) );

			continue;

		}

		editable++;

		const wchar_t* failure = nullptr;
		base::writer path;
		assets::editable_compare compared;
		base::list < uint8_t > written;
		assets::model_mesh after;
		base::text after_problem;

		if ( !models::model_output_path ( work, entry.path.get ( ), path ) || !models::save_model_to ( doc, path.text ( ) ) )
			failure = L"save";
		else if ( !models::verify_saved_model ( doc, path.text ( ), compared ) )
			failure = L"reload differs";
		else if ( !assets::save_editable_doc ( doc, written ) || !assets::load_vmdl ( written.data ( ), static_cast < uint64_t > ( written.count ( ) ), after, after_problem ) || after.vertices.count ( ) != before.vertices.count ( ) || after.indices.count ( ) != before.indices.count ( ) )
			failure = L"mesh changed shape";

		if ( !failure ) {

			int32_t moved = 0;
			bool exact = true;

			for ( int32_t v = 0; v < before.vertices.count ( ); v++ ) {

				const float* a = before.vertices [ static_cast < size_t > ( v ) ].position;
				const float* b = after.vertices [ static_cast < size_t > ( v ) ].position;

				if ( a [ 0 ] == b [ 0 ] && a [ 1 ] == b [ 1 ] && a [ 2 ] == b [ 2 ] )
					continue;

				moved++;

				for ( int32_t k = 0; k < 3; k++ )
					exact = exact && math::abs ( ( b [ k ] - a [ k ] ) - expected [ k ] ) < 0.002f * base::max ( 1.0f, math::abs ( a [ k ] ) * 0.001f );

			}

			moved_total += moved;

			if ( !exact )
				failure = L"vertices moved by the wrong amount";
			else if ( moved == 0 || moved > expected_moves )
				failure = L"wrong vertices moved";

		}

		if ( !failure ) {

			doc_history::history undo;
			assets::editable_compare back;

			undo.commit ( doc, static_cast < doc_history::doc_step&& > ( step ) );

			if ( !undo.undo ( doc ) || !assets::compare_editable_docs ( original, doc, back ) )
				failure = L"undo differs";

		}

		if ( !failure ) {

			assets::editable_doc picked = original;
			base::list < models::vertex_span > spans;
			base::list < int32_t > selection;
			int32_t total = 0;

			if ( !models::build_vertex_spans ( picked, spans, total ) || total != before.vertices.count ( ) || spans.empty ( ) )
				failure = L"vertex spans differ from the loaded mesh";
			else {

				for ( int32_t v = spans [ 0 ].first; v < spans [ 0 ].first + spans [ 0 ].count; v += 2 )
					selection.push ( v );

				base::list < uint8_t > moved_bytes;
				assets::model_mesh moved;
				base::text moved_problem;

				if ( !models::move_vertices_doc ( picked, spans, selection, offset, 1.0f, nullptr ) || !assets::save_editable_doc ( picked, moved_bytes ) || !assets::load_vmdl ( moved_bytes.data ( ), static_cast < uint64_t > ( moved_bytes.count ( ) ), moved, moved_problem ) || moved.vertices.count ( ) != before.vertices.count ( ) )
					failure = L"vertex move failed";
				else {

					for ( int32_t v = 0; v < before.vertices.count ( ) && !failure; v++ ) {

						bool chosen = v >= spans [ 0 ].first && v < spans [ 0 ].first + spans [ 0 ].count && ( ( v - spans [ 0 ].first ) % 2 ) == 0;
						const float* a = before.vertices [ static_cast < size_t > ( v ) ].position;
						const float* b = moved.vertices [ static_cast < size_t > ( v ) ].position;

						for ( int32_t k = 0; k < 3; k++ ) {

							float shift = chosen ? expected [ k ] : 0.0f;

							if ( math::abs ( ( b [ k ] - a [ k ] ) - shift ) > 0.002f * base::max ( 1.0f, math::abs ( a [ k ] ) * 0.001f ) )
								failure = L"vertex move touched the wrong vertices";

						}

					}

				}

			}

		}

		if ( !failure ) {

			assets::editable_doc cut = original;
			base::list < models::vertex_span > spans;
			base::list < int32_t > selection;
			int32_t total = 0;

			models::build_vertex_spans ( cut, spans, total );

			for ( int32_t v = spans [ 0 ].first; v < spans [ 0 ].first + spans [ 0 ].count; v++ )
				selection.push ( v );

			doc_history::doc_step cut_step;
			int32_t removed = models::delete_faces_doc ( cut, spans, selection, &cut_step );
			base::list < uint8_t > cut_bytes;
			assets::model_mesh after_cut;
			base::text cut_problem;
			int32_t live_before = models::count_live_triangles ( before );

			if ( removed > 0 ) {

				deleted_total += removed;

				if ( !assets::save_editable_doc ( cut, cut_bytes ) || !assets::load_vmdl ( cut_bytes.data ( ), static_cast < uint64_t > ( cut_bytes.count ( ) ), after_cut, cut_problem ) )
					failure = L"face delete did not reload";
				else if ( after_cut.indices.count ( ) != before.indices.count ( ) || after_cut.vertices.count ( ) != before.vertices.count ( ) || models::count_live_triangles ( after_cut ) != live_before - removed )
					failure = L"face delete removed the wrong faces";
				else {

					doc_history::history undo;
					assets::editable_compare back;

					undo.commit ( cut, static_cast < doc_history::doc_step&& > ( cut_step ) );

					if ( !undo.undo ( cut ) || !assets::compare_editable_docs ( original, cut, back ) )
						failure = L"face delete undo differs";

				}

			}

		}

		if ( !failure )
			passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" with an editable mesh " ).number ( editable ).add ( L" moved, saved, reloaded identically, moved exactly, undone exactly and with every other vertex of one buffer moved alone " ).number ( passed ).add ( L" vertices moved " ).number ( moved_total ).add ( L" faces deleted and undone " ).number ( deleted_total ).add ( L" without editable meshes " ).number ( no_mesh ).add ( L" (no embedded mesh " ).number ( no_embedded ).add ( L", unreadable " ).number ( read_failed ).add ( L")" ) );
	write_text ( out_path, report );

	return true;

}

#endif