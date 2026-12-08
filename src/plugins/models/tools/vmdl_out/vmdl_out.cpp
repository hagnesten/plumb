#include "plugins/models/tools/vmdl_out/vmdl_out.h"
#include "plugins/models/tools/gltf_io/gltf_io.h"
#include "plugins/models/tools/save/save.h"
#include "plugins/shared/disk/disk.h"
#include "assets/kv3_text/kv3_text.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

int32_t models::vmdl_node ( assets::kv3_tree& tree, int32_t parent, const wchar_t* class_name ) {

	int32_t node = assets::tree_add ( tree, parent, -1, assets::kv3_kind::OBJECT, nullptr );

	vmdl_string ( tree, node, L"_class", class_name );

	return node;

}

int32_t models::vmdl_children ( assets::kv3_tree& tree, int32_t node ) {

	return assets::tree_add ( tree, node, -1, assets::kv3_kind::ARRAY, L"children" );

}

void models::vmdl_string ( assets::kv3_tree& tree, int32_t node, const wchar_t* key, const wchar_t* value ) {

	int32_t item = assets::tree_add ( tree, node, -1, assets::kv3_kind::STRING, key );

	if ( item >= 0 )
		tree.items [ static_cast < size_t > ( item ) ].text.set ( value ? value : L"" );

}

void models::vmdl_number ( assets::kv3_tree& tree, int32_t node, const wchar_t* key, double value ) {

	int32_t item = assets::tree_add ( tree, node, -1, assets::kv3_kind::REAL, key );

	if ( item >= 0 )
		tree.items [ static_cast < size_t > ( item ) ].real = value;

}

void models::vmdl_vector ( assets::kv3_tree& tree, int32_t node, const wchar_t* key, const double* values, int32_t count ) {

	int32_t list = assets::tree_add ( tree, node, -1, assets::kv3_kind::ARRAY, key );

	for ( int32_t k = 0; k < count; k++ ) {

		int32_t item = assets::tree_add ( tree, list, -1, assets::kv3_kind::REAL, nullptr );

		if ( item >= 0 )
			tree.items [ static_cast < size_t > ( item ) ].real = values [ k ];

	}

}

bool models::node_vector ( const assets::kv3_tree& tree, int32_t node, const wchar_t* key, double* out, int32_t count ) {

	int32_t list = assets::tree_child ( tree, node, key );

	for ( int32_t k = 0; k < count; k++ ) {

		out [ k ] = 0.0;

		if ( list < 0 || k >= tree.items [ static_cast < size_t > ( list ) ].children.count ( ) )
			continue;

		const assets::kv3_item& value = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( k ) ] ) ];

		out [ k ] = value.kind == assets::kv3_kind::REAL ? value.real : static_cast < double > ( value.integer );

	}

	return list >= 0;

}

