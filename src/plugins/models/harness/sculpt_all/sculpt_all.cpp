#ifdef PLUMB_HARNESS

#include "plugins/models/harness/sculpt_all/sculpt_all.h"
#include "plugins/models/tools/sculpt/sculpt.h"
#include "plugins/shared/harness/harness.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_sculpt_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-sculpt-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t tested = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int64_t strokes = 0;
	int64_t moved = 0;
	int32_t brush_moved [ assets::sculpt_brush_count ] = { };

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"sculpt", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) )
			continue;

		if ( models++ % 10 != 0 )
			continue;

		base::list < uint8_t > bytes;
		assets::editable_doc doc;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
			continue;

		int32_t pick_mesh = -1;
		int32_t pick_call = -1;
		assets::topology_mesh first;

		for ( int32_t m = 0; m < assets::embedded_mesh_count ( doc ) && pick_call < 0; m++ ) {

			base::list < assets::topology_call > calls;

			if ( !assets::read_topology_calls ( doc, m, calls ) )
				continue;

			for ( int32_t c = 0; c < calls.count ( ) && pick_call < 0; c++ ) {

				const assets::topology_call& candidate = calls [ static_cast < size_t > ( c ) ];

				if ( candidate.meshlets || candidate.count < 30 || !assets::read_topology_mesh ( doc, candidate, first ) )
					continue;

				pick_mesh = m;
				pick_call = c;

			}

		}

		if ( pick_call < 0 )
			continue;

		tested++;

		for ( assets::editable_block& block : doc.blocks )
			block.changed = false;

		base::list < uint8_t > original;
		float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
		float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

		assets::save_editable_doc ( doc, original );

		for ( uint32_t corner : first.triangles )
			for ( int32_t k = 0; k < 3; k++ ) {

				low [ k ] = base::min ( low [ k ], first.positions [ static_cast < size_t > ( corner ) * 3 + k ] );
				high [ k ] = base::max ( high [ k ], first.positions [ static_cast < size_t > ( corner ) * 3 + k ] );

			}

		float diagonal = math::sqrt ( ( high [ 0 ] - low [ 0 ] ) * ( high [ 0 ] - low [ 0 ] ) + ( high [ 1 ] - low [ 1 ] ) * ( high [ 1 ] - low [ 1 ] ) + ( high [ 2 ] - low [ 2 ] ) * ( high [ 2 ] - low [ 2 ] ) );
		doc_history::history history;
		const wchar_t* failure = nullptr;
		int32_t committed = 0;
		int32_t failed_brush = -1;
		double failed_outward = 0.0;

		for ( int32_t b = 0; b < assets::sculpt_brush_count && !failure; b++ ) {

			base::list < assets::topology_call > calls;
			assets::topology_mesh before;
			assets::topology_mesh after;

			assets::read_topology_calls ( doc, pick_mesh, calls );
			assets::read_topology_mesh ( doc, calls [ static_cast < size_t > ( pick_call ) ], before );

			int32_t corner = static_cast < int32_t > ( before.triangles [ ( before.triangles.count ( ) / 6 ) * 3 ] );
			float center [ 3 ] = { before.positions [ static_cast < size_t > ( corner ) * 3 ], before.positions [ static_cast < size_t > ( corner ) * 3 + 1 ], before.positions [ static_cast < size_t > ( corner ) * 3 + 2 ] };
			assets::sculpt_settings settings;
			base::list < float > points;
			assets::sculpt_surface surface;

			assets::build_sculpt_surface ( before, surface );

			settings.brush = static_cast < assets::sculpt_brush > ( b );
			settings.radius = base::max ( diagonal * 0.08f, 0.05f );
			settings.strength = 0.5f;
			settings.delta [ 2 ] = diagonal * 0.05f;

			for ( int32_t k = 0; k < 3; k++ )
				points.push ( center [ k ] );

			doc_history::doc_step step;
			models::sculpt_totals totals;
			base::text problem;

			if ( !models::sculpt_doc ( doc, pick_mesh, pick_call, points, settings, &step, totals, problem ) ) {

				if ( problem.get ( ) && base::contains_folded ( problem.get ( ), L"did not reach" ) )
					continue;

				failure = L"a brush failed";

				break;

			}

			history.commit ( doc, static_cast < doc_history::doc_step&& > ( step ) );
			committed++;
			strokes++;
			moved += totals.vertices;
			brush_moved [ b ] += totals.vertices > 0 ? 1 : 0;

			assets::read_topology_calls ( doc, pick_mesh, calls );

			if ( !assets::read_topology_mesh ( doc, calls [ static_cast < size_t > ( pick_call ) ], after ) || after.positions.count ( ) != before.positions.count ( ) ) {

				failure = L"the sculpted call cannot be read back";

				break;

			}

			float limit = settings.radius * 1.0001f;
			double outward = 0.0;
			double rough_before = 0.0;
			double rough_after = 0.0;

			for ( uint32_t v : before.triangles ) {

				const float* p = before.positions.data ( ) + static_cast < size_t > ( v ) * 3;
				const float* q = after.positions.data ( ) + static_cast < size_t > ( v ) * 3;
				float d = math::sqrt ( ( p [ 0 ] - center [ 0 ] ) * ( p [ 0 ] - center [ 0 ] ) + ( p [ 1 ] - center [ 1 ] ) * ( p [ 1 ] - center [ 1 ] ) + ( p [ 2 ] - center [ 2 ] ) * ( p [ 2 ] - center [ 2 ] ) );

				if ( d > limit && ( p [ 0 ] != q [ 0 ] || p [ 1 ] != q [ 1 ] || p [ 2 ] != q [ 2 ] ) ) {

					failure = L"a vertex outside the brush moved";

					break;

				}

			}

			for ( int32_t w = 0; !failure && w < surface.welds; w++ ) {

				int32_t from = surface.first_vertex [ static_cast < size_t > ( w ) ];
				int32_t to = surface.first_vertex [ static_cast < size_t > ( w ) + 1 ];
				const float* lead = after.positions.data ( ) + static_cast < size_t > ( surface.members [ static_cast < size_t > ( from ) ] ) * 3;
				const float* p = surface.positions.data ( ) + static_cast < size_t > ( w ) * 3;
				const float* q = lead;
				const float* n = surface.normals.data ( ) + static_cast < size_t > ( w ) * 3;

				for ( int32_t m = from + 1; m < to; m++ ) {

					const float* other = after.positions.data ( ) + static_cast < size_t > ( surface.members [ static_cast < size_t > ( m ) ] ) * 3;

					if ( other [ 0 ] != lead [ 0 ] || other [ 1 ] != lead [ 1 ] || other [ 2 ] != lead [ 2 ] )
						failure = L"a welded seam opened";

				}

				outward += ( q [ 0 ] - p [ 0 ] ) * n [ 0 ] + ( q [ 1 ] - p [ 1 ] ) * n [ 1 ] + ( q [ 2 ] - p [ 2 ] ) * n [ 2 ];

				int32_t first_neighbor = surface.neighbor_start [ static_cast < size_t > ( w ) ];
				int32_t last_neighbor = surface.neighbor_start [ static_cast < size_t > ( w ) + 1 ];
				float d = math::sqrt ( ( p [ 0 ] - center [ 0 ] ) * ( p [ 0 ] - center [ 0 ] ) + ( p [ 1 ] - center [ 1 ] ) * ( p [ 1 ] - center [ 1 ] ) + ( p [ 2 ] - center [ 2 ] ) * ( p [ 2 ] - center [ 2 ] ) );

				if ( d > settings.radius || last_neighbor <= first_neighbor )
					continue;

				double average [ 2 ] [ 3 ] = { };

				for ( int32_t j = first_neighbor; j < last_neighbor; j++ ) {

					int32_t u = surface.neighbors [ static_cast < size_t > ( j ) ];
					int32_t lead_u = surface.members [ static_cast < size_t > ( surface.first_vertex [ static_cast < size_t > ( u ) ] ) ];

					for ( int32_t k = 0; k < 3; k++ ) {

						average [ 0 ] [ k ] += surface.positions [ static_cast < size_t > ( u ) * 3 + k ];
						average [ 1 ] [ k ] += after.positions [ static_cast < size_t > ( lead_u ) * 3 + k ];

					}

				}

				double from_before = 0.0;
				double from_after = 0.0;

				for ( int32_t k = 0; k < 3; k++ ) {

					double target = average [ 0 ] [ k ] / ( last_neighbor - first_neighbor );

					from_before += ( p [ k ] - target ) * ( p [ k ] - target );
					from_after += ( q [ k ] - target ) * ( q [ k ] - target );

				}

				rough_before += from_before;

				if ( from_after > from_before * ( 1.0 + 1e-6 ) + 1e-12 )
					rough_after += 1.0;

			}

			if ( failure )
				break;

			assets::sculpt_brush brush = settings.brush;
			bool raises = brush == assets::sculpt_brush::draw || brush == assets::sculpt_brush::inflate || brush == assets::sculpt_brush::blob || brush == assets::sculpt_brush::layer || brush == assets::sculpt_brush::clay;

			if ( totals.vertices > 0 && raises && outward <= 0.0 )
				failure = L"a raising brush did not move the surface outward";
			else if ( totals.vertices > 0 && brush == assets::sculpt_brush::crease && outward >= 0.0 )
				failure = L"the crease brush did not cut inward";
			else if ( totals.vertices > 0 && brush == assets::sculpt_brush::smooth && rough_after > 0.0 )
				failure = L"the smooth brush moved a vertex away from its neighbours' average";
			else if ( brush == assets::sculpt_brush::grab ) {

				const float* p = before.positions.data ( ) + static_cast < size_t > ( corner ) * 3;
				const float* q = after.positions.data ( ) + static_cast < size_t > ( corner ) * 3;

				if ( math::abs ( q [ 0 ] - p [ 0 ] ) > 1e-4f || math::abs ( q [ 1 ] - p [ 1 ] ) > 1e-4f || math::abs ( q [ 2 ] - p [ 2 ] - settings.delta [ 2 ] ) > settings.delta [ 2 ] * 1e-3f + 1e-4f )
					failure = L"the grab brush did not move its centre by the delta";

			}

			if ( failure ) {

				failed_brush = b;
				failed_outward = outward;

			}

		}

		base::list < uint8_t > saved;
		assets::editable_doc reloaded;
		assets::editable_compare compared;

		if ( !failure && ( !assets::save_editable_doc ( doc, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) ) )
			failure = L"the sculpted model does not reload identically";

		for ( int32_t k = 0; k < committed; k++ )
			history.undo ( doc );

		base::list < uint8_t > restored;

		assets::save_editable_doc ( doc, restored );

		bool same = restored.count ( ) == original.count ( );

		for ( size_t b = 0; same && b < restored.count ( ); b++ )
			same = restored [ b ] == original [ b ];

		if ( !failure && !same )
			failure = L"the strokes do not undo exactly";

		if ( failure ) {

			if ( listed++ < 30 )
				append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ).add ( L" brush " ).add ( assets::sculpt_brush_names [ failed_brush < 0 ? 0 : failed_brush ] ).add ( L" outward " ).fixed ( failed_outward, 6 ) );

			continue;

		}

		passed++;

	}

	base::writer line;

	line.add ( L"models " ).number ( models ).add ( L" every 10th with a draw call " ).number ( tested ).add ( L" sculpted with all " ).number ( assets::sculpt_brush_count ).add ( L" brushes: vertices outside the brush untouched, welded seams closed, raising brushes outward, crease inward, smooth moving every vertex toward its neighbours, grab exact, an identical reload and every stroke undone exactly " ).number ( passed ).add ( L" strokes " ).number ( strokes ).add ( L" vertices moved " ).number ( moved ).add ( L" | calls moved by brush:" );

	for ( int32_t b = 0; b < assets::sculpt_brush_count; b++ )
		line.add ( L" " ).add ( assets::sculpt_brush_names [ b ] ).add ( L" " ).number ( brush_moved [ b ] );

	append ( report, line );
	write_text ( out_path, report );

	return true;

}

#endif