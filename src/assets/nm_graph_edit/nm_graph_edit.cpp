#include "assets/nm_graph_edit/nm_graph_edit.h"
#include "assets/kv3_edit/kv3_edit.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void assets::graph_field_text ( const kv3_tree& tree, int32_t item, base::writer& out ) {

	if ( item < 0 || item >= tree.items.count ( ) )
		return;

	const kv3_item& value = tree.items [ static_cast < size_t > ( item ) ];

	if ( value.kind == kv3_kind::BOOLEAN )
		out.add ( value.integer ? L"true" : L"false" );
	else if ( value.kind == kv3_kind::INTEGER )
		out.number ( value.integer );
	else if ( value.kind == kv3_kind::REAL )
		out.fixed ( value.real, 4 );
	else if ( value.kind == kv3_kind::STRING )
		out.add ( value.text.get ( ) ? value.text.get ( ) : L"" );

}

int32_t assets::graph_node_fields ( const kv3_tree& tree, int32_t node, base::list < graph_field >& out ) {

	out.clear ( );

	if ( node < 0 || node >= tree.items.count ( ) )
		return 0;

	auto scalar = [ ] ( kv3_kind kind ) {

		return kind == kv3_kind::BOOLEAN || kind == kv3_kind::INTEGER || kind == kv3_kind::REAL || kind == kv3_kind::STRING;

	};

	for ( int32_t child : tree.items [ static_cast < size_t > ( node ) ].children ) {

		const kv3_item& item = tree.items [ static_cast < size_t > ( child ) ];

		if ( out.count ( ) >= graph_field_list_limit || !item.alive || !item.keyed )
			continue;

		if ( scalar ( item.kind ) ) {

			if ( base::same_text ( item.key.get ( ), L"_class" ) || base::same_text ( item.key.get ( ), L"m_nNodeIdx" ) )
				continue;

			graph_field& made = out.emplace ( );

			made.item = child;
			made.key = item.key;
			made.kind = item.kind;

		} else if ( item.kind == kv3_kind::OBJECT ) {

			for ( int32_t inner : item.children ) {

				const kv3_item& sub = tree.items [ static_cast < size_t > ( inner ) ];

				if ( out.count ( ) >= graph_field_list_limit || !sub.alive || !sub.keyed || !scalar ( sub.kind ) )
					continue;

				base::writer key;
				graph_field& made = out.emplace ( );

				key.add ( item.key.get ( ) ).add ( L"." ).add ( sub.key.get ( ) );
				made.item = inner;
				made.key = base::text ( key.text ( ) );
				made.kind = sub.kind;

			}

		}

	}

	return out.count ( );

}

bool assets::set_graph_field ( kv3_tree& tree, int32_t item, const wchar_t* value ) {

	if ( item < 0 || item >= tree.items.count ( ) || !value )
		return false;

	base::writer plain;

	for ( const wchar_t* at = value; *at; at++ )
		plain.add ( *at == 0x2212 ? L'-' : *at );

	value = plain.text ( );

	kv3_item& field = tree.items [ static_cast < size_t > ( item ) ];

	if ( field.kind == kv3_kind::BOOLEAN ) {

		bool flag = base::same_text ( value, L"true" ) || base::same_text ( value, L"1" );

		if ( !flag && !base::same_text ( value, L"false" ) && !base::same_text ( value, L"0" ) )
			return false;

		tree_set_bool ( tree, item, flag );

		return true;

	}

	if ( field.kind == kv3_kind::INTEGER ) {

		int64_t number = 0;

		if ( !base::parse_integer ( value, number ) )
			return false;

		tree_set_number ( tree, item, static_cast < double > ( number ) );

		return true;

	}

	if ( field.kind == kv3_kind::REAL ) {

		double number = 0.0;

		if ( !base::parse_real ( value, number ) )
			return false;

		tree_set_number ( tree, item, number );

		return true;

	}

	if ( field.kind == kv3_kind::STRING ) {

		tree_set_string ( tree, item, value );

		return true;

	}

	return false;

}

bool assets::set_graph_resource ( kv3_tree& tree, int32_t index, const wchar_t* path ) {

	int32_t resources = tree_child ( tree, tree.root, L"m_resources" );

	if ( resources < 0 || index < 0 || index >= tree.items [ static_cast < size_t > ( resources ) ].children.count ( ) || !path )
		return false;

	tree_set_string ( tree, tree.items [ static_cast < size_t > ( resources ) ].children [ static_cast < size_t > ( index ) ], path );

	return true;

}