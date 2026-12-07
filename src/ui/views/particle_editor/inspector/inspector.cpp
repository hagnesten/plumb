#include "ui/views/particle_editor/inspector/inspector.h"
#include "ui/views/particle_editor/editor/editor.h"
#include "ui/views/particle_editor/tree/tree.h"
#include "ui/views/wire/wire.h"
#include "ui/tools/particle_editor/document/document.h"
#include "ui/style/icons/icons.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

double ui::editor_step ( double value, bool whole ) {

	if ( whole )
		return 0.2;

	double size = value < 0.0 ? -value : value;

	return size < 1.0 ? 0.005 : size * 0.005;

}

void ui::app::draw_editor_value ( assets::kv3_tree& tree, int32_t item, int32_t depth, float left, float right, float& y ) {

	if ( editor_edited || item < 0 || item >= tree.items.count ( ) || depth > editor_value_depth )
		return;

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	float chip_h = metric::field - 4.0f;
	assets::kv3_item node = tree.items [ static_cast < size_t > ( item ) ];
	bool linked = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].linked;
	float indent = static_cast < float > ( depth ) * 12.0f;
	float key_right = left + indent + ( right - left - indent ) * editor_key_width;
	math::rect value_area ( key_right + 6.0f, y + 2.0f, right - key_right - 6.0f, row_h - 4.0f );
	base::writer label;

	if ( node.keyed )
		label.add ( editor_field_name ( node.key.get ( ) ) );
	else
		label.add ( L"[" ).number ( tree_position ( tree, item ) ).add ( L"]" );

	if ( node.keyed && base::same_text ( node.key.get ( ), L"_class" ) )
		return;

	bool vector = node.kind == assets::kv3_kind::ARRAY && node.children.count ( ) > 0 && node.children.count ( ) <= 4;

	for ( int32_t child : node.children )
		vector = vector && ( tree.items [ static_cast < size_t > ( child ) ].kind == assets::kv3_kind::REAL || tree.items [ static_cast < size_t > ( child ) ].kind == assets::kv3_kind::INTEGER );

	c.text ( label.text ( ), render::font::SMALL, math::vec2 ( left + indent, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, key_right - left - indent );

	auto commit = [ & ] ( const wchar_t* what, uint64_t merge ) {

		editor_changed ( base::writer ( ).add ( what ).add ( L" " ).add ( node.keyed ? node.key.get ( ) : L"value" ).text ( ), merge );
		editor_edited = true;

	};

	if ( node.kind == assets::kv3_kind::REAL || node.kind == assets::kv3_kind::INTEGER ) {

		double value = node.kind == assets::kv3_kind::REAL ? node.real : static_cast < double > ( node.integer );
		double edited = value;
		bool whole = node.kind == assets::kv3_kind::INTEGER;

		if ( linked ) {

			c.text ( base::writer ( ).fixed ( value, whole ? 0 : 3 ).text ( ), render::font::MONO, math::vec2 ( value_area.x + 6.0f, value_area.center ( ).y ), ink ( tone::INK_FAINT ) );

		} else if ( editor_number ( make_id ( "editor_value", static_cast < int32_t > ( node.id ) ), value_area, edited, editor_step ( editor_drag_start, whole ) ) ) {

			if ( whole )
				edited = static_cast < double > ( static_cast < int64_t > ( edited >= 0.0 ? edited + 0.5 : edited - 0.5 ) );

			if ( edited != value ) {

				assets::tree_set_number ( tree, item, edited );
				commit ( L"Change", editor_merge_base ^ node.id );

			}

		}

		y += row_h;

		return;

	}

	if ( node.kind == assets::kv3_kind::BOOLEAN ) {

		const wchar_t* text = node.integer ? L"true" : L"false";
		float w = wire_chip_width ( c, text );

		if ( gauge_chip ( make_id ( "editor_bool", static_cast < int32_t > ( node.id ) ), math::rect ( value_area.x, y + 2.0f, w, chip_h ), text, node.integer != 0, !linked ) && !linked ) {

			assets::tree_set_bool ( tree, item, node.integer == 0 );
			commit ( L"Toggle", 0 );

		}

		y += row_h;

		return;

	}

	if ( vector ) {

		float gap = 4.0f;
		int32_t count = node.children.count ( );
		float w = ( value_area.w - gap * static_cast < float > ( count - 1 ) ) / static_cast < float > ( count );

		for ( int32_t k = 0; k < count; k++ ) {

			int32_t child = node.children [ static_cast < size_t > ( k ) ];
			const assets::kv3_item& part = tree.items [ static_cast < size_t > ( child ) ];
			double value = part.kind == assets::kv3_kind::REAL ? part.real : static_cast < double > ( part.integer );
			double edited = value;
			math::rect cell ( value_area.x + static_cast < float > ( k ) * ( w + gap ), value_area.y, w, value_area.h );

			if ( linked ) {

				c.text ( base::writer ( ).fixed ( value, 2 ).text ( ), render::font::MONO, math::vec2 ( cell.x + 4.0f, cell.center ( ).y ), ink ( tone::INK_FAINT ), render::align::LEFT, cell.w - 6.0f );

			} else if ( editor_number ( make_id ( "editor_value", static_cast < int32_t > ( part.id ) ), cell, edited, editor_step ( editor_drag_start, part.kind == assets::kv3_kind::INTEGER ) ) && edited != value ) {

				assets::tree_set_number ( tree, child, part.kind == assets::kv3_kind::INTEGER ? static_cast < double > ( static_cast < int64_t > ( edited ) ) : edited );
				commit ( L"Change", editor_merge_base ^ part.id );

				return;

			}

		}

		y += row_h;

		return;

	}

	if ( node.kind == assets::kv3_kind::STRING || node.kind == assets::kv3_kind::NONE || node.kind == assets::kv3_kind::BLOB ) {

		base::writer shown;

		if ( node.kind == assets::kv3_kind::STRING )
			shown.add ( node.text.get ( ) ? node.text.get ( ) : L"" );
		else if ( node.kind == assets::kv3_kind::BLOB )
			shown.add ( L"binary, " ).number ( node.blob.count ( ) ).add ( L" bytes" );
		else
			shown.add ( L"null" );

		c.text ( shown.text ( ), render::font::SMALL, math::vec2 ( value_area.x, value_area.center ( ).y ), ink ( tone::INK_FAINT ), render::align::LEFT, value_area.w );
		y += row_h;

		return;

	}

	c.text ( node.kind == assets::kv3_kind::ARRAY ? base::writer ( ).add ( L"[ " ).number ( node.children.count ( ) ).add ( L" ]" ).text ( ) : L"{ }", render::font::SMALL, math::vec2 ( value_area.x, value_area.center ( ).y ), ink ( tone::INK_FAINT ) );
	y += row_h;

	for ( int32_t child : node.children ) {

		if ( editor_edited )
			return;

		if ( tree.items [ static_cast < size_t > ( child ) ].alive )
			draw_editor_value ( tree, child, depth + 1, left, right, y );

	}

}