void models::build_vmdl ( const assets::editable_doc& doc, const base::list < assets::outline_item >& outline, const wchar_t* mesh_file, assets::kv3_tree& out, vmdl_counts& counts ) {

	out = assets::kv3_tree ( );
	counts = vmdl_counts ( );

	assets::kv3_item& top = out.items.emplace ( );

	top.kind = assets::kv3_kind::OBJECT;
	top.id = out.next_id++;
	out.root = 0;

	int32_t root = assets::tree_add ( out, out.root, -1, assets::kv3_kind::OBJECT, L"rootNode" );

	vmdl_string ( out, root, L"_class", L"RootNode" );

	int32_t lists = vmdl_children ( out, root );
	int32_t meshes = vmdl_children ( out, vmdl_node ( out, lists, L"RenderMeshList" ) );
	int32_t mesh = vmdl_node ( out, meshes, L"RenderMeshFile" );

	vmdl_string ( out, mesh, L"filename", mesh_file );
	vmdl_number ( out, mesh, L"import_scale", 1.0 );
	counts.meshes = 1;

	int32_t materials = vmdl_children ( out, vmdl_node ( out, lists, L"MaterialGroupList" ) );
	int32_t default_group = vmdl_node ( out, materials, L"DefaultMaterialGroup" );
	int32_t remaps = assets::tree_add ( out, default_group, -1, assets::kv3_kind::ARRAY, L"remaps" );
	int32_t attachments = vmdl_children ( out, vmdl_node ( out, lists, L"AttachmentList" ) );
	int32_t hitbox_sets = vmdl_children ( out, vmdl_node ( out, lists, L"HitboxSetList" ) );
	int32_t body_groups = vmdl_children ( out, vmdl_node ( out, lists, L"BodyGroupList" ) );
	int32_t animations = vmdl_children ( out, vmdl_node ( out, lists, L"AnimationList" ) );
	int32_t current_set = -1;
	int32_t take = 0;

	for ( const assets::outline_item& item : outline ) {

		const assets::kv3_tree* tree = item.block >= 0 && item.block < doc.blocks.count ( ) && doc.blocks [ static_cast < size_t > ( item.block ) ].structured ? &doc.blocks [ static_cast < size_t > ( item.block ) ].tree : nullptr;

		if ( item.kind == assets::outline_kind::MATERIAL ) {

			int32_t remap = assets::tree_add ( out, remaps, -1, assets::kv3_kind::OBJECT, nullptr );

			vmdl_string ( out, remap, L"from", item.name.get ( ) );
			vmdl_string ( out, remap, L"to", item.name.get ( ) );

		} else if ( item.kind == assets::outline_kind::ATTACHMENT && tree && item.node >= 0 ) {

			int32_t node = vmdl_node ( out, attachments, L"Attachment" );
			int32_t value_node = assets::tree_child ( *tree, item.node, L"value" );
			int32_t source = value_node >= 0 ? value_node : item.node;
			int32_t influences = assets::tree_child ( *tree, source, L"m_influenceNames" );
			int32_t offsets = assets::tree_child ( *tree, source, L"m_vInfluenceOffsets" );
			double origin [ 3 ] = { };
			const double angles [ 3 ] = { };
			const wchar_t* bone = influences >= 0 && !tree->items [ static_cast < size_t > ( influences ) ].children.empty ( ) ? tree->items [ static_cast < size_t > ( tree->items [ static_cast < size_t > ( influences ) ].children [ 0 ] ) ].text.get ( ) : L"";

			if ( offsets >= 0 && !tree->items [ static_cast < size_t > ( offsets ) ].children.empty ( ) ) {

				int32_t first = tree->items [ static_cast < size_t > ( offsets ) ].children [ 0 ];

				for ( int32_t k = 0; k < 3 && k < tree->items [ static_cast < size_t > ( first ) ].children.count ( ); k++ ) {

					const assets::kv3_item& value = tree->items [ static_cast < size_t > ( tree->items [ static_cast < size_t > ( first ) ].children [ static_cast < size_t > ( k ) ] ) ];

					origin [ k ] = value.kind == assets::kv3_kind::REAL ? value.real : static_cast < double > ( value.integer );

				}

			}

			vmdl_string ( out, node, L"name", item.name.get ( ) );
			vmdl_string ( out, node, L"parent_bone", bone ? bone : L"" );
			vmdl_vector ( out, node, L"relative_origin", origin, 3 );
			vmdl_vector ( out, node, L"relative_angles", angles, 3 );
			vmdl_number ( out, node, L"weight", 1.0 );
			counts.attachments++;

		} else if ( item.kind == assets::outline_kind::HITBOX_SET ) {

			int32_t node = vmdl_node ( out, hitbox_sets, L"HitboxSet" );

			vmdl_string ( out, node, L"name", item.name.get ( ) );
			current_set = vmdl_children ( out, node );
			counts.hitbox_sets++;

		} else if ( item.kind == assets::outline_kind::HITBOX && tree && item.node >= 0 ) {

			if ( current_set < 0 ) {

				int32_t node = vmdl_node ( out, hitbox_sets, L"HitboxSet" );

				vmdl_string ( out, node, L"name", L"default" );
				current_set = vmdl_children ( out, node );
				counts.hitbox_sets++;

			}

			double low [ 3 ];
			double high [ 3 ];
			double radius = assets::tree_number ( *tree, item.node, L"m_flShapeRadius", 0.0 );
			int32_t node = vmdl_node ( out, current_set, radius > 0.0 ? L"HitboxCapsule" : L"Hitbox" );

			node_vector ( *tree, item.node, L"m_vMinBounds", low, 3 );
			node_vector ( *tree, item.node, L"m_vMaxBounds", high, 3 );
			vmdl_string ( out, node, L"name", item.name.get ( ) );
			vmdl_string ( out, node, L"parent_bone", assets::tree_string ( *tree, item.node, L"m_sBoneName" ) );
			vmdl_vector ( out, node, radius > 0.0 ? L"point0" : L"mins", low, 3 );
			vmdl_vector ( out, node, radius > 0.0 ? L"point1" : L"maxs", high, 3 );

			if ( radius > 0.0 )
				vmdl_number ( out, node, L"radius", radius );

			counts.hitboxes++;

		} else if ( item.kind == assets::outline_kind::BODY_GROUP ) {

			int32_t node = vmdl_node ( out, body_groups, L"BodyGroup" );
			int32_t choices = vmdl_children ( out, node );
			int32_t choice = vmdl_node ( out, choices, L"BodyGroupChoice" );

			vmdl_string ( out, node, L"name", item.name.get ( ) );
			vmdl_string ( out, choice, L"name", item.name.get ( ) );
			counts.body_groups++;

		} else if ( item.kind == assets::outline_kind::ANIMATION ) {

			int32_t node = vmdl_node ( out, animations, L"AnimFile" );

			vmdl_string ( out, node, L"name", item.name.get ( ) );
			vmdl_string ( out, node, L"source_filename", mesh_file );
			vmdl_number ( out, node, L"take", take++ );
			counts.animations++;

		}

	}

}

