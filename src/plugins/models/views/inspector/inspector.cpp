#include "plugins/models/views/inspector/inspector.h"
#include "plugins/models/views/outliner/outliner.h"
#include "base/writer/writer.h"

void models::kv3_value_text ( const assets::kv3_tree& tree, int32_t item, base::writer& out ) {

	const assets::kv3_item& node = tree.items [ static_cast < size_t > ( item ) ];

	switch ( node.kind ) {

		case assets::kv3_kind::BOOLEAN: out.add ( node.integer ? L"true" : L"false" ); break;
		case assets::kv3_kind::INTEGER: out.number ( node.integer ); break;
		case assets::kv3_kind::REAL: out.fixed ( node.real, 3 ); break;
		case assets::kv3_kind::STRING: out.add ( node.text.get ( ) ? node.text.get ( ) : L"" ); break;
		case assets::kv3_kind::BLOB: out.number ( node.blob.count ( ) ).add ( L" bytes" ); break;
		case assets::kv3_kind::ARRAY: out.number ( node.children.count ( ) ).add ( node.children.count ( ) == 1 ? L" item" : L" items" ); break;
		case assets::kv3_kind::OBJECT: out.number ( node.children.count ( ) ).add ( L" fields" ); break;
		default: out.add ( L"null" ); break;

	}

}

void models::editor::draw_model_inspector ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	uint64_t scroll_id = make_id ( "model_inspector_scroll" );

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );
	scroll_region ( scroll_id, area );
	inspector_scroll.target = base::max ( inspector_scroll.target - take_wheel ( scroll_id ) * 40.0f, 0.0f );
	inspector_scroll.offset += ( inspector_scroll.target - inspector_scroll.offset ) * 0.35f;
	c.push_clip ( area );

	float y = area.y + 10.0f - inspector_scroll.offset;

	if ( outline_pick < 0 || outline_pick >= model_outline.count ( ) ) {

		c.text ( L"Pick an item in the outline to see its fields.", render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left );
		c.pop_clip ( );

		return;

	}

	const assets::outline_item& picked = model_outline [ static_cast < size_t > ( outline_pick ) ];

	c.icon ( outline_glyph ( picked.kind ), math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 11.0f, ink ( tone::INK_SOFT ) );
	c.text ( picked.name.get ( ) && *picked.name.get ( ) ? picked.name.get ( ) : L"(unnamed)", render::font::UI_STRONG, math::vec2 ( left + 20.0f, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, right - left - 20.0f );
	y += row_h + 8.0f;

	if ( picked.block < 0 || picked.block >= model.blocks.count ( ) || !model.blocks [ static_cast < size_t > ( picked.block ) ].structured || picked.node < 0 ) {

		c.pop_clip ( );

		return;

	}

	const assets::kv3_tree& tree = model.blocks [ static_cast < size_t > ( picked.block ) ].tree;
	float key_right = left + ( right - left ) * 0.48f;

	if ( picked.kind == assets::outline_kind::BONE && picked.stat >= 0 ) {

		int32_t skeleton = assets::tree_child ( tree, tree.root, L"m_modelSkeleton" );
		int32_t bone = static_cast < int32_t > ( picked.stat );

		for ( int32_t k = 0; skeleton >= 0 && k < tree.items [ static_cast < size_t > ( skeleton ) ].children.count ( ); k++ ) {

			int32_t list = tree.items [ static_cast < size_t > ( skeleton ) ].children [ static_cast < size_t > ( k ) ];
			const assets::kv3_item& column = tree.items [ static_cast < size_t > ( list ) ];

			if ( column.kind != assets::kv3_kind::ARRAY || bone >= column.children.count ( ) )
				continue;

			int32_t cell = column.children [ static_cast < size_t > ( bone ) ];
			const assets::kv3_item& value_node = tree.items [ static_cast < size_t > ( cell ) ];
			base::writer value;

			if ( value_node.kind == assets::kv3_kind::ARRAY ) {

				for ( int32_t v = 0; v < value_node.children.count ( ); v++ ) {

					if ( v )
						value.add ( L"  " );

					kv3_value_text ( tree, value_node.children [ static_cast < size_t > ( v ) ], value );

				}

			} else
				kv3_value_text ( tree, cell, value );

			c.text ( column.key.get ( ), render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, key_right - left - 6.0f );
			c.text ( value.text ( ), render::font::SMALL, math::vec2 ( key_right, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, right - key_right );
			y += row_h;

		}

		c.pop_clip ( );

		return;

	}
	int32_t rows = 0;
	base::list < int32_t > stack;
	base::list < int32_t > depths;

	stack.push ( picked.node );
	depths.push ( 0 );

	while ( !stack.empty ( ) && rows < inspector_row_limit ) {

		int32_t item = stack [ static_cast < size_t > ( stack.count ( ) - 1 ) ];
		int32_t depth = depths [ static_cast < size_t > ( depths.count ( ) - 1 ) ];
		const assets::kv3_item& node = tree.items [ static_cast < size_t > ( item ) ];

		stack.pop ( );
		depths.pop ( );

		if ( item != picked.node || ( node.kind != assets::kv3_kind::OBJECT && node.kind != assets::kv3_kind::ARRAY ) ) {

			base::writer key;
			base::writer value;
			float indent = left + static_cast < float > ( base::max ( depth - 1, 0 ) ) * 12.0f;

			if ( node.keyed )
				key.add ( node.key.get ( ) );
			else
				key.add ( L"Item " ).number ( assets::tree_position ( tree, item ) );

			kv3_value_text ( tree, item, value );

			if ( y + row_h > area.y && y < area.bottom ( ) ) {

				c.text ( key.text ( ), render::font::SMALL, math::vec2 ( indent, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, key_right - indent - 6.0f );
				c.text ( value.text ( ), render::font::SMALL, math::vec2 ( key_right, y + row_h * 0.5f ), node.kind == assets::kv3_kind::OBJECT || node.kind == assets::kv3_kind::ARRAY ? ink ( tone::INK_FAINT ) : ink ( tone::INK ), render::align::LEFT, right - key_right );

			}

			y += row_h;
			rows++;

		}

		if ( node.kind == assets::kv3_kind::OBJECT || node.kind == assets::kv3_kind::ARRAY ) {

			for ( int32_t k = node.children.count ( ) - 1; k >= 0; k-- ) {

				int32_t child = node.children [ static_cast < size_t > ( k ) ];

				if ( !tree.items [ static_cast < size_t > ( child ) ].alive )
					continue;

				stack.push ( child );
				depths.push ( depth + 1 );

			}

		}

	}

	c.pop_clip ( );

}