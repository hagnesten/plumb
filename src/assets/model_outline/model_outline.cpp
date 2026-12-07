#include "assets/model_outline/model_outline.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

int32_t assets::outline_add ( base::list < outline_item >& out, outline_kind kind, const wchar_t* name, int32_t parent, int32_t block, int32_t node ) {

	outline_item& item = out.emplace ( );

	item.kind = kind;
	item.name = base::text ( name ? name : L"" );
	item.parent = parent;
	item.depth = parent >= 0 ? out [ static_cast < size_t > ( parent ) ].depth + 1 : 0;
	item.block = block;
	item.node = node;

	for ( int32_t at = parent; at >= 0; at = out [ static_cast < size_t > ( at ) ].parent )
		out [ static_cast < size_t > ( at ) ].count++;

	return out.count ( ) - 1;

}

void assets::outline_bones ( const kv3_tree& tree, int32_t skeleton, int32_t block, int32_t group, base::list < outline_item >& out ) {

	int32_t names = tree_child ( tree, skeleton, L"m_boneName" );
	int32_t parents = tree_child ( tree, skeleton, L"m_nParent" );

	if ( names < 0 )
		return;

	int32_t count = tree.items [ static_cast < size_t > ( names ) ].children.count ( );
	base::list < int32_t > parent_of;
	base::list < int32_t > row_of;
	base::list < int32_t > stack;

	parent_of.resize ( static_cast < size_t > ( count ) );
	row_of.resize ( static_cast < size_t > ( count ) );

	for ( int32_t b = 0; b < count; b++ ) {

		parent_of [ static_cast < size_t > ( b ) ] = -1;
		row_of [ static_cast < size_t > ( b ) ] = -1;

		if ( parents >= 0 && b < tree.items [ static_cast < size_t > ( parents ) ].children.count ( ) ) {

			int32_t value = static_cast < int32_t > ( tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( parents ) ].children [ static_cast < size_t > ( b ) ] ) ].integer );

			parent_of [ static_cast < size_t > ( b ) ] = value >= 0 && value < count && value != b ? value : -1;

		}

	}

	for ( int32_t b = count - 1; b >= 0; b-- )
		if ( parent_of [ static_cast < size_t > ( b ) ] < 0 )
			stack.push ( b );

	int32_t guard = 0;

	while ( !stack.empty ( ) && guard++ < count * 4 + 16 ) {

		int32_t bone = stack [ static_cast < size_t > ( stack.count ( ) - 1 ) ];

		stack.pop ( );

		if ( row_of [ static_cast < size_t > ( bone ) ] >= 0 )
			continue;

		int32_t parent_bone = parent_of [ static_cast < size_t > ( bone ) ];
		int32_t parent_row = parent_bone >= 0 && row_of [ static_cast < size_t > ( parent_bone ) ] >= 0 ? row_of [ static_cast < size_t > ( parent_bone ) ] : group;
		int32_t name_node = tree.items [ static_cast < size_t > ( names ) ].children [ static_cast < size_t > ( bone ) ];

		row_of [ static_cast < size_t > ( bone ) ] = outline_add ( out, outline_kind::BONE, tree.items [ static_cast < size_t > ( name_node ) ].text.get ( ), parent_row, block, name_node );
		out [ static_cast < size_t > ( row_of [ static_cast < size_t > ( bone ) ] ) ].stat = bone;

		for ( int32_t child = count - 1; child >= 0; child-- )
			if ( parent_of [ static_cast < size_t > ( child ) ] == bone )
				stack.push ( child );

	}

}

