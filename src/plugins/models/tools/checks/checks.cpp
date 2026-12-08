#include "plugins/models/tools/checks/checks.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "assets/joints/joints.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void models::run_model_checks ( const assets::editable_doc& doc, const assets::model_mesh& mesh, const base::list < assets::outline_item >& outline, const assets::asset_archive* archive, base::list < model_check >& out ) {

	out.clear ( );

	auto add = [ & ] ( const wchar_t* kind, const wchar_t* detail ) {

		if ( out.count ( ) >= check_limit )
			return;

		model_check& made = out.emplace ( );

		made.kind = base::text ( kind );
		made.detail = base::text ( detail );

	};

	bool has_skeleton = assets::skeleton_bone_count ( doc ) > 0;

	for ( int32_t b = 0; b < doc.blocks.count ( ); b++ ) {

		const assets::editable_block& block = doc.blocks [ static_cast < size_t > ( b ) ];

		if ( !block.structured || !has_skeleton )
			continue;

		for ( int32_t i = 0; i < block.tree.items.count ( ); i++ ) {

			const assets::kv3_item& item = block.tree.items [ static_cast < size_t > ( i ) ];

			if ( !item.alive || item.kind != assets::kv3_kind::STRING || !item.text.get ( ) || !*item.text.get ( ) || !assets::is_bone_reference ( block.tree, i ) )
				continue;

			if ( assets::skeleton_bone_index ( doc, item.text.get ( ) ) < 0 )
				add ( L"missing bone", base::writer ( ).add ( L"names bone " ).add ( item.text.get ( ) ).add ( L", which the skeleton does not have" ).text ( ) );

		}

	}

	int32_t uneven = 0;

	for ( const assets::model_vertex& vertex : mesh.vertices ) {

		float sum = vertex.weights [ 0 ] + vertex.weights [ 1 ] + vertex.weights [ 2 ] + vertex.weights [ 3 ];

		if ( mesh.skinned && sum > 0.0f && math::abs ( sum - 1.0f ) > 0.02f )
			uneven++;

	}

	if ( uneven )
		add ( L"weights", base::writer ( ).number ( uneven ).add ( L" vertices have weights that do not sum to one" ).text ( ) );

	for ( const assets::outline_item& item : outline ) {

		const assets::kv3_tree* tree = item.block >= 0 && item.block < doc.blocks.count ( ) && doc.blocks [ static_cast < size_t > ( item.block ) ].structured ? &doc.blocks [ static_cast < size_t > ( item.block ) ].tree : nullptr;

		if ( item.kind == assets::outline_kind::HITBOX && tree && item.node >= 0 ) {

			double low [ 3 ] = { };
			double high [ 3 ] = { };
			int32_t lows = assets::tree_child ( *tree, item.node, L"m_vMinBounds" );
			int32_t highs = assets::tree_child ( *tree, item.node, L"m_vMaxBounds" );
			bool empty = true;

			for ( int32_t k = 0; k < 3; k++ ) {

				if ( lows >= 0 && k < tree->items [ static_cast < size_t > ( lows ) ].children.count ( ) )
					low [ k ] = tree->items [ static_cast < size_t > ( tree->items [ static_cast < size_t > ( lows ) ].children [ static_cast < size_t > ( k ) ] ) ].real;

				if ( highs >= 0 && k < tree->items [ static_cast < size_t > ( highs ) ].children.count ( ) )
					high [ k ] = tree->items [ static_cast < size_t > ( tree->items [ static_cast < size_t > ( highs ) ].children [ static_cast < size_t > ( k ) ] ) ].real;

				empty = empty && math::abs ( static_cast < float > ( high [ k ] - low [ k ] ) ) < 1e-4f;

			}

			if ( empty && assets::tree_number ( *tree, item.node, L"m_flShapeRadius", 0.0 ) <= 0.0 )
				add ( L"hitbox", base::writer ( ).add ( L"hitbox " ).add ( item.name.get ( ) ).add ( L" has no size" ).text ( ) );

		}

		if ( item.kind == assets::outline_kind::MATERIAL && archive && item.name.get ( ) && *item.name.get ( ) ) {

			base::writer compiled;
			bool found = false;

			compiled.add ( item.name.get ( ) );

			if ( !base::ends_with_folded ( item.name.get ( ), L"_c" ) )
				compiled.add ( L"_c" );

			for ( int32_t e = 0; e < archive->entries.count ( ) && !found; e++ )
				found = base::compare_folded ( archive->entries [ static_cast < size_t > ( e ) ].path.get ( ), compiled.text ( ) ) == 0;

			if ( !found )
				add ( L"material", base::writer ( ).add ( L"material " ).add ( item.name.get ( ) ).add ( L" is not in the archive" ).text ( ) );

		}

	}

	int32_t phys = assets::editable_doc_block ( doc, "PHYS" );

	if ( phys >= 0 && doc.blocks [ static_cast < size_t > ( phys ) ].structured ) {

		base::list < assets::joint_info > joints;
		const assets::kv3_tree& tree = doc.blocks [ static_cast < size_t > ( phys ) ].tree;
		int32_t bodies = assets::tree_child ( tree, tree.root, L"m_boneNames" );
		int32_t body_count = bodies >= 0 ? tree.items [ static_cast < size_t > ( bodies ) ].children.count ( ) : 0;

		assets::read_joints ( tree, joints );

		for ( const assets::joint_info& joint : joints )
			if ( joint.body1 < 0 || joint.body2 < 0 || joint.body1 >= body_count || joint.body2 >= body_count )
				add ( L"joint", base::writer ( ).add ( L"a joint links body " ).number ( joint.body1 ).add ( L" and " ).number ( joint.body2 ).add ( L", but there are " ).number ( body_count ).add ( L" bodies" ).text ( ) );

	}

	if ( mesh.vertices.empty ( ) )
		add ( L"mesh", L"the model has no mesh this editor can read" );

}

bool models::editor::model_check_report ( base::writer& text ) const {

	if ( !model_open )
		return false;

	services::archive_access* archive = archive_service ( );
	base::list < model_check > checks;

	run_model_checks ( model, model_mesh, model_outline, archive ? archive->archive ( ) : nullptr, checks );

	for ( const model_check& check : checks )
		text.add ( check.kind.get ( ) ).add ( L": " ).add ( check.detail.get ( ) ).add ( L"\n" );

	text.add ( L"problems " ).number ( checks.count ( ) );

	return true;

}