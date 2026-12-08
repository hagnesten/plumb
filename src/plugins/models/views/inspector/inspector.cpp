#include "plugins/models/views/inspector/inspector.h"
#include "plugins/models/views/outliner/outliner.h"
#include "plugins/models/tools/effects/effects.h"
#include "plugins/models/views/selection/selection.h"
#include "plugins/models/views/sculpt_tools/sculpt_tools.h"
#include "base/writer/writer.h"

void models::kv3_value_text ( const assets::kv3_tree& tree, int32_t item, base::writer& out ) {

	const assets::kv3_item& node = tree.items [ static_cast < size_t > ( item ) ];

	switch ( node.kind ) {

		case assets::kv3_kind::BOOLEAN: out.add ( node.integer ? L"true" : L"false" ); break;
		case assets::kv3_kind::INTEGER: out.add ( node.integer < 0 ? L"-" : L"" ).number ( node.integer < 0 ? -node.integer : node.integer ); break;
		case assets::kv3_kind::REAL: out.add ( node.real < 0.0 ? L"-" : L"" ).fixed ( node.real < 0.0 ? -node.real : node.real, 3 ); break;
		case assets::kv3_kind::STRING: out.add ( node.text.get ( ) ? node.text.get ( ) : L"" ); break;
		case assets::kv3_kind::BLOB: out.number ( node.blob.count ( ) ).add ( L" bytes" ); break;
		case assets::kv3_kind::ARRAY: out.number ( node.children.count ( ) ).add ( node.children.count ( ) == 1 ? L" item" : L" items" ); break;
		case assets::kv3_kind::OBJECT: out.number ( node.children.count ( ) ).add ( L" fields" ); break;
		default: out.add ( L"null" ); break;

	}

}

void models::editor::draw_model_history ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	float y = area.y + 6.0f;
	int32_t jump = -1;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( math::rect ( area.x, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::HISTORY, math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 11.0f, ink ( tone::INK_SOFT ) );
	c.text ( base::writer ( ).add ( L"History  " ).number ( model_steps.steps.count ( ) ).text ( ), render::font::SMALL_STRONG, math::vec2 ( left + 20.0f, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );

	if ( icon_button ( make_id ( "model_redo" ), math::vec2 ( right - 10.0f, y + row_h * 0.5f ), 22.0f, icons::REDO, 11.0f, L"Redo (Ctrl+Y)" ) )
		model_redo ( );

	if ( icon_button ( make_id ( "model_undo" ), math::vec2 ( right - 34.0f, y + row_h * 0.5f ), 22.0f, icons::UNDO, 11.0f, L"Undo (Ctrl+Z)" ) )
		model_undo ( );

	y += row_h + 4.0f;
	c.push_clip ( area );

	for ( int32_t k = -1; k < model_steps.steps.count ( ) && y < area.bottom ( ); k++ ) {

		math::rect line ( area.x + 4.0f, y, area.w - 8.0f, row_h );
		uint64_t id = make_id ( "model_history_row", k + 1 );
		plugin::widget& row = state ( id );
		bool current = k + 1 == model_steps.at;
		bool future = k + 1 > model_steps.at;

		if ( interact ( id, line, row ) )
			jump = k + 1;

		if ( current )
			c.fill ( line, metric::radius, ink ( tone::SELECT ) );
		else if ( row.hover > 0.5f )
			c.fill ( line, metric::radius, ink ( tone::HOVER ) );

		c.text ( k < 0 ? L"Opened" : model_steps.steps [ static_cast < size_t > ( k ) ].label.get ( ), render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), future ? ink ( tone::INK_FAINT ) : ink ( tone::INK ), render::align::LEFT, right - left );
		y += row_h;

	}

	c.pop_clip ( );

	if ( jump >= 0 )
		model_go ( jump );

}

