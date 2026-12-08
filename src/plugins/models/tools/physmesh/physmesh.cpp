#include "plugins/models/tools/physmesh/physmesh.h"
#include "plugins/models/tools/hitbox/hitbox.h"
#include "plugins/shared/model_scene/model_scene.h"
#include "base/writer/writer.h"

int32_t models::selected_triangles ( const assets::model_mesh& mesh, const base::list < int32_t >& selection, base::list < uint32_t >& out ) {

	out.clear ( );

	base::list < uint8_t > marked;

	marked.fill ( static_cast < size_t > ( mesh.vertices.count ( ) ), 0 );

	for ( int32_t v : selection )
		if ( v >= 0 && v < mesh.vertices.count ( ) )
			marked [ static_cast < size_t > ( v ) ] = 1;

	for ( const assets::model_part& part : mesh.parts ) {

		if ( !( part.lod_mask & 1 ) )
			continue;

		for ( uint32_t i = part.first_index; i + 2 < part.first_index + part.index_count && i + 2 < static_cast < uint32_t > ( mesh.indices.count ( ) ); i += 3 ) {

			uint32_t a = mesh.indices [ i ];
			uint32_t b = mesh.indices [ i + 1 ];
			uint32_t c = mesh.indices [ i + 2 ];

			if ( a == b || b == c || a == c || !marked [ a ] || !marked [ b ] || !marked [ c ] )
				continue;

			out.push ( a );
			out.push ( b );
			out.push ( c );

		}

	}

	return out.count ( ) / 3;

}

bool models::editor::model_physics_mesh ( int32_t row, bool from_selection, base::writer& note ) {

	if ( row < 0 || row >= model_outline.count ( ) || model_outline [ static_cast < size_t > ( row ) ].kind != assets::outline_kind::PHYSICS ) {

		note.add ( L"Pick a physics part row first." );

		return false;

	}

	const assets::outline_item& item = model_outline [ static_cast < size_t > ( row ) ];
	assets::kv3_tree& tree = model.blocks [ static_cast < size_t > ( item.block ) ].tree;
	int32_t node = assets::phys_mesh_node ( tree, item.node, 0 );
	assets::phys_mesh mesh;

	if ( node < 0 || !assets::read_phys_mesh ( tree, node, mesh ) ) {

		note.add ( L"This physics part has no triangle mesh." );

		return false;

	}

	doc_history::doc_step step;

	step.block = item.block;
	step.before = tree;

	if ( from_selection ) {

		base::list < uint32_t > triangles;
		base::list < int32_t > remap;
		int32_t bone = model_bone_index ( item.name.get ( ) );
		float inverse [ 16 ] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };

		if ( selected_triangles ( model_mesh, model_selection, triangles ) <= 0 ) {

			note.add ( L"Select whole faces first: a face counts when all three corners are selected." );

			return false;

		}

		if ( bone >= 0 && !invert_affine ( model_mesh.bones [ static_cast < size_t > ( bone ) ].world, inverse ) )
			return false;

		remap.fill ( static_cast < size_t > ( model_mesh.vertices.count ( ) ), -1 );
		mesh.vertices.clear ( );
		mesh.triangles.clear ( );

		for ( uint32_t corner : triangles ) {

			if ( remap [ corner ] < 0 ) {

				float local [ 3 ] = { };
				float source [ 3 ] = { };

				stage::transform_point ( inverse, model_mesh.vertices [ corner ].position, local );
				view_to_source ( local, source );
				remap [ corner ] = mesh.vertices.count ( ) / 3;

				for ( float value : source )
					mesh.vertices.push ( value );

			}

			mesh.triangles.push ( static_cast < uint32_t > ( remap [ corner ] ) );

		}

	}

	assets::build_phys_bvh ( mesh );

	if ( from_selection )
		assets::phys_mesh_coverage ( mesh, 0, mesh.areas );

	assets::write_phys_mesh ( tree, node, mesh );

	note.add ( from_selection ? L"Built the physics mesh of " : L"Rebuilt the physics mesh tree of " ).add ( item.name.get ( ) ).add ( L": " ).number ( mesh.triangles.count ( ) / 3 ).add ( L" triangles, " ).number ( mesh.nodes.count ( ) ).add ( L" nodes" );
	model.blocks [ static_cast < size_t > ( item.block ) ].changed = true;
	step.after = tree;
	step.label = base::text ( note.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}