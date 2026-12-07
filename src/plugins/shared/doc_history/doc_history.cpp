#include "plugins/shared/doc_history/doc_history.h"
#include "base/expression/expression.h"
#include "base/strings/strings.h"

bool doc_history::parse_value ( const wchar_t* text, assets::kv3_kind kind, double& number, bool& flag ) {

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

void doc_history::history::clear ( ) {

	steps.clear ( );
	at = 0;

}

void doc_history::history::commit ( assets::editable_doc& doc, doc_step&& step ) {

	while ( steps.count ( ) > at )
		steps.pop ( );

	steps.push ( static_cast < doc_step&& > ( step ) );

	if ( steps.count ( ) > step_limit ) {

		base::list < doc_step > kept;

		for ( int32_t k = 1; k < steps.count ( ); k++ )
			kept.push ( static_cast < doc_step&& > ( steps [ static_cast < size_t > ( k ) ] ) );

		steps = static_cast < base::list < doc_step >&& > ( kept );

	}

	at = steps.count ( );

	int32_t block = steps [ static_cast < size_t > ( at - 1 ) ].block;

	if ( block >= 0 && block < doc.blocks.count ( ) )
		doc.blocks [ static_cast < size_t > ( block ) ].changed = true;

	for ( const doc_raw& raw : steps [ static_cast < size_t > ( at - 1 ) ].raws )
		if ( raw.block >= 0 && raw.block < doc.blocks.count ( ) )
			doc.blocks [ static_cast < size_t > ( raw.block ) ].changed = true;

	for ( const doc_tree& tree : steps [ static_cast < size_t > ( at - 1 ) ].trees )
		if ( tree.block >= 0 && tree.block < doc.blocks.count ( ) )
			doc.blocks [ static_cast < size_t > ( tree.block ) ].changed = true;

}

bool doc_history::history::undo ( assets::editable_doc& doc ) {

	if ( at <= 0 )
		return false;

	const doc_step& step = steps [ static_cast < size_t > ( --at ) ];

	if ( step.block >= 0 && step.block < doc.blocks.count ( ) )
		doc.blocks [ static_cast < size_t > ( step.block ) ].tree = step.before;

	for ( int32_t k = step.trees.count ( ) - 1; k >= 0; k-- ) {

		const doc_tree& tree = step.trees [ static_cast < size_t > ( k ) ];

		if ( tree.block >= 0 && tree.block < doc.blocks.count ( ) )
			doc.blocks [ static_cast < size_t > ( tree.block ) ].tree = tree.before;

	}

	for ( int32_t k = step.raws.count ( ) - 1; k >= 0; k-- ) {

		const doc_raw& raw = step.raws [ static_cast < size_t > ( k ) ];

		if ( raw.block >= 0 && raw.block < doc.blocks.count ( ) )
			doc.blocks [ static_cast < size_t > ( raw.block ) ].raw = raw.before;

	}

	return true;

}

bool doc_history::history::redo ( assets::editable_doc& doc ) {

	if ( at >= steps.count ( ) )
		return false;

	const doc_step& step = steps [ static_cast < size_t > ( at++ ) ];

	if ( step.block >= 0 && step.block < doc.blocks.count ( ) )
		doc.blocks [ static_cast < size_t > ( step.block ) ].tree = step.after;

	for ( const doc_tree& tree : step.trees ) {

		if ( tree.block >= 0 && tree.block < doc.blocks.count ( ) ) {

			doc.blocks [ static_cast < size_t > ( tree.block ) ].tree = tree.after;
			doc.blocks [ static_cast < size_t > ( tree.block ) ].changed = true;

		}

	}

	for ( const doc_raw& raw : step.raws ) {

		if ( raw.block >= 0 && raw.block < doc.blocks.count ( ) ) {

			doc.blocks [ static_cast < size_t > ( raw.block ) ].raw = raw.after;
			doc.blocks [ static_cast < size_t > ( raw.block ) ].changed = true;

		}

	}

	return true;

}

void doc_history::history::go ( assets::editable_doc& doc, int32_t target ) {

	target = base::clamp ( target, 0, steps.count ( ) );

	while ( at > target )
		undo ( doc );

	while ( at < target )
		redo ( doc );

}

bool doc_history::history::set_value ( assets::editable_doc& doc, int32_t block, int32_t item, const wchar_t* text, const wchar_t* label ) {

	if ( block < 0 || block >= doc.blocks.count ( ) || !doc.blocks [ static_cast < size_t > ( block ) ].structured )
		return false;

	assets::kv3_tree& tree = doc.blocks [ static_cast < size_t > ( block ) ].tree;

	if ( item < 0 || item >= tree.items.count ( ) )
		return false;

	assets::kv3_kind kind = tree.items [ static_cast < size_t > ( item ) ].kind;
	double number = 0.0;
	bool flag = false;

	if ( !parse_value ( text, kind, number, flag ) )
		return false;

	doc_step step;

	step.block = block;
	step.before = tree;
	step.label = base::text ( label );

	if ( kind == assets::kv3_kind::BOOLEAN )
		assets::tree_set_bool ( tree, item, flag );
	else if ( kind == assets::kv3_kind::STRING )
		assets::tree_set_string ( tree, item, text );
	else if ( kind == assets::kv3_kind::INTEGER )
		tree.items [ static_cast < size_t > ( item ) ].integer = static_cast < int64_t > ( number < 0.0 ? number - 0.5 : number + 0.5 );
	else
		assets::tree_set_number ( tree, item, number );

	step.after = tree;
	commit ( doc, static_cast < doc_step&& > ( step ) );

	return true;

}