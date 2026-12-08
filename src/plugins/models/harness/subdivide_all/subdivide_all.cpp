#ifdef PLUMB_HARNESS

#include "plugins/models/harness/subdivide_all/subdivide_all.h"
#include "plugins/models/tools/subdivide/subdivide.h"
#include "plugins/shared/harness/harness.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

int32_t harness::welded_open_edges ( const float* positions, int32_t count, const base::list < uint32_t >& triangles ) {

	base::list < int32_t > order;
	base::list < int32_t > weld;
	base::list < uint64_t > keys;

	for ( int32_t v = 0; v < count; v++ )
		order.push ( v );

	base::sort ( order.data ( ), order.count ( ), [ & ] ( int32_t a, int32_t b ) {

		for ( int32_t k = 0; k < 3; k++ )
			if ( positions [ a * 3 + k ] != positions [ b * 3 + k ] )
				return positions [ a * 3 + k ] < positions [ b * 3 + k ];

		return a < b;

	} );

	weld.fill ( static_cast < size_t > ( count ), 0 );

	int32_t welds = 0;

	for ( int32_t i = 0; i < order.count ( ); i++ ) {

		int32_t v = order [ static_cast < size_t > ( i ) ];
		int32_t u = i > 0 ? order [ static_cast < size_t > ( i - 1 ) ] : -1;
		bool same = u >= 0 && positions [ v * 3 ] == positions [ u * 3 ] && positions [ v * 3 + 1 ] == positions [ u * 3 + 1 ] && positions [ v * 3 + 2 ] == positions [ u * 3 + 2 ];

		if ( !same )
			welds++;

		weld [ static_cast < size_t > ( v ) ] = welds - 1;

	}

	for ( int32_t t = 0; t + 2 < triangles.count ( ); t += 3 )
		for ( int32_t k = 0; k < 3; k++ ) {

			uint64_t a = static_cast < uint64_t > ( weld [ triangles [ static_cast < size_t > ( t + k ) ] ] );
			uint64_t b = static_cast < uint64_t > ( weld [ triangles [ static_cast < size_t > ( t + ( k + 1 ) % 3 ) ] ] );

			if ( a != b )
				keys.push ( a < b ? ( a << 32 ) | b : ( b << 32 ) | a );

		}

	base::sort ( keys.data ( ), keys.count ( ), [ ] ( uint64_t a, uint64_t b ) {

		return a < b;

	} );

	int32_t open = 0;

	for ( int32_t i = 0; i < keys.count ( ); ) {

		int32_t j = i;

		while ( j < keys.count ( ) && keys [ static_cast < size_t > ( j ) ] == keys [ static_cast < size_t > ( i ) ] )
			j++;

		open += j - i == 1 ? 1 : 0;
		i = j;

	}

	return open;

}

