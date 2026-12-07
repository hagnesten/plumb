#ifdef PLUMB_HARNESS

#include "plugins/models/harness/skin_all/skin_all.h"
#include "plugins/models/tools/skin/skin.h"
#include "plugins/models/tools/mesh/mesh.h"
#include "plugins/shared/harness/harness.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_skin_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-skin-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t skinned = 0;
	int32_t passed = 0;
	int32_t skipped = 0;
	int32_t listed = 0;
	int64_t bound_total = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"skins", archive ) ) {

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
		assets::model_mesh before;
		base::text problem;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) || !assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), before, problem ) || !before.skinned || before.bones.count ( ) < 2 )
			continue;

		base::list < models::vertex_span > spans;
		int32_t total = 0;

		if ( !models::build_vertex_spans ( doc, spans, total ) || total != before.vertices.count ( ) || spans.empty ( ) ) {

			skipped++;
			continue;

		}

		assets::editable_doc original = doc;
		base::list < int32_t > selection;
		int32_t target = before.bones.count ( ) - 1;

		for ( int32_t v = spans [ 0 ].first; v < spans [ 0 ].first + base::min ( spans [ 0 ].count, 16 ); v++ )
			selection.push ( v );

		doc_history::doc_step step;
		int32_t bound = models::bind_vertices_doc ( doc, spans, selection, target, &step );

		if ( bound <= 0 ) {

			skipped++;

			if ( listed++ < 20 )
				append ( report, base::writer ( ).add ( L"no blend data " ).add ( entry.path.get ( ) ) );

			continue;

		}

		skinned++;
		bound_total += bound;

		const wchar_t* failure = nullptr;
		base::list < uint8_t > written;
		assets::model_mesh after;
		base::text after_problem;

		if ( !assets::save_editable_doc ( doc, written ) || !assets::load_vmdl ( written.data ( ), static_cast < uint64_t > ( written.count ( ) ), after, after_problem ) || after.vertices.count ( ) != before.vertices.count ( ) )
			failure = L"did not reload";

		for ( int32_t v = 0; !failure && v < before.vertices.count ( ); v++ ) {

			const assets::model_vertex& a = before.vertices [ static_cast < size_t > ( v ) ];
			const assets::model_vertex& b = after.vertices [ static_cast < size_t > ( v ) ];
			bool chosen = v >= spans [ 0 ].first && v < spans [ 0 ].first + base::min ( spans [ 0 ].count, 16 );

			for ( int32_t k = 0; k < 3; k++ )
				if ( a.position [ k ] != b.position [ k ] )
					failure = L"positions changed";

			if ( chosen ) {

				float weight = 0.0f;

				for ( int32_t k = 0; k < 4; k++ )
					if ( b.bones [ k ] == target )
						weight += b.weights [ k ];

				if ( math::abs ( weight - 1.0f ) > 0.01f )
					failure = L"bound vertex is not fully on the bone";

			} else {

				for ( int32_t k = 0; k < 4; k++ )
					if ( a.weights [ k ] > 0.0f && ( a.bones [ k ] != b.bones [ k ] || math::abs ( a.weights [ k ] - b.weights [ k ] ) > 0.002f ) )
						failure = L"another vertex changed its weights";

			}

		}

		if ( !failure ) {

			doc_history::history undo;
			assets::editable_compare back;

			undo.commit ( doc, static_cast < doc_history::doc_step&& > ( step ) );

			if ( !undo.undo ( doc ) || !assets::compare_editable_docs ( original, doc, back ) )
				failure = L"undo differs";

		}

		if ( !failure )
			passed++;
		else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" skinned and bound " ).number ( skinned ).add ( L" reloaded with exactly the bound vertices on the new bone, others untouched, and undone exactly " ).number ( passed ).add ( L" vertices bound " ).number ( bound_total ).add ( L" skinned but not bindable " ).number ( skipped ) );
	write_text ( out_path, report );

	return true;

}

#endif