#include "plugins/models/tools/hulls/hulls.h"
#include "plugins/models/tools/hitbox/hitbox.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

int32_t models::first_hull_node ( const assets::kv3_tree& tree, int32_t part, int32_t index ) {

	int32_t shape = assets::tree_child ( tree, part, L"m_rnShape" );
	int32_t list = assets::tree_child ( tree, shape, L"m_hulls" );

	if ( list < 0 || index < 0 || index >= tree.items [ static_cast < size_t > ( list ) ].children.count ( ) )
		return -1;

	return assets::tree_child ( tree, tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( index ) ], L"m_Hull" );

}

int32_t models::rebuild_part_hulls ( assets::kv3_tree& tree, int32_t part, int32_t& skipped ) {

	int32_t rebuilt = 0;

	skipped = 0;

	for ( int32_t h = 0; ; h++ ) {

		int32_t hull = first_hull_node ( tree, part, h );

		if ( hull < 0 )
			break;

		int32_t positions = assets::tree_child ( tree, hull, L"m_VertexPositions" );

		if ( positions < 0 )
			continue;

		base::list < float > points;
		const base::list < uint8_t >& blob = tree.items [ static_cast < size_t > ( positions ) ].blob;

		for ( int32_t k = 0; k + 4 <= blob.count ( ); k += 4 )
			points.push ( assets::blob_float ( blob, k ) );

		if ( points.count ( ) >= 12 && assets::store_hull ( tree, hull, points.data ( ), points.count ( ) / 3 ) )
			rebuilt++;
		else
			skipped++;

	}

	return rebuilt;

}

bool models::editor::model_hull_edit ( int32_t row, bool from_selection, base::writer& note ) {

	if ( row < 0 || row >= model_outline.count ( ) || model_outline [ static_cast < size_t > ( row ) ].kind != assets::outline_kind::PHYSICS ) {

		note.add ( L"Pick a physics part row first." );

		return false;

	}

	const assets::outline_item& item = model_outline [ static_cast < size_t > ( row ) ];
	assets::kv3_tree& tree = model.blocks [ static_cast < size_t > ( item.block ) ].tree;
	doc_history::doc_step step;

	step.block = item.block;
	step.before = tree;

	if ( from_selection ) {

		int32_t hull = first_hull_node ( tree, item.node, 0 );
		int32_t bone = model_bone_index ( item.name.get ( ) );
		float inverse [ 16 ] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
		base::list < float > points;

		if ( bone >= 0 && !invert_affine ( model_mesh.bones [ static_cast < size_t > ( bone ) ].world, inverse ) )
			return false;

		for ( int32_t v : model_selection ) {

			if ( v < 0 || v >= model_mesh.vertices.count ( ) )
				continue;

			float local [ 3 ];
			float source [ 3 ];

			stage::transform_point ( inverse, model_mesh.vertices [ static_cast < size_t > ( v ) ].position, local );
			view_to_source ( local, source );

			for ( float value : source )
				points.push ( value );

		}

		if ( hull < 0 || points.count ( ) < 12 || !assets::store_hull ( tree, hull, points.data ( ), points.count ( ) / 3 ) ) {

			tree = step.before;
			note.add ( L"A hull needs a physics part that already has a hull and at least four selected vertices that are not all flat in a line, with at most 255 edges." );

			return false;

		}

		note.add ( L"Built the first hull of " ).add ( item.name.get ( ) ).add ( L" from " ).number ( model_selection.count ( ) ).add ( L" selected vertices" );

	} else {

		int32_t skipped = 0;
		int32_t rebuilt = rebuild_part_hulls ( tree, item.node, skipped );

		if ( rebuilt <= 0 ) {

			tree = step.before;
			note.add ( L"No hull of this part could be rebuilt." );

			return false;

		}

		note.add ( L"Rebuilt " ).number ( rebuilt ).add ( rebuilt == 1 ? L" hull of " : L" hulls of " ).add ( item.name.get ( ) );

		if ( skipped )
			note.add ( L", " ).number ( skipped ).add ( L" left as they were" );

	}

	step.after = tree;
	step.label = base::text ( note.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}