void assets::build_model_outline ( const editable_doc& doc, const model_mesh& mesh, base::list < outline_item >& out ) {

	out.clear ( );

	int32_t data = editable_doc_block ( doc, "DATA" );
	int32_t ctrl = editable_doc_block ( doc, "CTRL" );
	const kv3_tree* data_tree = data >= 0 && doc.blocks [ static_cast < size_t > ( data ) ].structured ? &doc.blocks [ static_cast < size_t > ( data ) ].tree : nullptr;

	int32_t meshes = outline_add ( out, outline_kind::GROUP, L"Meshes", -1, -1, -1 );

	if ( ctrl >= 0 && doc.blocks [ static_cast < size_t > ( ctrl ) ].structured ) {

		const kv3_tree& tree = doc.blocks [ static_cast < size_t > ( ctrl ) ].tree;
		int32_t list = tree_child ( tree, tree.root, L"embedded_meshes" );

		for ( int32_t k = 0; list >= 0 && k < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); k++ ) {

			int32_t node = tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( k ) ];
			int32_t data_block = static_cast < int32_t > ( tree_number ( tree, node, L"m_nDataBlock", tree_number ( tree, node, L"data_block", -1.0 ) ) );
			const wchar_t* mesh_name = tree_string ( tree, node, L"m_Name" );
			int32_t row = outline_add ( out, outline_kind::MESH, mesh_name && *mesh_name ? mesh_name : tree_string ( tree, node, L"name" ), meshes, data_block, -1 );
			int32_t buffers = tree_child ( tree, node, L"m_vertexBuffers" );

			for ( int32_t v = 0; buffers >= 0 && v < tree.items [ static_cast < size_t > ( buffers ) ].children.count ( ); v++ )
				out [ static_cast < size_t > ( row ) ].stat = static_cast < int64_t > ( tree_number ( tree, tree.items [ static_cast < size_t > ( buffers ) ].children [ static_cast < size_t > ( v ) ], L"m_nElementCount", 0.0 ) ) + ( out [ static_cast < size_t > ( row ) ].stat > 0 ? out [ static_cast < size_t > ( row ) ].stat : 0 );

		}

	}

	int32_t materials = outline_add ( out, outline_kind::GROUP, L"Materials", -1, -1, -1 );
	base::list < base::text > seen;

	for ( const model_part& part : mesh.parts ) {

		bool known = false;

		for ( const base::text& name : seen )
			known = known || base::same_text ( name.get ( ), part.material.get ( ) );

		if ( known || !part.material.get ( ) || !*part.material.get ( ) )
			continue;

		seen.push ( part.material );
		outline_add ( out, outline_kind::MATERIAL, part.material.get ( ), materials, -1, -1 );

	}

	int32_t bodies = outline_add ( out, outline_kind::GROUP, L"Body groups", -1, -1, -1 );

	if ( data_tree ) {

		int32_t list = tree_child ( *data_tree, data_tree->root, L"m_meshGroups" );

		for ( int32_t k = 0; list >= 0 && k < data_tree->items [ static_cast < size_t > ( list ) ].children.count ( ); k++ ) {

			int32_t node = data_tree->items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( k ) ];

			outline_add ( out, outline_kind::BODY_GROUP, data_tree->items [ static_cast < size_t > ( node ) ].text.get ( ), bodies, data, node );

		}

	}

	int32_t lods = outline_add ( out, outline_kind::GROUP, L"LODs", -1, -1, -1 );

	for ( int32_t l = 0; l < mesh.lod_count; l++ )
		outline_add ( out, outline_kind::LOD, base::writer ( ).add ( L"LOD " ).number ( l ).text ( ), lods, -1, -1 );

	int32_t bones = outline_add ( out, outline_kind::GROUP, L"Skeleton", -1, -1, -1 );

	if ( data_tree )
		outline_bones ( *data_tree, tree_child ( *data_tree, data_tree->root, L"m_modelSkeleton" ), data, bones, out );

	int32_t attachments = outline_add ( out, outline_kind::GROUP, L"Attachments", -1, -1, -1 );
	base::list < base::text > attachment_names;

	for ( int32_t b = 0; b < doc.blocks.count ( ); b++ ) {

		const editable_block& block = doc.blocks [ static_cast < size_t > ( b ) ];

		if ( !block.structured || !base::same_text ( tree_string ( block.tree, block.tree.root, L"_class" ), L"CRenderMesh" ) )
			continue;

		int32_t list = tree_child ( block.tree, block.tree.root, L"m_attachments" );

		for ( int32_t k = 0; list >= 0 && k < block.tree.items [ static_cast < size_t > ( list ) ].children.count ( ); k++ ) {

			int32_t node = block.tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( k ) ];
			const wchar_t* name = tree_string ( block.tree, node, L"key" );
			bool known = false;

			for ( const base::text& seen_name : attachment_names )
				known = known || base::same_text ( seen_name.get ( ), name );

			if ( known )
				continue;

			attachment_names.push ( base::text ( name ) );
			outline_add ( out, outline_kind::ATTACHMENT, name, attachments, b, node );

		}

	}

	int32_t hitboxes = outline_add ( out, outline_kind::GROUP, L"Hitboxes", -1, -1, -1 );

	for ( int32_t b = 0; b < doc.blocks.count ( ); b++ ) {

		const editable_block& block = doc.blocks [ static_cast < size_t > ( b ) ];

		if ( !block.structured || !base::same_text ( tree_string ( block.tree, block.tree.root, L"_class" ), L"CRenderMesh" ) )
			continue;

		const wchar_t* mesh_name = L"";

		for ( const outline_item& row : out )
			if ( row.kind == outline_kind::MESH && row.block == b )
				mesh_name = row.name.get ( );

		int32_t sets = tree_child ( block.tree, block.tree.root, L"m_hitboxsets" );

		for ( int32_t k = 0; sets >= 0 && k < block.tree.items [ static_cast < size_t > ( sets ) ].children.count ( ); k++ ) {

			int32_t node = block.tree.items [ static_cast < size_t > ( sets ) ].children [ static_cast < size_t > ( k ) ];
			int32_t value = tree_child ( block.tree, node, L"value" );
			int32_t boxes = value >= 0 ? tree_child ( block.tree, value, L"m_HitBoxes" ) : -1;
			base::writer set_name;

			set_name.add ( tree_string ( block.tree, node, L"key" ) );

			if ( mesh_name && *mesh_name )
				set_name.add ( L" (" ).add ( mesh_name ).add ( L")" );

			int32_t set_row = outline_add ( out, outline_kind::HITBOX_SET, set_name.text ( ), hitboxes, b, node );

			for ( int32_t h = 0; boxes >= 0 && h < block.tree.items [ static_cast < size_t > ( boxes ) ].children.count ( ); h++ ) {

				int32_t box = block.tree.items [ static_cast < size_t > ( boxes ) ].children [ static_cast < size_t > ( h ) ];

				outline_add ( out, outline_kind::HITBOX, tree_string ( block.tree, box, L"m_name" ), set_row, b, box );

			}

		}

	}

	int32_t physics = outline_add ( out, outline_kind::GROUP, L"Physics", -1, -1, -1 );
	int32_t phys = editable_doc_block ( doc, "PHYS" );

	if ( phys >= 0 && doc.blocks [ static_cast < size_t > ( phys ) ].structured ) {

		const kv3_tree& tree = doc.blocks [ static_cast < size_t > ( phys ) ].tree;
		int32_t names = tree_child ( tree, tree.root, L"m_boneNames" );
		int32_t parts = tree_child ( tree, tree.root, L"m_parts" );

		for ( int32_t k = 0; parts >= 0 && k < tree.items [ static_cast < size_t > ( parts ) ].children.count ( ); k++ ) {

			const wchar_t* name = names >= 0 && k < tree.items [ static_cast < size_t > ( names ) ].children.count ( ) ? tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( names ) ].children [ static_cast < size_t > ( k ) ] ) ].text.get ( ) : L"";

			outline_add ( out, outline_kind::PHYSICS, name && *name ? name : base::writer ( ).add ( L"Part " ).number ( k ).text ( ), physics, phys, tree.items [ static_cast < size_t > ( parts ) ].children [ static_cast < size_t > ( k ) ] );

		}

	}

	int32_t animations = outline_add ( out, outline_kind::GROUP, L"Animations", -1, -1, -1 );
	int32_t anim = editable_doc_block ( doc, "ANIM" );

	if ( anim >= 0 && doc.blocks [ static_cast < size_t > ( anim ) ].structured ) {

		const kv3_tree& tree = doc.blocks [ static_cast < size_t > ( anim ) ].tree;
		int32_t list = tree_child ( tree, tree.root, L"m_animArray" );

		for ( int32_t k = 0; list >= 0 && k < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); k++ ) {

			int32_t node = tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( k ) ];

			outline_add ( out, outline_kind::ANIMATION, tree_string ( tree, node, L"m_name" ), animations, anim, node );

		}

	}

	int32_t aseq = editable_doc_block ( doc, "ASEQ" );

	if ( aseq >= 0 && doc.blocks [ static_cast < size_t > ( aseq ) ].structured ) {

		const kv3_tree& tree = doc.blocks [ static_cast < size_t > ( aseq ) ].tree;
		int32_t list = tree_child ( tree, tree.root, L"m_localSequenceNameArray" );

		for ( int32_t k = 0; list >= 0 && k < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); k++ ) {

			int32_t node = tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( k ) ];

			outline_add ( out, outline_kind::SEQUENCE, tree.items [ static_cast < size_t > ( node ) ].text.get ( ), animations, aseq, node );

		}

	}

}