void models::count_vmdl ( const assets::kv3_tree& tree, int32_t node, vmdl_counts& counts ) {

	if ( node < 0 || node >= tree.items.count ( ) )
		return;

	const wchar_t* class_name = assets::tree_string ( tree, node, L"_class" );

	if ( class_name ) {

		if ( base::same_text ( class_name, L"Attachment" ) )
			counts.attachments++;
		else if ( base::same_text ( class_name, L"Hitbox" ) || base::same_text ( class_name, L"HitboxCapsule" ) )
			counts.hitboxes++;
		else if ( base::same_text ( class_name, L"HitboxSet" ) )
			counts.hitbox_sets++;
		else if ( base::same_text ( class_name, L"BodyGroup" ) )
			counts.body_groups++;
		else if ( base::same_text ( class_name, L"AnimFile" ) )
			counts.animations++;
		else if ( base::same_text ( class_name, L"RenderMeshFile" ) )
			counts.meshes++;

	}

	for ( int32_t child : tree.items [ static_cast < size_t > ( node ) ].children )
		count_vmdl ( tree, child, counts );

}

bool models::editor::model_export_vmdl ( const wchar_t* folder, base::writer& note ) {

	base::writer source_path;
	base::writer vmdl_path;
	base::writer glb_path;

	if ( !model_open || !folder || !*folder ) {

		note.add ( L"Open a model and give a folder." );

		return false;

	}

	const wchar_t* game = model.path.get ( );
	base::writer stem;

	for ( const wchar_t* at = game; at && *at; at++ ) {

		if ( *at == L'.' && ( base::same_text ( at, L".vmdl_c" ) || base::same_text ( at, L".vmdl" ) ) )
			break;

		const wchar_t one [ 2 ] = { *at, 0 };

		stem.add ( one );

	}

	const wchar_t* short_name = stem.text ( );

	for ( const wchar_t* at = stem.text ( ); *at; at++ )
		if ( *at == L'/' )
			short_name = at + 1;

	source_path.add ( stem.text ( ) ).add ( L".vmdl" );

	if ( !source_output_path ( folder, source_path.text ( ), vmdl_path ) ) {

		note.add ( L"The output path could not be made." );

		return false;

	}

	base::writer mesh_game;
	base::writer mesh_name;

	mesh_name.add ( short_name ).add ( L".glb" );
	mesh_game.add ( stem.text ( ) ).add ( L".glb" );

	assets::kv3_tree tree;
	vmdl_counts counts;
	base::list < char > text;
	base::list < uint8_t > bytes;
	assets::gltf_input input;
	base::list < uint8_t > glb;

	build_vmdl ( model, model_outline, mesh_name.text ( ), tree, counts );
	assets::kv3_write_text ( tree, text );

	for ( char value : text )
		bytes.push ( static_cast < uint8_t > ( value ) );

	model_gltf_input ( model_mesh, &model_anims, model.path.get ( ), input );

	if ( !disk::write_bytes ( vmdl_path.text ( ), bytes ) || !source_output_path ( folder, mesh_game.text ( ), glb_path ) || !assets::build_glb ( input, glb ) || !disk::write_bytes ( glb_path.text ( ), glb ) ) {

		note.add ( L"The .vmdl or its mesh could not be written." );

		return false;

	}

	note.add ( L"Wrote " ).add ( vmdl_path.text ( ) ).add ( L" with " ).number ( counts.attachments ).add ( L" attachments, " ).number ( counts.hitboxes ).add ( L" hitboxes, " ).number ( counts.body_groups ).add ( L" body groups and " ).number ( counts.animations ).add ( L" animations; mesh and animations in " ).add ( mesh_name.text ( ) );

	return true;

}