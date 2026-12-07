#include "plugins/materials/views/params/params.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const int32_t materials::param_section_order [ param_section_count ] = { assets::material_param_texture, assets::material_param_vector, assets::material_param_float, assets::material_param_int, assets::material_param_attribute };

bool materials::param_visible ( const assets::material_row& row, const wchar_t* filter ) {

	return !filter || !*filter || base::contains_folded ( row.name.get ( ), filter );

}

void materials::editor::draw_material_params ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	float key_right = left + ( right - left ) * 0.46f;
	uint64_t scroll_id = make_id ( "material_params_scroll" );
	uint64_t edit_id = make_id ( "material_param_edit" );
	int32_t commit_item = -1;
	int32_t commit_row = -1;
	const assets::kv3_tree& tree = material.blocks [ static_cast < size_t > ( material_table.block ) ].tree;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );

	math::rect filter_area ( area.x + 8.0f, area.y + 6.0f, area.w - 16.0f, row_h + 2.0f );

	text_field ( make_id ( "material_params_filter" ), params_filter, filter_area, L"Filter parameters", icons::SEARCH, render::font::SMALL );

	math::rect list ( area.x, filter_area.bottom ( ) + 6.0f, area.w, area.bottom ( ) - filter_area.bottom ( ) - 6.0f );

	scroll_region ( scroll_id, list );
	params_scroll.target = base::max ( params_scroll.target - take_wheel ( scroll_id ) * 40.0f, 0.0f );
	params_scroll.offset += ( params_scroll.target - params_scroll.offset ) * 0.35f;
	c.push_clip ( list );

	float y = list.y + 4.0f - params_scroll.offset;

	auto value_cell = [ & ] ( int32_t item, int32_t row, const wchar_t* key, bool link ) {

		math::rect cell ( key_right - 4.0f, y + 1.0f, right - key_right + 4.0f, row_h - 2.0f );
		bool picked = row >= 0 && row == param_pick;

		if ( y + row_h > list.y && y < list.bottom ( ) ) {

			if ( picked )
				c.fill ( math::rect ( area.x + 4.0f, y, area.w - 8.0f, row_h ), metric::radius, ink ( tone::SELECT ) );

			c.text ( key, render::font::MONO, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::NAME ), render::align::LEFT, key_right - left - 8.0f );

			if ( param_edit_item == item ) {

				if ( text_field ( edit_id, param_edit, cell, L"", 0, render::font::MONO ) ) {

					commit_item = item;
					commit_row = row;

				} else if ( !focused ( param_edit ) && param_edit_started + 0.2 < clock )
					param_edit_item = -1;

			} else {

				uint64_t cell_id = make_id ( "material_param_cell", item );
				plugin::widget& cell_state = state ( cell_id );
				bool clicked = interact ( cell_id, cell, cell_state );
				base::writer value;

				if ( cell_state.hover > 0.5f )
					c.fill ( cell, metric::radius, ink ( tone::HOVER ) );

				if ( row >= 0 )
					assets::material_row_text ( tree, material_table.rows [ static_cast < size_t > ( row ) ], value );
				else
					value.add ( tree.items [ static_cast < size_t > ( item ) ].text.get ( ) );

				c.text ( value.text ( ), render::font::MONO, math::vec2 ( key_right, y + row_h * 0.5f ), link ? ink ( tone::FUNCTION ) : ink ( tone::NUMBER ), render::align::LEFT, right - key_right );

				if ( clicked ) {

					base::writer start;

					if ( row >= 0 )
						assets::material_row_text ( tree, material_table.rows [ static_cast < size_t > ( row ) ], start );
					else
						start.add ( tree.items [ static_cast < size_t > ( item ) ].text.get ( ) );

					param_pick = row;
					param_edit_item = item;
					param_edit_started = clock;
					set_field_text ( param_edit, start.text ( ) );
					focus ( edit_id, param_edit, true );

				}

			}

		}

		y += row_h;

	};

	if ( material_table.shader_item >= 0 ) {

		c.text ( L"Shader", render::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );
		y += row_h;
		value_cell ( material_table.shader_item, -1, L"m_shaderName", false );
		y += 6.0f;

	}

	for ( int32_t section : param_section_order ) {

		bool any = false;

		for ( int32_t r = 0; r < material_table.rows.count ( ); r++ ) {

			const assets::material_row& row = material_table.rows [ static_cast < size_t > ( r ) ];

			if ( row.kind != section || !param_visible ( row, params_filter.text ) )
				continue;

			if ( !any ) {

				c.text ( assets::material_section_names [ section ], render::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );
				y += row_h;
				any = true;

			}

			value_cell ( row.value, r, row.name.get ( ), section == assets::material_param_texture );

		}

		if ( any )
			y += 6.0f;

	}

	float content = y + params_scroll.offset - list.y;

	params_scroll.target = base::min ( params_scroll.target, base::max ( content - list.h + row_h, 0.0f ) );
	c.pop_clip ( );

	if ( commit_item >= 0 ) {

		base::writer label;

		label.add ( L"Set " ).add ( commit_row >= 0 ? material_table.rows [ static_cast < size_t > ( commit_row ) ].name.get ( ) : L"shader" );
		param_edit_item = -1;

		if ( commit_row >= 0 )
			material_set_value ( commit_row, param_edit.text, label.text ( ) );
		else
			material_set_item ( commit_item, param_edit.text, label.text ( ) );

	}

}