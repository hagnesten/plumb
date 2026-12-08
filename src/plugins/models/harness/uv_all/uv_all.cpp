#ifdef PLUMB_HARNESS

#include "plugins/models/harness/uv_all/uv_all.h"
#include "plugins/models/tools/uv/uv.h"
#include "plugins/shared/harness/harness.h"
#include "assets/model/model.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_uv_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-uv-all" );
	const wchar_t* out_path = argument ( L"--model-out" );
	const wchar_t* only = argument ( L"--model-filter" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t tried = 0;
	int32_t passed = 0;
	int32_t skipped = 0;
	int32_t no_uvs = 0;
	int32_t listed = 0;
	int64_t triangles = 0;
	int64_t charts = 0;
	int64_t seams = 0;
	double used = 0.0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"uv", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) || ( only && !base::contains_folded ( entry.path.get ( ), only ) ) )
			continue;

		models++;

		base::list < uint8_t > bytes;
		assets::editable_doc doc;
		base::list < assets::topology_call > calls;
		assets::topology_mesh before;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) || !assets::read_topology_calls ( doc, 0, calls ) || calls.empty ( ) || !assets::read_topology_mesh ( doc, calls [ 0 ], before ) )
			continue;

		base::list < float > existing;

		if ( calls [ 0 ].meshlets || calls [ 0 ].morphs ) {

			skipped++;

			continue;

		}

		if ( !models::call_uvs ( doc, calls [ 0 ], existing ) ) {

			no_uvs++;

			continue;

		}

		tried++;

		assets::editable_doc original = doc;
		doc_history::doc_step step;
		models::uv_totals totals;
		base::text problem;
		const wchar_t* failure = nullptr;

		if ( !models::unwrap_doc ( doc, 0, 0, 0.02f, &step, totals, problem ) ) {

			if ( listed++ < 40 )
				append ( report, base::writer ( ).add ( L"FAIL unwrap: " ).add ( problem.get ( ) ).add ( L" " ).add ( entry.path.get ( ) ) );

			continue;

		}

		base::list < uint8_t > saved;
		assets::editable_doc reloaded;
		assets::editable_compare compared;
		base::list < assets::topology_call > after_calls;
		assets::topology_mesh after;
		base::list < float > uvs;

		if ( !assets::save_editable_doc ( doc, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) )
			failure = L"the model does not reload identically";
		else if ( !assets::read_topology_calls ( reloaded, 0, after_calls ) || after_calls.empty ( ) || !assets::read_topology_mesh ( reloaded, after_calls [ 0 ], after ) || !models::call_uvs ( reloaded, after_calls [ 0 ], uvs ) )
			failure = L"the unwrapped mesh does not read back";
		else if ( after.triangles.count ( ) / 3 != totals.triangles || after.vertex_count != before.vertex_count + totals.seam_vertices )
			failure = L"the triangle or vertex count is wrong";

		for ( int32_t k = 0; !failure && k < after.triangles.count ( ); k++ ) {

			uint32_t v = after.triangles [ static_cast < size_t > ( k ) ] - static_cast < uint32_t > ( after_calls [ 0 ].base_vertex );

			if ( v * 2 + 1 >= static_cast < uint32_t > ( uvs.count ( ) ) )
				failure = L"a corner has no UV";
			else if ( uvs [ v * 2 ] < -1e-3f || uvs [ v * 2 ] > 1.001f || uvs [ v * 2 + 1 ] < -1e-3f || uvs [ v * 2 + 1 ] > 1.001f )
				failure = L"a UV is outside the unit square";

		}

		if ( !failure ) {

			doc_history::history undo;
			assets::editable_compare back;

			undo.commit ( doc, static_cast < doc_history::doc_step&& > ( step ) );

			if ( !undo.undo ( doc ) || !assets::compare_editable_docs ( original, doc, back ) )
				failure = L"the unwrap does not undo exactly";

		}

		if ( !failure ) {

			passed++;
			triangles += totals.triangles;
			charts += totals.charts;
			seams += totals.seam_vertices;
			used += totals.used_area;

		} else if ( listed++ < 40 )
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" first draw calls unwrapped " ).number ( tried ).add ( L" with every UV in the unit square, the right counts, an identical reload and an exact undo " ).number ( passed ).add ( L" meshlet or morph calls skipped " ).number ( skipped ).add ( L" calls without texture coordinates " ).number ( no_uvs ).add ( L" triangles " ).number ( triangles ).add ( L" charts " ).number ( charts ).add ( L" seam vertices " ).number ( seams ).add ( L" average square used " ).fixed ( passed ? used / passed * 100.0 : 0.0, 1 ).add ( L"%" ) );
	write_text ( out_path, report );

	return true;

}

#endif