void ui::app::draw_editor_inspector ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	float left = area.x + editor_pane_gap;
	float right = area.right ( ) - editor_pane_gap;
	uint64_t scroll_id = make_id ( "editor_inspector_scroll" );

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );
	scroll_region ( scroll_id, area );
	editor_inspector_scroll.target = base::max ( editor_inspector_scroll.target - take_wheel ( scroll_id ) * 40.0f, 0.0f );
	editor_inspector_scroll.offset += ( editor_inspector_scroll.target - editor_inspector_scroll.offset ) * 0.35f;

	if ( editor_system < 0 || editor_system >= editor_effect.systems.count ( ) )
		return;

	c.push_clip ( area );
	editor_edited = false;

	float y = area.y + 10.0f - editor_inspector_scroll.offset;
	assets::effect_system& system = editor_effect.systems [ static_cast < size_t > ( editor_system ) ];
	assets::kv3_tree& tree = system.tree;
	int32_t item = editor_item ? assets::tree_find_id ( tree, editor_item ) : tree.root;
	const wchar_t* title = editor_item ? editor_short_class ( assets::tree_string ( tree, item, L"_class" ) ) : L"System settings";

	c.text ( title, render::font::UI_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, right - left );
	y += row_h + 2.0f;

	base::writer sub;

	if ( editor_item )
		sub.add ( assets::tree_string ( tree, item, L"_class" ) );
	else
		sub.add ( editor_system == 0 ? editor_effect.name.get ( ) : system.path.get ( ) );

	if ( system.linked )
		sub.add ( L", linked game system (read-only)" );

	c.text ( sub.text ( ), render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left );
	y += row_h + 8.0f;

	if ( item >= 0 ) {

		base::list < int32_t > fields = tree.items [ static_cast < size_t > ( item ) ].children;

		for ( int32_t child : fields ) {

			if ( editor_edited )
				break;

			const assets::kv3_item& node = tree.items [ static_cast < size_t > ( child ) ];

			if ( !node.alive )
				continue;

			if ( !editor_item && node.keyed && ( base::same_text ( node.key.get ( ), L"m_Emitters" ) || base::same_text ( node.key.get ( ), L"m_PreEmissionOperators" ) || base::same_text ( node.key.get ( ), L"m_Initializers" ) || base::same_text ( node.key.get ( ), L"m_Operators" ) || base::same_text ( node.key.get ( ), L"m_Renderers" ) || base::same_text ( node.key.get ( ), L"m_Children" ) ) )
				continue;

			draw_editor_value ( tree, child, 0, left, right, y );

		}

	}

	y += 10.0f;
	c.pop_clip ( );

	float content = y + editor_inspector_scroll.offset - area.y;

	editor_inspector_scroll.target = base::min ( editor_inspector_scroll.target, base::max ( content - area.h, 0.0f ) );

}