void models::editor::draw_model_inspector ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	uint64_t scroll_id = make_id ( "model_inspector_scroll" );

	if ( model_sculpt_on && area.h > sculpt_panel_height + metric::list_row * 2.0f ) {

		draw_sculpt_tools ( math::rect ( area.x, area.y, area.w, sculpt_panel_height ) );
		area.y += sculpt_panel_height;
		area.h -= sculpt_panel_height;

	}

	if ( !model_selection.empty ( ) && area.h > selection_panel_height + metric::list_row * 2.0f ) {

		draw_selection_tools ( math::rect ( area.x, area.y, area.w, selection_panel_height ) );
		area.y += selection_panel_height;
		area.h -= selection_panel_height;

	}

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
	bool fits = picked.kind == assets::outline_kind::HITBOX;

	c.text ( picked.name.get ( ) && *picked.name.get ( ) ? picked.name.get ( ) : L"(unnamed)", render::font::UI_STRONG, math::vec2 ( left + 20.0f, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, right - left - 20.0f - ( fits ? 28.0f : 0.0f ) );

	if ( fits && icon_button ( make_id ( "model_fit_hitbox" ), math::vec2 ( right - 10.0f, y + row_h * 0.5f ), 22.0f, icons::FULL_SCREEN, 11.0f, L"Fit to the vertices weighted to its bone" ) ) {

		c.pop_clip ( );
		model_fit_hitbox ( outline_pick );

		return;

	}
	y += row_h + 8.0f;

	if ( picked.kind == assets::outline_kind::ATTACHMENT ) {

		y = draw_attachment_tools ( y, left, right );
		y = draw_attachment_effect ( y, left, right );

	}

	if ( picked.kind == assets::outline_kind::BONE )
		y = draw_bone_tools ( y, left, right );

	if ( picked.kind == assets::outline_kind::MESH || picked.kind == assets::outline_kind::PHYSICS )
		y = draw_mesh_tools ( y, left, right );

	if ( picked.block < 0 || picked.block >= model.blocks.count ( ) || !model.blocks [ static_cast < size_t > ( picked.block ) ].structured || picked.node < 0 ) {

		c.pop_clip ( );

		return;

	}

	const assets::kv3_tree& tree = model.blocks [ static_cast < size_t > ( picked.block ) ].tree;
	float key_right = left + ( right - left ) * 0.48f;
	int32_t commit_item = -1;
	uint64_t edit_id = make_id ( "model_inspector_edit" );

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

				bool scalar = node.kind == assets::kv3_kind::BOOLEAN || node.kind == assets::kv3_kind::INTEGER || node.kind == assets::kv3_kind::REAL || node.kind == assets::kv3_kind::STRING;
				math::rect cell ( key_right - 4.0f, y + 1.0f, right - key_right + 4.0f, row_h - 2.0f );

				c.text ( key.text ( ), render::font::SMALL, math::vec2 ( indent, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, key_right - indent - 6.0f );

				if ( scalar && inspector_edit_block == picked.block && inspector_edit_item == item ) {

					if ( text_field ( edit_id, inspector_edit, cell, L"", 0, render::font::MONO ) )
						commit_item = item;
					else if ( !focused ( inspector_edit ) && inspector_edit_started + 0.2 < clock )
						inspector_edit_item = -1;

				} else {

					uint64_t cell_id = make_id ( "model_inspector_cell", item );
					plugin::widget& cell_state = state ( cell_id );
					bool clicked = scalar && interact ( cell_id, cell, cell_state );

					if ( scalar && cell_state.hover > 0.5f )
						c.fill ( cell, metric::radius, ink ( tone::HOVER ) );

					c.text ( value.text ( ), render::font::SMALL, math::vec2 ( key_right, y + row_h * 0.5f ), scalar ? ink ( tone::INK ) : ink ( tone::INK_FAINT ), render::align::LEFT, right - key_right );

					if ( clicked ) {

						base::writer start;

						if ( node.kind == assets::kv3_kind::REAL )
							start.add ( node.real < 0.0 ? L"-" : L"" ).fixed ( node.real < 0.0 ? -node.real : node.real, 6 );
						else
							kv3_value_text ( tree, item, start );

						inspector_edit_block = picked.block;
						inspector_edit_item = item;
						inspector_edit_started = clock;
						set_field_text ( inspector_edit, start.text ( ) );
						focus ( edit_id, inspector_edit, true );

					}

				}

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

	if ( commit_item >= 0 ) {

		base::writer label;

		label.add ( L"Set " ).add ( tree.items [ static_cast < size_t > ( commit_item ) ].keyed ? tree.items [ static_cast < size_t > ( commit_item ) ].key.get ( ) : L"value" );
		inspector_edit_item = -1;
		model_set_value ( picked.block, commit_item, inspector_edit.text, label.text ( ) );

	}

}