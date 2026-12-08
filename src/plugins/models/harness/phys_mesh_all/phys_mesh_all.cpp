#ifdef PLUMB_HARNESS

#include "plugins/models/harness/phys_mesh_all/phys_mesh_all.h"
#include "plugins/shared/harness/harness.h"
#include "assets/phys_mesh/phys_mesh.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/phys_edit/phys_edit.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_phys_mesh_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-physmesh-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t passed = 0;
	int32_t listed = 0;
	int64_t meshes = 0;
	int64_t valve_valid = 0;
	int64_t bounds_match = 0;
	int64_t rebuilt_valid = 0;
	int64_t triangles = 0;
	int64_t valve_nodes = 0;
	int64_t our_nodes = 0;
	int64_t coverage_match [ 3 ] = { };
	int32_t coverage_listed = 0;
	int64_t moved_meshes = 0;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"physmesh", archive ) ) {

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

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
			continue;

		int32_t block = assets::editable_doc_block ( doc, "PHYS" );

		if ( block < 0 || !doc.blocks [ static_cast < size_t > ( block ) ].structured )
			continue;

		assets::kv3_tree& tree = doc.blocks [ static_cast < size_t > ( block ) ].tree;
		int32_t parts = assets::tree_child ( tree, tree.root, L"m_parts" );
		bool any = false;
		const wchar_t* failure = nullptr;

		for ( int32_t p = 0; parts >= 0 && p < tree.items [ static_cast < size_t > ( parts ) ].children.count ( ) && !failure; p++ ) {

			int32_t part = tree.items [ static_cast < size_t > ( parts ) ].children [ static_cast < size_t > ( p ) ];

			for ( int32_t m = 0; !failure; m++ ) {

				int32_t node = assets::phys_mesh_node ( tree, part, m );

				if ( node < 0 )
					break;

				assets::phys_mesh mesh;
				assets::phys_mesh_check check;

				if ( !assets::read_phys_mesh ( tree, node, mesh ) ) {

					failure = L"a physics mesh does not read";

					break;

				}

				if ( !any )
					models++;

				any = true;
				meshes++;
				triangles += mesh.triangles.count ( ) / 3;
				valve_nodes += mesh.nodes.count ( );

				if ( assets::check_phys_bvh ( mesh, check ) )
					valve_valid++;
				else if ( listed++ < 20 )
					append ( report, base::writer ( ).add ( L"Valve's tree does not check: covered " ).number ( check.covered ).add ( L" of " ).number ( mesh.triangles.count ( ) / 3 ).add ( L" " ).add ( entry.path.get ( ) ) );

				assets::phys_mesh stored = mesh;

				for ( int32_t mode = 0; mode < 3; mode++ ) {

					float coverage [ 3 ] = { };
					bool same = true;

					assets::phys_mesh_coverage ( mesh, mode, coverage );

					for ( int32_t k = 0; k < 3; k++ )
						same = same && math::abs ( coverage [ k ] - mesh.areas [ k ] ) < 2e-3f;

					coverage_match [ mode ] += same ? 1 : 0;

					if ( !same && mode == 2 && coverage_listed++ < 12 )
						append ( report, base::writer ( ).add ( L"cover " ).fixed ( coverage [ 0 ] * 81.0f, 1 ).add ( L" " ).fixed ( coverage [ 1 ] * 81.0f, 1 ).add ( L" " ).fixed ( coverage [ 2 ] * 81.0f, 1 ).add ( L" stored " ).fixed ( mesh.areas [ 0 ] * 81.0f, 1 ).add ( L" " ).fixed ( mesh.areas [ 1 ] * 81.0f, 1 ).add ( L" " ).fixed ( mesh.areas [ 2 ] * 81.0f, 1 ).add ( L" " ).add ( entry.path.get ( ) ) );

				}


				assets::phys_mesh_bounds ( stored );

				bool bounds_same = true;

				for ( int32_t k = 0; k < 3; k++ )
					bounds_same = bounds_same && math::abs ( stored.low [ k ] - mesh.low [ k ] ) < 0.05f && math::abs ( stored.high [ k ] - mesh.high [ k ] ) < 0.05f;

				bounds_match += bounds_same ? 1 : 0;

				assets::build_phys_bvh ( mesh );
				our_nodes += mesh.nodes.count ( );

				if ( !assets::check_phys_bvh ( mesh, check ) ) {

					failure = L"the rebuilt tree does not check";

					break;

				}

				rebuilt_valid++;
				assets::write_phys_mesh ( tree, node, mesh );
				doc.blocks [ static_cast < size_t > ( block ) ].changed = true;

			}

		}

		if ( !any )
			continue;

		for ( int32_t p = 0; !failure && parts >= 0 && p < tree.items [ static_cast < size_t > ( parts ) ].children.count ( ); p++ ) {

			int32_t part = tree.items [ static_cast < size_t > ( parts ) ].children [ static_cast < size_t > ( p ) ];
			int32_t node = assets::phys_mesh_node ( tree, part, 0 );
			assets::phys_mesh before;
			float center [ 3 ] = { };
			const float offset [ 3 ] = { 1.0f, -2.0f, 3.0f };
			const float scale = 1.25f;

			if ( node < 0 || !assets::read_phys_mesh ( tree, node, before ) || !assets::physics_part_center ( tree, part, center ) )
				continue;

			if ( !assets::transform_physics_part ( tree, part, offset, scale ) ) {

				failure = L"a physics mesh part does not move";

				break;

			}

			assets::phys_mesh after;
			assets::phys_mesh_check check;

			if ( !assets::read_phys_mesh ( tree, node, after ) || after.vertices.count ( ) != before.vertices.count ( ) ) {

				failure = L"the moved physics mesh does not read";

				break;

			}

			for ( int32_t v = 0; v < before.vertices.count ( ) && !failure; v++ ) {

				int32_t axis = v % 3;
				float expected = center [ axis ] + ( before.vertices [ static_cast < size_t > ( v ) ] - center [ axis ] ) * scale + offset [ axis ];

				if ( math::abs ( after.vertices [ static_cast < size_t > ( v ) ] - expected ) > 1e-3f * base::max ( 1.0f, math::abs ( expected ) ) )
					failure = L"a physics mesh vertex did not move by the offset and scale";

			}

			if ( !failure && !assets::check_phys_bvh ( after, check ) )
				failure = L"the moved physics mesh tree does not check";

			moved_meshes += failure ? 0 : 1;
			doc.blocks [ static_cast < size_t > ( block ) ].changed = true;

			break;

		}

		if ( !failure ) {

			base::list < uint8_t > saved;
			assets::editable_doc reloaded;
			assets::editable_compare compared;

			if ( !assets::save_editable_doc ( doc, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) )
				failure = L"the model with rebuilt trees does not reload identically";

		}

		if ( failure ) {

			if ( listed++ < 40 )
				append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

		} else
			passed++;

	}

	append ( report, base::writer ( ).add ( L"models with physics meshes " ).number ( models ).add ( L" rebuilt and reloaded identically " ).number ( passed ).add ( L" meshes " ).number ( meshes ).add ( L" triangles " ).number ( triangles ).add ( L" Valve trees that check " ).number ( valve_valid ).add ( L" 9x9 centre coverage matching " ).number ( coverage_match [ 0 ] ).add ( L" 9x9 box coverage matching " ).number ( coverage_match [ 1 ] ).add ( L" 9x9 overlap coverage matching " ).number ( coverage_match [ 2 ] ).add ( L" bounds matching " ).number ( bounds_match ).add ( L" rebuilt trees that check " ).number ( rebuilt_valid ).add ( L" parts moved and scaled with their trees still checking " ).number ( moved_meshes ).add ( L" nodes Valve " ).number ( valve_nodes ).add ( L" ours " ).number ( our_nodes ) );
	write_text ( out_path, report );

	return true;

}

#endif