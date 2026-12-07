#ifdef PLUMB_HARNESS

#include "plugins/models/harness/physics_all/physics_all.h"
#include "plugins/shared/harness/harness.h"
#include "plugins/shared/doc_history/doc_history.h"
#include "assets/phys_edit/phys_edit.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_physics_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-physics-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t with_physics = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int64_t hulls_checked = 0;
	int64_t points_checked = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"physics", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	const float offset [ 3 ] = { 1.0f, 2.0f, 3.0f };
	const float scale = 1.5f;

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) )
			continue;

		models++;

		base::list < uint8_t > bytes;
		assets::editable_doc doc;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
			continue;

		int32_t block = assets::editable_doc_block ( doc, "PHYS" );

		if ( block < 0 || !doc.blocks [ static_cast < size_t > ( block ) ].structured )
			continue;

		assets::kv3_tree& tree = doc.blocks [ static_cast < size_t > ( block ) ].tree;
		int32_t part = assets::physics_part_node ( tree, 0 );
		float center [ 3 ] = { };

		if ( part < 0 || !assets::physics_part_center ( tree, part, center ) )
			continue;

		with_physics++;

		assets::editable_doc original = doc;
		const assets::kv3_tree& before = original.blocks [ static_cast < size_t > ( block ) ].tree;
		doc_history::doc_step step;
		const wchar_t* failure = nullptr;

		step.block = block;
		step.before = tree;

		if ( !assets::transform_physics_part ( tree, part, offset, scale ) )
			failure = L"transform failed";

		step.after = tree;

		int32_t shape_before = assets::tree_child ( before, part, L"m_rnShape" );
		int32_t shape_after = assets::tree_child ( tree, part, L"m_rnShape" );
		int32_t hulls_before = assets::tree_child ( before, shape_before, L"m_hulls" );
		int32_t hulls_after = assets::tree_child ( tree, shape_after, L"m_hulls" );

		for ( int32_t h = 0; !failure && hulls_before >= 0 && h < before.items [ static_cast < size_t > ( hulls_before ) ].children.count ( ); h++ ) {

			int32_t hull_before = assets::tree_child ( before, before.items [ static_cast < size_t > ( hulls_before ) ].children [ static_cast < size_t > ( h ) ], L"m_Hull" );
			int32_t hull_after = assets::tree_child ( tree, tree.items [ static_cast < size_t > ( hulls_after ) ].children [ static_cast < size_t > ( h ) ], L"m_Hull" );
			float slack_before = assets::hull_plane_slack ( before, hull_before );
			float slack_after = assets::hull_plane_slack ( tree, hull_after );
			int32_t positions_before = assets::tree_child ( before, hull_before, L"m_VertexPositions" );
			int32_t positions_after = assets::tree_child ( tree, hull_after, L"m_VertexPositions" );

			hulls_checked++;

			if ( slack_after > base::max ( slack_before, 0.0f ) * scale + 0.01f )
				failure = L"a moved hull pokes out of its own planes";

			if ( positions_before < 0 || positions_after < 0 )
				continue;

			const base::list < uint8_t >& a = before.items [ static_cast < size_t > ( positions_before ) ].blob;
			const base::list < uint8_t >& b = tree.items [ static_cast < size_t > ( positions_after ) ].blob;

			for ( int32_t v = 0; !failure && v + 12 <= a.count ( ) && v + 12 <= b.count ( ); v += 4 ) {

				int32_t axis = ( v / 4 ) % 3;
				float expected = assets::blob_float ( a, v ) * scale + center [ axis ] * ( 1.0f - scale ) + offset [ axis ];

				if ( math::abs ( assets::blob_float ( b, v ) - expected ) > 0.001f * base::max ( 1.0f, math::abs ( expected ) ) )
					failure = L"a hull vertex moved to the wrong place";

				points_checked++;

			}

		}

		if ( !failure ) {

			base::list < uint8_t > saved;
			assets::editable_doc reloaded;
			assets::editable_compare compared;

			doc.blocks [ static_cast < size_t > ( block ) ].changed = true;

			if ( !assets::save_editable_doc ( doc, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) )
				failure = L"did not reload identically";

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

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" with physics shapes " ).number ( with_physics ).add ( L" scaled 1.5x and moved, hulls still inside their own planes, every hull point exact, reloaded identically and undone exactly " ).number ( passed ).add ( L" hulls " ).number ( hulls_checked ).add ( L" coordinates " ).number ( points_checked ) );
	write_text ( out_path, report );

	return true;

}

#endif