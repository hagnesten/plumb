#include "plugins/models/views/graph/graph.h"
#include "plugins/models/tools/graph/graph.h"
#include "plugins/models/tools/graph_edit/graph_edit.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void models::short_node_kind ( const wchar_t* kind, base::writer& out ) {

	const wchar_t* at = kind ? kind : L"";

	if ( base::starts_with ( at, base::text_length ( at ), L"CNm" ) )
		at += 3;

	if ( base::starts_with ( at, base::text_length ( at ), L"ControlParameter" ) )
		at += 16;

	int32_t length = base::text_length ( at );

	if ( length > 4 && base::ends_with_folded ( at, L"Node" ) )
		length -= 4;

	for ( int32_t k = 0; k < length; k++ )
		out.add ( at [ k ] );

}

void models::editor::draw_model_graph ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + 12.0f;
	float y = area.y + 8.0f;
	const wchar_t* clip_path = assets::graph_clip_path ( model_graph, model_graph_values, model_graph_clip );
	base::writer title;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::LAYERS, math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 11.0f, ink ( tone::INK_SOFT ) );
	title.add ( model_graph_path.get ( ) ).add ( L"   " ).number ( model_graph.nodes.count ( ) ).add ( L" nodes" );
	c.text ( title.text ( ), render::font::SMALL_STRONG, math::vec2 ( left + 20.0f, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, area.w * 0.6f );

	if ( icon_button ( make_id ( "model_graph_close" ), math::vec2 ( area.right ( ) - 20.0f, y + row_h * 0.5f ), 22.0f, icons::CLOSE, 10.0f, L"Close the graph" ) ) {

		model_graph_open = false;
		redraw ( 2 );

		return;

	}

	if ( icon_button ( make_id ( "model_graph_save" ), math::vec2 ( area.right ( ) - 46.0f, y + row_h * 0.5f ), 22.0f, icons::EXPORT, 11.0f, L"Save the graph as .vnmgraph_c into the folder, keeping its game path, then reload and compare" ) ) {

		base::writer note;

		model_save_graph ( model_save_folder.text, note );
		model_save_note = base::text ( note.text ( ) );

	}

	y += row_h + 6.0f;

	float split = area.x + base::min ( graph_parameter_width, base::max ( area.w * 0.36f, base::min ( area.w * 0.56f, graph_parameter_width ) ) );
	float names_w = 0.0f;

	for ( int32_t p = 0; p < model_graph.parameters.count ( ) && p < graph_field_limit; p++ )
		names_w = base::max ( names_w, c.measure ( model_graph.parameters [ static_cast < size_t > ( p ) ].get ( ), render::font::SMALL ) );

	float field_x = left + base::min ( names_w + 10.0f, ( split - left ) * 0.62f );

	c.push_clip ( math::rect ( area.x, y, split - area.x, area.bottom ( ) - y ) );

	for ( int32_t p = 0; p < model_graph.parameters.count ( ) && p < graph_field_limit && y + row_h < area.bottom ( ); p++ ) {

		base::writer kind;

		short_node_kind ( model_graph.parameter_kinds [ static_cast < size_t > ( p ) ].get ( ), kind );
		c.text ( model_graph.parameters [ static_cast < size_t > ( p ) ].get ( ), render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, field_x - left - 6.0f );

		math::rect field ( field_x, y + 1.0f, split - field_x - 8.0f, row_h - 2.0f );

		if ( text_field ( make_id ( "model_graph_value", p ), model_graph_fields [ p ], field, kind.text ( ), 0, render::font::MONO ) )
			model_set_graph_value ( model_graph.parameters [ static_cast < size_t > ( p ) ].get ( ), model_graph_fields [ p ].text );

		y += row_h + 2.0f;

	}

	c.pop_clip ( );
	c.fill ( math::rect ( split, area.y + row_h + 10.0f, 1.0f, area.h - row_h - 10.0f ), 0.0f, ink ( tone::LINE ) );

	math::rect chain ( split + 12.0f, area.y + row_h + 16.0f, area.right ( ) - split - 24.0f, area.h - row_h - 24.0f );
	math::rect fields_area;

	if ( model_graph_pick >= 0 && model_graph_pick < model_graph.nodes.count ( ) && chain.h > graph_node_height * 2.0f + row_h * 3.0f ) {

		float fields_h = base::min ( chain.h * 0.55f, row_h * 7.0f + 12.0f );

		fields_area = math::rect ( chain.x, chain.bottom ( ) - fields_h, chain.w, fields_h );
		chain.h -= fields_h + 8.0f;

	}
	float x = chain.x;
	float box_y = chain.y;
	float node_w = base::clamp ( ( chain.w - graph_node_gap * 2.0f ) / 3.0f, 96.0f, graph_node_width );

	c.push_clip ( chain );

	for ( int32_t k = 0; k < model_graph_active.count ( ); k++ ) {

		int32_t index = model_graph_active [ static_cast < size_t > ( k ) ];
		const assets::nm_graph_node& node = model_graph.nodes [ static_cast < size_t > ( index ) ];
		bool clip = index == model_graph_clip;

		if ( x + node_w > chain.right ( ) && x > chain.x ) {

			x = chain.x;
			box_y += graph_node_height + graph_node_gap;

		}

		if ( box_y + graph_node_height > chain.bottom ( ) )
			break;

		math::rect box ( x, box_y, node_w, graph_node_height );
		base::writer kind;
		const wchar_t* path = node.path.get ( ) ? node.path.get ( ) : L"";
		const wchar_t* last = path;

		for ( const wchar_t* at = path; *at; at++ )
			if ( *at == L'/' )
				last = at + 1;

		short_node_kind ( node.kind.get ( ), kind );

		uint64_t box_id = make_id ( "model_graph_node", index );
		plugin::widget& box_state = state ( box_id );

		if ( interact ( box_id, box, box_state ) ) {

			model_graph_pick = model_graph_pick == index ? -1 : index;
			redraw ( 2 );

		}

		if ( index == model_graph_pick )
			c.outline ( box, metric::radius, clip ? ink ( tone::SELECT ) : ink ( tone::BASE ), 1.5f, ink ( tone::ACCENT ) );
		else
			c.fill ( box, metric::radius, clip ? ink ( tone::SELECT ) : ink ( tone::BASE ) );
		c.fill ( math::rect ( box.x, box.y, 3.0f, box.h ), 0.0f, clip ? ink ( tone::ACCENT ) : ink ( tone::LINE ) );
		c.text ( kind.text ( ), render::font::SMALL_STRONG, math::vec2 ( box.x + 10.0f, box.y + 14.0f ), ink ( tone::INK ), render::align::LEFT, box.w - 16.0f );

		if ( clip && clip_path ) {

			const wchar_t* clip_last = clip_path;

			for ( const wchar_t* at = clip_path; *at; at++ )
				if ( *at == L'/' )
					clip_last = at + 1;

			c.text ( clip_last, render::font::SMALL, math::vec2 ( box.x + 10.0f, box.y + 31.0f ), ink ( tone::ACCENT ), render::align::LEFT, box.w - 16.0f );

		} else
			c.text ( *last ? last : L"-", render::font::SMALL, math::vec2 ( box.x + 10.0f, box.y + 31.0f ), ink ( tone::INK_SOFT ), render::align::LEFT, box.w - 16.0f );

		if ( k + 1 < model_graph_active.count ( ) && x + node_w * 2.0f + graph_node_gap <= chain.right ( ) )
			c.fill ( math::rect ( box.right ( ), box.center ( ).y, graph_node_gap, 1.0f ), 0.0f, ink ( tone::INK_FAINT ) );

		x += node_w + graph_node_gap;

	}

	if ( model_graph_active.empty ( ) || model_graph_clip < 0 )
		c.text ( L"No clip is reached with these parameters.", render::font::SMALL, math::vec2 ( chain.x, chain.y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, chain.w );

	c.pop_clip ( );

	if ( fields_area.w <= 0.0f )
		return;

	assets::kv3_tree& tree = model_graph.tree;
	base::list < assets::graph_field > fields;
	base::writer heading;
	base::writer kind;

	assets::graph_node_fields ( tree, model_graph.nodes [ static_cast < size_t > ( model_graph_pick ) ].item, fields );
	short_node_kind ( model_graph.nodes [ static_cast < size_t > ( model_graph_pick ) ].kind.get ( ), kind );
	heading.add ( L"Node " ).number ( model_graph_pick ).add ( L"  " ).add ( kind.text ( ) ).add ( L"  " ).number ( fields.count ( ) ).add ( L" fields" );
	c.fill ( math::rect ( fields_area.x, fields_area.y - 4.0f, fields_area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.text ( heading.text ( ), render::font::SMALL_STRONG, math::vec2 ( fields_area.x, fields_area.y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, fields_area.w );

	if ( model_graph_fields_node != model_graph_pick ) {

		model_graph_fields_node = model_graph_pick;

		for ( int32_t k = 0; k < graph_node_field_rows && k < fields.count ( ); k++ ) {

			base::writer value;

			assets::graph_field_text ( tree, fields [ static_cast < size_t > ( k ) ].item, value );
			set_field_text ( model_graph_node_fields [ k ], value.text ( ) );

		}

	}

	int32_t columns = fields_area.w < 640.0f ? 1 : 2;
	float column_w = columns == 1 ? fields_area.w : ( fields_area.w - 12.0f ) * 0.5f;
	float label_w = base::min ( 190.0f, column_w * 0.6f );
	float row_y = fields_area.y + row_h + 4.0f;

	c.push_clip ( fields_area );

	for ( int32_t k = 0; k < graph_node_field_rows && k < fields.count ( ); k++ ) {

		int32_t column = k % columns;
		float column_x = fields_area.x + column * ( column_w + 12.0f );
		float field_y = row_y + static_cast < float > ( k / columns ) * ( row_h + 2.0f );

		if ( field_y + row_h > fields_area.bottom ( ) )
			break;

		c.text ( fields [ static_cast < size_t > ( k ) ].key.get ( ), render::font::SMALL, math::vec2 ( column_x, field_y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, label_w - 6.0f );

		math::rect box ( column_x + label_w, field_y + 1.0f, column_w - label_w, row_h - 2.0f );

		if ( text_field ( make_id ( "model_graph_node_field", k ), model_graph_node_fields [ k ], box, L"", 0, render::font::MONO ) ) {

			base::writer note;

			model_graph_set_field ( model_graph_pick, fields [ static_cast < size_t > ( k ) ].key.get ( ), model_graph_node_fields [ k ].text, note );
			model_save_note = base::text ( note.text ( ) );

		}

	}

	c.pop_clip ( );

}