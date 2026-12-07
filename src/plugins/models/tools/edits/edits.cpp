#include "plugins/models/tools/edits/edits.h"
#include "base/expression/expression.h"
#include "base/strings/strings.h"

bool models::parse_edit_value ( const wchar_t* text, assets::kv3_kind kind, double& number, bool& flag ) {

	if ( kind == assets::kv3_kind::BOOLEAN ) {

		if ( base::same_text ( text, L"true" ) || base::same_text ( text, L"1" ) || base::same_text ( text, L"on" ) )
			flag = true;
		else if ( base::same_text ( text, L"false" ) || base::same_text ( text, L"0" ) || base::same_text ( text, L"off" ) )
			flag = false;
		else
			return false;

		return true;

	}

	if ( kind == assets::kv3_kind::INTEGER || kind == assets::kv3_kind::REAL )
		return base::evaluate ( text, number );

	return kind == assets::kv3_kind::STRING;

}

bool models::editor::model_set_value ( int32_t block, int32_t item, const wchar_t* text, const wchar_t* label ) {

	if ( block < 0 || block >= model.blocks.count ( ) || !model.blocks [ static_cast < size_t > ( block ) ].structured )
		return false;

	assets::kv3_tree& tree = model.blocks [ static_cast < size_t > ( block ) ].tree;

	if ( item < 0 || item >= tree.items.count ( ) )
		return false;

	assets::kv3_item& node = tree.items [ static_cast < size_t > ( item ) ];
	double number = 0.0;
	bool flag = false;

	if ( !parse_edit_value ( text, node.kind, number, flag ) )
		return false;

	model_step step;

	step.block = block;
	step.before = tree;
	step.label = base::text ( label );

	if ( node.kind == assets::kv3_kind::BOOLEAN )
		assets::tree_set_bool ( tree, item, flag );
	else if ( node.kind == assets::kv3_kind::STRING )
		assets::tree_set_string ( tree, item, text );
	else if ( node.kind == assets::kv3_kind::INTEGER )
		node.integer = static_cast < int64_t > ( number < 0.0 ? number - 0.5 : number + 0.5 );
	else
		assets::tree_set_number ( tree, item, number );

	step.after = tree;
	model_commit ( static_cast < model_step&& > ( step ) );

	return true;

}

void models::editor::model_commit ( model_step&& step ) {

	while ( model_history.count ( ) > model_history_at )
		model_history.pop ( );

	model_history.push ( static_cast < model_step&& > ( step ) );

	if ( model_history.count ( ) > history_limit ) {

		base::list < model_step > kept;

		for ( int32_t k = 1; k < model_history.count ( ); k++ )
			kept.push ( static_cast < model_step&& > ( model_history [ static_cast < size_t > ( k ) ] ) );

		model_history = static_cast < base::list < model_step >&& > ( kept );

	}

	model_history_at = model_history.count ( );
	model.blocks [ static_cast < size_t > ( model_history [ static_cast < size_t > ( model_history_at - 1 ) ].block ) ].changed = true;
	model_rebuild ( );

}

bool models::editor::model_undo ( ) {

	if ( model_history_at <= 0 )
		return false;

	const model_step& step = model_history [ static_cast < size_t > ( --model_history_at ) ];

	model.blocks [ static_cast < size_t > ( step.block ) ].tree = step.before;
	model_rebuild ( );

	return true;

}

bool models::editor::model_redo ( ) {

	if ( model_history_at >= model_history.count ( ) )
		return false;

	const model_step& step = model_history [ static_cast < size_t > ( model_history_at++ ) ];

	model.blocks [ static_cast < size_t > ( step.block ) ].tree = step.after;
	model_rebuild ( );

	return true;

}

void models::editor::model_go ( int32_t at ) {

	at = base::clamp ( at, 0, model_history.count ( ) );

	while ( model_history_at > at ) {

		const model_step& step = model_history [ static_cast < size_t > ( --model_history_at ) ];

		model.blocks [ static_cast < size_t > ( step.block ) ].tree = step.before;

	}

	while ( model_history_at < at ) {

		const model_step& step = model_history [ static_cast < size_t > ( model_history_at++ ) ];

		model.blocks [ static_cast < size_t > ( step.block ) ].tree = step.after;

	}

	model_rebuild ( );

}

void models::editor::model_rebuild ( ) {

	base::list < uint8_t > bytes;
	assets::model_mesh mesh;
	base::text problem;

	if ( assets::save_editable_doc ( model, bytes ) && assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, problem ) ) {

		model_mesh = static_cast < assets::model_mesh&& > ( mesh );
		model_mesh_revision++;

	}

	model_problem = problem;

	base::text picked_name;
	assets::outline_kind picked_kind = assets::outline_kind::GROUP;

	if ( outline_pick >= 0 && outline_pick < model_outline.count ( ) ) {

		picked_name = model_outline [ static_cast < size_t > ( outline_pick ) ].name;
		picked_kind = model_outline [ static_cast < size_t > ( outline_pick ) ].kind;

	}

	assets::build_model_outline ( model, model_mesh, model_outline );
	outline_pick = -1;

	for ( int32_t r = 0; r < model_outline.count ( ) && picked_name.get ( ); r++ )
		if ( model_outline [ static_cast < size_t > ( r ) ].kind == picked_kind && base::same_text ( model_outline [ static_cast < size_t > ( r ) ].name.get ( ), picked_name.get ( ) ) && outline_pick < 0 )
			outline_pick = r;

	model_overlay_pick = -2;
	redraw ( 2 );

}