bool harness::model_subdivide_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-subdivide-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t tested = 0;
	int32_t passed = 0;
	int32_t too_big = 0;
	int32_t no_plain_call = 0;
	int32_t listed = 0;
	int64_t triangles_before = 0;
	int64_t triangles_after = 0;
	int64_t open_before = 0;
	int32_t joined = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"subdivide", archive ) ) {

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

		int32_t pick_mesh = -1;
		int32_t pick_call = -1;
		bool big = false;
		assets::topology_mesh before;

		for ( int32_t m = 0; m < assets::embedded_mesh_count ( doc ) && pick_call < 0; m++ ) {

			base::list < assets::topology_call > calls;

			if ( !assets::read_topology_calls ( doc, m, calls ) )
				continue;

			for ( int32_t c = 0; c < calls.count ( ) && pick_call < 0; c++ ) {

				const assets::topology_call& candidate = calls [ static_cast < size_t > ( c ) ];

				if ( candidate.meshlets || candidate.morphs || candidate.count < 3 || !assets::read_topology_mesh ( doc, candidate, before ) )
					continue;

				if ( candidate.count / 3 > subdivide_triangle_cap ) {

					big = true;

					continue;

				}

				pick_mesh = m;
				pick_call = c;

			}

		}

		if ( pick_call < 0 ) {

			too_big += big ? 1 : 0;
			no_plain_call += big ? 0 : 1;

			continue;

		}

		tested++;

		for ( assets::editable_block& block : doc.blocks )
			block.changed = false;

		base::list < uint8_t > original;
		float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
		float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

		assets::save_editable_doc ( doc, original );

		for ( uint32_t corner : before.triangles )
			for ( int32_t k = 0; k < 3; k++ ) {

				float value = before.positions [ static_cast < size_t > ( corner ) * 3 + k ];

				low [ k ] = base::min ( low [ k ], value );
				high [ k ] = base::max ( high [ k ], value );

			}

		int32_t open = welded_open_edges ( before.positions.data ( ), before.vertex_count, before.triangles );
		doc_history::doc_step step;
		models::subdivide_totals totals;
		base::text problem;
		const wchar_t* failure = nullptr;

		if ( !models::subdivide_doc ( doc, pick_mesh, pick_call, 1, &step, totals, problem ) )
			failure = L"subdivision failed";

		base::list < assets::topology_call > calls;
		assets::topology_mesh after;

		if ( !failure && ( !assets::read_topology_calls ( doc, pick_mesh, calls ) || pick_call >= calls.count ( ) || !assets::read_topology_mesh ( doc, calls [ static_cast < size_t > ( pick_call ) ], after ) ) )
			failure = L"the subdivided call cannot be read back";

		if ( !failure && after.triangles.count ( ) != before.triangles.count ( ) * 4 )
			failure = L"the triangle count is not four times the original";

		float slack = 1e-3f;

		for ( int32_t k = 0; k < 3; k++ )
			slack = base::max ( slack, ( high [ k ] - low [ k ] ) * 1e-5f );

		for ( size_t t = 0; !failure && t < after.triangles.count ( ); t++ ) {

			const float* p = after.positions.data ( ) + static_cast < size_t > ( after.triangles [ t ] ) * 3;

			for ( int32_t k = 0; k < 3 && !failure; k++ )
				if ( !( p [ k ] >= low [ k ] - slack && p [ k ] <= high [ k ] + slack ) )
					failure = L"a subdivided vertex lies outside the original bounds";

		}

		int32_t open_after = failure ? 0 : welded_open_edges ( after.positions.data ( ), after.vertex_count, after.triangles );

		if ( !failure && open_after > open * 2 ) {

			failure = L"more than twice the open edges (a seam or hole opened)";
			problem = base::text ( base::writer ( ).add ( L"before " ).number ( open ).add ( L" after " ).number ( open_after ).add ( L" triangles " ).number ( before.triangles.count ( ) / 3 ).add ( L" corners " ).number ( totals.corners ).text ( ) );

		}

		base::list < uint8_t > saved;
		assets::editable_doc reloaded;
		assets::editable_compare compared;

		if ( !failure && ( !assets::save_editable_doc ( doc, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) ) )
			failure = L"the subdivided model does not reload identically";

		if ( !failure ) {

			doc_history::history history;
			base::list < uint8_t > restored;

			history.commit ( doc, static_cast < doc_history::doc_step&& > ( step ) );
			history.undo ( doc );
			assets::save_editable_doc ( doc, restored );

			bool same = restored.count ( ) == original.count ( );

			for ( size_t b = 0; same && b < restored.count ( ); b++ )
				same = restored [ b ] == original [ b ];

			if ( !same )
				failure = L"the subdivision does not undo exactly";

		}

		if ( failure ) {

			if ( listed++ < 30 )
				append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ).add ( problem.get ( ) ? L" " : L"" ).add ( problem.get ( ) ? problem.get ( ) : L"" ) );

			continue;

		}

		passed++;
		joined += open_after < open * 2 ? 1 : 0;
		triangles_before += before.triangles.count ( ) / 3;
		triangles_after += after.triangles.count ( ) / 3;
		open_before += open;

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" with a plain draw call of up to " ).number ( subdivide_triangle_cap ).add ( L" triangles " ).number ( tested ).add ( L" Loop-subdivided once with four times the triangles, every vertex inside the original bounds, no open edge added beyond the split of each original one, an identical reload and an exact undo " ).number ( passed ).add ( L" triangles " ).number ( triangles_before ).add ( L" to " ).number ( triangles_after ).add ( L" open edges " ).number ( open_before ).add ( L" calls whose split open edges now meet another piece's vertex (T-junctions that close) " ).number ( joined ).add ( L" skipped: only bigger calls " ).number ( too_big ).add ( L" no plain call " ).number ( no_plain_call ) );
	write_text ( out_path, report );

	return true;

}

#endif