#include "plugins/materials/tools/edits/edits.h"
#include "base/expression/expression.h"
#include "base/strings/strings.h"

int32_t materials::parse_numbers ( const wchar_t* text, double* out, int32_t room ) {

	int32_t count = 0;
	const wchar_t* at = text;

	while ( at && *at ) {

		while ( *at == L' ' || *at == L',' || *at == L'\t' || *at == L'[' || *at == L']' )
			at++;

		if ( !*at )
			break;

		wchar_t part [ 64 ] = { };
		int32_t n = 0;

		while ( *at && *at != L' ' && *at != L',' && *at != L'\t' && *at != L']' && n < 63 )
			part [ n++ ] = *at++;

		if ( count >= room || !base::evaluate ( part, out [ count ] ) )
			return -1;

		count++;

	}

	return count;

}

bool materials::editor::material_set_item ( int32_t item, const wchar_t* text, const wchar_t* label ) {

	if ( !material_steps.set_value ( material, material_table.block, item, text, label ) )
		return false;

	material_rebuild ( );

	return true;

}

bool materials::editor::material_set_value ( int32_t row, const wchar_t* text, const wchar_t* label ) {

	if ( row < 0 || row >= material_table.rows.count ( ) || material_table.block < 0 )
		return false;

	int32_t item = material_table.rows [ static_cast < size_t > ( row ) ].value;
	assets::kv3_tree& tree = material.blocks [ static_cast < size_t > ( material_table.block ) ].tree;

	if ( tree.items [ static_cast < size_t > ( item ) ].kind != assets::kv3_kind::ARRAY )
		return material_set_item ( item, text, label );

	double numbers [ vector_part_limit ] = { };
	int32_t count = parse_numbers ( text, numbers, vector_part_limit );
	const base::list < int32_t >& parts = tree.items [ static_cast < size_t > ( item ) ].children;

	if ( count <= 0 || count > parts.count ( ) )
		return false;

	doc_history::doc_step step;

	step.block = material_table.block;
	step.before = tree;
	step.label = base::text ( label );

	for ( int32_t k = 0; k < count; k++ ) {

		int32_t part = parts [ static_cast < size_t > ( k ) ];

		if ( tree.items [ static_cast < size_t > ( part ) ].kind == assets::kv3_kind::INTEGER )
			tree.items [ static_cast < size_t > ( part ) ].integer = static_cast < int64_t > ( numbers [ k ] < 0.0 ? numbers [ k ] - 0.5 : numbers [ k ] + 0.5 );
		else
			assets::tree_set_number ( tree, part, numbers [ k ] );

	}

	step.after = tree;
	material_steps.commit ( material, static_cast < doc_history::doc_step&& > ( step ) );
	material_rebuild ( );

	return true;

}

bool materials::editor::material_add ( int32_t kind, const wchar_t* name, const wchar_t* text, const wchar_t* label ) {

	int32_t row = assets::material_find_row ( material_table, name );

	if ( row >= 0 )
		return material_set_value ( row, text, label );

	if ( kind < 0 )
		kind = assets::material_guess_kind ( name );

	double numbers [ vector_part_limit ] = { };
	int32_t count = parse_numbers ( text, numbers, vector_part_limit );

	if ( material_table.block < 0 || count <= 0 )
		return false;

	assets::kv3_tree& tree = material.blocks [ static_cast < size_t > ( material_table.block ) ].tree;
	doc_history::doc_step step;

	step.block = material_table.block;
	step.before = tree;
	step.label = base::text ( label );

	if ( assets::material_add_param ( tree, kind, name, numbers, count ) < 0 ) {

		tree = step.before;

		return false;

	}

	step.after = tree;
	material_steps.commit ( material, static_cast < doc_history::doc_step&& > ( step ) );
	material_rebuild ( );

	return true;

}

bool materials::editor::material_undo ( ) {

	if ( !material_steps.undo ( material ) )
		return false;

	material_rebuild ( );

	return true;

}

bool materials::editor::material_redo ( ) {

	if ( !material_steps.redo ( material ) )
		return false;

	material_rebuild ( );

	return true;

}

void materials::editor::material_go ( int32_t at ) {

	material_steps.go ( material, at );
	material_rebuild ( );

}

void materials::editor::material_rebuild ( ) {

	assets::build_material_rows ( material, material_table );

	if ( param_pick >= material_table.rows.count ( ) )
		param_pick = -1;

	const assets::kv3_tree& tree = material.blocks [ static_cast < size_t > ( material_table.block ) ].tree;
	int32_t tint = assets::material_find_row ( material_table, L"g_vColorTint" );
	int32_t color = assets::material_find_row ( material_table, L"g_tColor" );

	for ( int32_t k = 0; k < 4; k++ )
		preview_bytes.tint [ k ] = 1.0f;

	if ( tint >= 0 ) {

		const assets::kv3_item& value = tree.items [ static_cast < size_t > ( material_table.rows [ static_cast < size_t > ( tint ) ].value ) ];

		for ( int32_t k = 0; k < 3 && k < value.children.count ( ); k++ ) {

			const assets::kv3_item& part = tree.items [ static_cast < size_t > ( value.children [ static_cast < size_t > ( k ) ] ) ];

			preview_bytes.tint [ k ] = static_cast < float > ( part.kind == assets::kv3_kind::REAL ? part.real : static_cast < double > ( part.integer ) );

		}

	}

	preview_bytes.color_texture = color >= 0 ? tree.items [ static_cast < size_t > ( material_table.rows [ static_cast < size_t > ( color ) ].value ) ].text : base::text ( );
	preview_bytes.material = material.path;
	preview_bytes.bytes.clear ( );
	assets::save_editable_doc ( material, preview_bytes.bytes );
	preview_stage.forget ( );
	redraw ( 2 );

}