void ui::app::draw_editor_history ( math::rect area ) {

	render::canvas& c = canvas;
	float row_h = metric::list_row;
	float left = area.x + editor_pane_gap;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( math::rect ( area.x, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );
	c.text ( base::writer ( ).add ( L"History  " ).number ( editor_effect.history.count ( ) ).text ( ), render::font::SMALL_STRONG, math::vec2 ( left, area.y + 6.0f + row_h * 0.5f ), ink ( tone::INK_SOFT ) );
	c.push_clip ( math::rect ( area.x, area.y + row_h + 8.0f, area.w, area.h - row_h - 8.0f ) );

	int32_t shown = static_cast < int32_t > ( ( area.h - row_h - 8.0f ) / row_h );
	int32_t first = base::max ( editor_effect.at - shown + 2, 0 );
	float y = area.y + row_h + 8.0f;

	for ( int32_t i = first; i < editor_effect.history.count ( ) && y < area.bottom ( ); i++ ) {

		math::rect line ( area.x, y, area.w, row_h );
		uint64_t id = make_id ( "editor_history_row", i );
		widget& item = state ( id );

		if ( interact ( id, line, item ) )
			editor_go ( i );

		if ( i == editor_effect.at )
			c.fill ( math::rect ( area.x + 4.0f, y + 1.0f, area.w - 8.0f, row_h - 2.0f ), metric::radius, ink ( tone::SELECT ) );
		else if ( item.hover > 0.01f )
			c.fill ( math::rect ( area.x + 4.0f, y + 1.0f, area.w - 8.0f, row_h - 2.0f ), metric::radius, ink ( tone::HOVER ).fade ( item.hover ) );

		c.text ( editor_effect.history [ static_cast < size_t > ( i ) ].label.get ( ), render::font::SMALL, math::vec2 ( left, line.center ( ).y ), i > editor_effect.at ? ink ( tone::INK_FAINT ) : ink ( tone::INK ), render::align::LEFT, area.w - editor_pane_gap * 2.0f );
		y += row_h;

	}

	c.pop_clip ( );

}