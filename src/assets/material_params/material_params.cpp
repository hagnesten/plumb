#include "assets/material_params/material_params.h"
#include "base/strings/strings.h"

const wchar_t* const assets::material_list_keys [ material_list_count ] = { L"m_textureParams", L"m_floatParams", L"m_intParams", L"m_vectorParams", L"m_dynamicParams", L"m_dynamicTextureParams", L"m_intAttributes", L"m_floatAttributes", L"m_stringAttributes" };

const int32_t assets::material_list_kinds [ material_list_count ] = { material_param_texture, material_param_float, material_param_int, material_param_vector, material_param_attribute, material_param_texture, material_param_attribute, material_param_attribute, material_param_attribute };

bool assets::build_material_rows ( const editable_doc& doc, material_rows& out ) {

	out = material_rows ( );

	for ( int32_t b = 0; b < doc.blocks.count ( ); b++ ) {

		if ( doc.blocks [ static_cast < size_t > ( b ) ].fourcc == 0x41544144u && doc.blocks [ static_cast < size_t > ( b ) ].structured ) {

			out.block = b;
			break;

		}

	}

	if ( out.block < 0 )
		return false;

	const kv3_tree& tree = doc.blocks [ static_cast < size_t > ( out.block ) ].tree;

	if ( tree.root < 0 )
		return false;

	out.shader_item = tree_child ( tree, tree.root, L"m_shaderName" );
	out.name_item = tree_child ( tree, tree.root, L"m_materialName" );

	if ( out.shader_item >= 0 )
		out.shader = tree.items [ static_cast < size_t > ( out.shader_item ) ].text;

	if ( out.name_item >= 0 )
		out.name = tree.items [ static_cast < size_t > ( out.name_item ) ].text;

	for ( int32_t l = 0; l < material_list_count; l++ ) {

		int32_t list = tree_child ( tree, tree.root, material_list_keys [ l ] );

		if ( list < 0 || tree.items [ static_cast < size_t > ( list ) ].kind != kv3_kind::ARRAY )
			continue;

		for ( int32_t node : tree.items [ static_cast < size_t > ( list ) ].children ) {

			const kv3_item& param = tree.items [ static_cast < size_t > ( node ) ];

			if ( !param.alive || param.kind != kv3_kind::OBJECT )
				continue;

			material_row row;

			row.kind = material_list_kinds [ l ];
			row.list = l;
			row.node = node;

			for ( int32_t child : param.children ) {

				const kv3_item& field = tree.items [ static_cast < size_t > ( child ) ];

				if ( !field.alive || !field.keyed )
					continue;

				if ( base::same_text ( field.key.get ( ), L"m_name" ) )
					row.name = field.text;
				else if ( row.value < 0 )
					row.value = child;

			}

			if ( row.value >= 0 )
				out.rows.push ( static_cast < material_row&& > ( row ) );

		}

	}

	return out.shader_item >= 0 || !out.rows.empty ( );

}

void assets::material_number_text ( const kv3_item& value, base::writer& out ) {

	bool real = value.kind == kv3_kind::REAL;
	bool negative = real ? value.real < 0.0 : value.integer < 0;

	if ( negative )
		out.add ( L"-" );

	if ( real )
		out.fixed ( negative ? -value.real : value.real, 4 );
	else
		out.number ( negative ? -value.integer : value.integer );

}

void assets::material_row_text ( const kv3_tree& tree, const material_row& row, base::writer& out ) {

	if ( row.value < 0 )
		return;

	const kv3_item& value = tree.items [ static_cast < size_t > ( row.value ) ];

	switch ( value.kind ) {

		case kv3_kind::BOOLEAN: out.add ( value.integer ? L"true" : L"false" ); break;
		case kv3_kind::INTEGER:
		case kv3_kind::REAL: material_number_text ( value, out ); break;
		case kv3_kind::STRING: out.add ( value.text.get ( ) ? value.text.get ( ) : L"" ); break;
		case kv3_kind::ARRAY:

			for ( int32_t k = 0; k < value.children.count ( ); k++ ) {

				if ( k )
					out.add ( L" " );

				material_number_text ( tree.items [ static_cast < size_t > ( value.children [ static_cast < size_t > ( k ) ] ) ], out );

			}

			break;

		default: out.add ( L"null" ); break;

	}

}

int32_t assets::material_guess_kind ( const wchar_t* name ) {

	if ( !name )
		return -1;

	if ( base::starts_with ( name, base::text_length ( name ), L"F_" ) || base::starts_with ( name, base::text_length ( name ), L"g_n" ) || base::starts_with ( name, base::text_length ( name ), L"g_b" ) )
		return material_param_int;

	if ( base::starts_with ( name, base::text_length ( name ), L"g_fl" ) )
		return material_param_float;

	if ( base::starts_with ( name, base::text_length ( name ), L"g_v" ) )
		return material_param_vector;

	return -1;

}

int32_t assets::material_add_param ( kv3_tree& tree, int32_t kind, const wchar_t* name, const double* numbers, int32_t count ) {

	const wchar_t* list_key = kind == material_param_int ? L"m_intParams" : ( kind == material_param_float ? L"m_floatParams" : ( kind == material_param_vector ? L"m_vectorParams" : nullptr ) );

	if ( !list_key || !name || !*name || tree.root < 0 || count <= 0 || count > 4 || ( kind != material_param_vector && count != 1 ) )
		return -1;

	int32_t list = tree_child ( tree, tree.root, list_key );

	if ( list < 0 )
		list = tree_add ( tree, tree.root, -1, kv3_kind::ARRAY, list_key );

	int32_t position = 0;
	const base::list < int32_t >& existing = tree.items [ static_cast < size_t > ( list ) ].children;

	for ( ; position < existing.count ( ); position++ ) {

		int32_t other = tree_child ( tree, existing [ static_cast < size_t > ( position ) ], L"m_name" );

		if ( other >= 0 && base::compare_folded ( tree.items [ static_cast < size_t > ( other ) ].text.get ( ), name ) > 0 )
			break;

	}

	int32_t param = tree_add ( tree, list, position, kv3_kind::OBJECT, nullptr );

	tree_set_string ( tree, tree_add ( tree, param, -1, kv3_kind::STRING, L"m_name" ), name );

	if ( kind == material_param_int ) {

		int32_t value = tree_add ( tree, param, -1, kv3_kind::INTEGER, L"m_nValue" );

		tree.items [ static_cast < size_t > ( value ) ].integer = static_cast < int64_t > ( numbers [ 0 ] < 0.0 ? numbers [ 0 ] - 0.5 : numbers [ 0 ] + 0.5 );

	} else if ( kind == material_param_float )
		tree_set_number ( tree, tree_add ( tree, param, -1, kv3_kind::REAL, L"m_flValue" ), numbers [ 0 ] );
	else {

		int32_t value = tree_add ( tree, param, -1, kv3_kind::ARRAY, L"m_value" );

		for ( int32_t k = 0; k < 4; k++ )
			tree_set_number ( tree, tree_add ( tree, value, -1, kv3_kind::REAL, nullptr ), k < count ? numbers [ k ] : 0.0 );

	}

	return param;

}

int32_t assets::material_find_row ( const material_rows& rows, const wchar_t* name ) {

	for ( int32_t r = 0; name && r < rows.rows.count ( ); r++ )
		if ( base::same_text ( rows.rows [ static_cast < size_t > ( r ) ].name.get ( ), name ) )
			return r;

	return -1;

}