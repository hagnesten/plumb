#include "plugins/particles/views/inspector/inspector.h"
#include "plugins/particles/views/editor/editor.h"
#include "plugins/particles/views/tree/tree.h"
#include "plugins/particles/tools/edits/edits.h"
#include "plugins/particles/tools/document/document.h"
#include "plugins/particles/views/color/color.h"
#include "plugins/particles/views/curve/curve.h"
#include "plugins/particles/views/gradient/gradient.h"
#include "plugins/particles/views/texture/texture.h"
#include "ui/style/icons/icons.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

double particles::editor_step ( double value, bool whole ) {

	if ( whole )
		return 0.2;

	double size = value < 0.0 ? -value : value;

	return size < 1.0 ? 0.005 : size * 0.005;

}

bool particles::editor_enum_like ( const wchar_t* text ) {

	if ( !text || !*text )
		return false;

	bool score = false;

	for ( const wchar_t* at = text; *at; at++ ) {

		if ( !( ( *at >= L'A' && *at <= L'Z' ) || ( *at >= L'0' && *at <= L'9' ) || *at == L'_' ) )
			return false;

		score = score || *at == L'_';

	}

	return score;

}

bool particles::editor_advanced_key ( const wchar_t* key ) {

	if ( !key )
		return false;

	int32_t length = base::text_length ( key );

	return base::starts_with ( key, length, L"m_flOp" ) || base::starts_with ( key, length, L"m_nOp" ) || base::starts_with ( key, length, L"m_bOp" ) || base::same_text ( key, L"m_Notes" ) || base::same_text ( key, L"m_bDisableOperator" ) || base::same_text ( key, L"m_bNormalizeToStopTime" );

}

bool particles::editor_input_class ( const assets::schema_class* owner ) {

	return owner && owner->name.get ( ) && base::starts_with ( owner->name.get ( ), base::text_length ( owner->name.get ( ) ), L"CPerParticle" );

}

void particles::editor::draw_editor_value ( assets::kv3_tree& tree, int32_t item, const assets::schema_class* owner, int32_t depth, float left, float right, float& y ) {

	if ( editor_edited || item < 0 || item >= tree.items.count ( ) || depth > editor_value_depth )
		return;

	const assets::schema_class* inner = nullptr;
	bool skip_type = false;

	if ( !draw_editor_field ( tree, item, owner, depth, left, right, y, inner, skip_type ) )
		return;

	for ( int32_t at = 0; at < tree.items [ static_cast < size_t > ( item ) ].children.count ( ); at++ ) {

		if ( editor_edited )
			return;

		int32_t child = tree.items [ static_cast < size_t > ( item ) ].children [ static_cast < size_t > ( at ) ];
		const assets::kv3_item& part = tree.items [ static_cast < size_t > ( child ) ];

		if ( part.alive && !( skip_type && part.keyed && base::same_text ( part.key.get ( ), L"m_nType" ) ) )
			draw_editor_value ( tree, child, inner, depth + 1, left, right, y );

	}

}

bool particles::editor::draw_editor_field ( assets::kv3_tree& tree, int32_t item, const assets::schema_class* owner, int32_t depth, float left, float right, float& y, const assets::schema_class*& inner, bool& skip_type ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float chip_h = metric::field - 4.0f;
	assets::kv3_item node = tree.items [ static_cast < size_t > ( item ) ];
	bool linked = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].linked;
	float indent = static_cast < float > ( depth ) * 12.0f;
	float key_right = left + indent + ( right - left - indent ) * editor_key_width;

	key_right = base::max ( base::min ( key_right, right - editor_value_least ), left + indent + editor_key_least );

	math::rect value_area ( key_right + 6.0f, y + 2.0f, right - key_right - 6.0f, row_h - 4.0f );
	const assets::schema_param* param = node.keyed ? assets::schema_find_param ( owner, node.key.get ( ) ) : nullptr;
	base::writer label;

	if ( node.keyed && base::same_text ( node.key.get ( ), L"_class" ) )
		return false;

	if ( node.keyed && editor_input_class ( owner ) && node.parent >= 0 && !assets::schema_input_visible ( tree, node.parent, node.key.get ( ) ) )
		return false;

	if ( param )
		label.add ( param->label.get ( ) );
	else if ( node.keyed )
		assets::schema_label ( node.key.get ( ), label );
	else
		label.add ( L"Item " ).number ( tree_position ( tree, item ) );

	bool vector = node.kind == assets::kv3_kind::ARRAY && node.children.count ( ) > 0 && node.children.count ( ) <= 4;

	for ( int32_t child : node.children )
		vector = vector && ( tree.items [ static_cast < size_t > ( child ) ].kind == assets::kv3_kind::REAL || tree.items [ static_cast < size_t > ( child ) ].kind == assets::kv3_kind::INTEGER || tree.items [ static_cast < size_t > ( child ) ].kind == assets::kv3_kind::NONE );

	math::rect label_area ( left + indent, y, key_right - left - indent, row_h );
	uint64_t label_id = make_id ( "editor_label", static_cast < int32_t > ( node.id ) );

	c.text ( label.text ( ), render::font::SMALL, math::vec2 ( label_area.x, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, label_area.w );

	if ( node.keyed && mouse.x >= label_area.x && mouse.x < label_area.right ( ) && mouse.y >= label_area.y && mouse.y < label_area.bottom ( ) )
		tip ( label_id, tree.items [ static_cast < size_t > ( item ) ].key.get ( ), label_area );

	auto commit = [ & ] ( const wchar_t* what, uint64_t merge ) {

		editor_changed ( base::writer ( ).add ( what ).add ( L" " ).add ( label.text ( ) ).text ( ), merge );
		editor_edited = true;

	};

	if ( param && !linked && assets::schema_addable ( *param ) && !editor_is_default ( tree, item, *param ) ) {

		math::rect dot ( label_area.x - 11.0f, y, 10.0f, row_h );
		uint64_t dot_id = make_id ( "editor_reset", static_cast < int32_t > ( node.id ) );
		widget& dot_state = state ( dot_id );

		if ( interact ( dot_id, dot, dot_state ) && editor_reset_value ( tree, item, *param ) ) {

			commit ( L"Reset", 0 );

			return false;

		}

		if ( dot_state.hover > 0.01f ) {

			c.icon ( icons::UNDO, dot.center ( ), 9.0f, ink ( tone::ACCENT ) );
			tip ( dot_id, base::writer ( ).add ( L"Changed from the default. Click to reset it to " ).add ( param->fallback.empty ( ) ? L"the default" : param->fallback.get ( ) ).text ( ), dot );

		} else
			c.circle ( dot.center ( ), 2.5f, ink ( tone::ACCENT ) );

	}

	if ( node.kind == assets::kv3_kind::OBJECT && ( assets::tree_child ( tree, item, L"m_spline" ) >= 0 || assets::tree_child ( tree, item, L"m_Stops" ) >= 0 ) ) {

		bool curve = assets::tree_child ( tree, item, L"m_spline" ) >= 0;
		int32_t entries = assets::tree_child ( tree, item, curve ? L"m_spline" : L"m_Stops" );
		int32_t count = tree.items [ static_cast < size_t > ( entries ) ].children.count ( );
		base::writer summary;

		summary.number ( count ).add ( curve ? ( count == 1 ? L" key" : L" keys" ) : ( count == 1 ? L" stop" : L" stops" ) );
		c.text ( summary.text ( ), render::font::SMALL, math::vec2 ( value_area.x, value_area.center ( ).y ), ink ( tone::INK_FAINT ) );
		y += row_h;

		float inner_left = left + indent + 4.0f;

		if ( curve ? draw_editor_curve ( tree, item, inner_left, right, y ) : draw_editor_gradient ( tree, item, inner_left, right, y ) )
			commit ( L"Edit", editor_merge_base ^ node.id );

		return false;

	}

	auto enum_field = [ & ] ( int32_t target, math::rect area, const assets::schema_param* choices ) {

		const assets::kv3_item& picked = tree.items [ static_cast < size_t > ( target ) ];
		const wchar_t* value = picked.text.get ( ) ? picked.text.get ( ) : L"";
		uint64_t id = make_id ( "editor_enum", static_cast < int32_t > ( picked.id ) );
		widget& state_of = state ( id );
		bool open = editor_enum_open == picked.id;
		base::writer shown;

		assets::schema_enum_text ( value, choices, shown );

		if ( !linked && interact ( id, area, state_of ) )
			editor_enum_open = open ? 0 : picked.id;

		c.fill ( area, metric::radius, ink ( open ? tone::SELECT : state_of.hover > 0.01f && !linked ? tone::HOVER : tone::SUNKEN ) );
		c.text ( shown.text ( ), render::font::SMALL, math::vec2 ( area.x + 6.0f, area.center ( ).y ), linked ? ink ( tone::INK_FAINT ) : ink ( tone::INK ), render::align::LEFT, area.w - 24.0f );

		if ( !linked )
			c.icon ( open ? icons::CHEVRON_UP : icons::CHEVRON_DOWN, math::vec2 ( area.right ( ) - 10.0f, area.center ( ).y ), 8.0f, ink ( tone::INK_FAINT ) );

		if ( state_of.hover > 0.5f )
			tip ( id, value, area );

		y += row_h;

		if ( !open || linked )
			return;

		base::list < const wchar_t* > options;

		if ( choices )
			for ( const base::text& option : choices->options )
				options.push ( option.get ( ) );

		bool listed = false;

		for ( const wchar_t* option : options )
			listed = listed || base::same_text ( option, value );

		if ( !listed )
			options.push ( value );

		for ( int32_t k = 0; k < options.count ( ); k++ ) {

			math::rect line ( area.x, y, area.w, row_h - 2.0f );
			uint64_t option_id = make_id ( "editor_enum_option", static_cast < int32_t > ( picked.id * 64u + static_cast < uint32_t > ( k ) ) );
			widget& option_state = state ( option_id );
			bool current = base::same_text ( options [ static_cast < size_t > ( k ) ], value );
			base::writer name;

			assets::schema_enum_text ( options [ static_cast < size_t > ( k ) ], choices, name );

			if ( interact ( option_id, line, option_state ) && !current ) {

				assets::tree_set_string ( tree, target, options [ static_cast < size_t > ( k ) ] );
				editor_enum_open = 0;
				commit ( L"Set", 0 );

				return;

			}

			if ( option_state.hover > 0.01f )
				c.fill ( line, metric::radius, ink ( tone::HOVER ).fade ( option_state.hover ) );

			if ( current )
				c.icon ( icons::CHECK, math::vec2 ( line.x + 8.0f, line.center ( ).y ), 9.0f, ink ( tone::ACCENT ) );

			c.text ( name.text ( ), render::font::SMALL, math::vec2 ( line.x + 20.0f, line.center ( ).y ), current ? ink ( tone::INK ) : ink ( tone::INK_SOFT ), render::align::LEFT, line.w - 24.0f );
			y += row_h;

		}

		y += 4.0f;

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

			if ( param && param->ranged && param->low >= 0.0 )
				edited = base::max ( edited, 0.0 );

			if ( edited != value ) {

				assets::tree_set_number ( tree, item, edited );
				commit ( L"Change", editor_merge_base ^ node.id );

			}

		}

		y += row_h;

		return false;

	}

	if ( node.kind == assets::kv3_kind::BOOLEAN ) {

		const wchar_t* text = node.integer ? L"On" : L"Off";
		float w = chip_width ( text );

		if ( gauge_chip ( make_id ( "editor_bool", static_cast < int32_t > ( node.id ) ), math::rect ( value_area.x, y + 2.0f, w, chip_h ), text, node.integer != 0, !linked ) && !linked ) {

			assets::tree_set_bool ( tree, item, node.integer == 0 );
			commit ( L"Toggle", 0 );

		}

		y += row_h;

		return false;

	}

	if ( vector ) {

		float gap = node.children.count ( ) >= 4 ? 2.0f : 4.0f;
		int32_t count = node.children.count ( );
		bool colored = ( param && param->type == assets::schema_type::COLOR ) || ( node.keyed && count >= 3 && ( base::contains_folded ( node.key.get ( ), L"color" ) || base::contains_folded ( node.key.get ( ), L"tint" ) ) );
		math::rect cells = value_area;
		double rgb [ 3 ] = { };
		bool picking = false;

		if ( colored ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				const assets::kv3_item& part = tree.items [ static_cast < size_t > ( node.children [ static_cast < size_t > ( k ) ] ) ];

				rgb [ k ] = part.kind == assets::kv3_kind::REAL ? part.real : static_cast < double > ( part.integer );

			}

			math::rect swatch ( cells.x, cells.center ( ).y - editor_swatch * 0.5f, editor_swatch, editor_swatch );
			uint64_t swatch_id = make_id ( "editor_swatch", static_cast < int32_t > ( node.id ) );
			widget& swatch_state = state ( swatch_id );

			picking = editor_color_open == node.id && !linked;

			if ( !linked && interact ( swatch_id, swatch, swatch_state ) ) {

				editor_color_open = picking ? 0 : node.id;
				picking = !picking;

			}

			if ( swatch_state.hover > 0.5f && !linked ) {

				cursor ( plugin::pointer::HAND );
				tip ( swatch_id, picking ? L"Close the colour picker" : L"Open the colour picker", swatch );

			}

			draw_editor_swatch ( swatch, rgb );

			if ( picking )
				c.outline ( math::rect ( swatch.x - 2.0f, swatch.y - 2.0f, swatch.w + 4.0f, swatch.h + 4.0f ), 4.0f, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.5f, ink ( tone::ACCENT ) );

			cells.x += editor_swatch + 6.0f;
			cells.w -= editor_swatch + 6.0f;

		}

		bool chained = false;

		if ( !colored && !linked && count >= 2 ) {

			chained = editor_vector_linked ( node.id );

			uint64_t link_id = make_id ( "editor_vector_link", static_cast < int32_t > ( node.id ) );
			math::vec2 link_at ( cells.x + 8.0f, cells.center ( ).y );

			if ( chained )
				c.fill ( math::rect ( cells.x, cells.y, 16.0f, cells.h ), metric::radius, ink ( tone::SELECT ) );

			if ( icon_button ( link_id, link_at, 16.0f, icons::LINK, 9.0f, chained ? L"Unlink: edit each part on its own" : L"Link: scale all parts together" ) ) {

				if ( chained ) {

					for ( int32_t k = 0; k < editor_vector_links.count ( ); k++ )
						if ( editor_vector_links [ static_cast < size_t > ( k ) ] == node.id ) {

							editor_vector_links.remove_at ( static_cast < size_t > ( k ) );

							break;

						}

				} else
					editor_vector_links.push ( node.id );

				chained = !chained;

			}

			cells.x += 20.0f;
			cells.w -= 20.0f;

		}

		float w = ( cells.w - gap * static_cast < float > ( count - 1 ) ) / static_cast < float > ( count );

		for ( int32_t k = 0; k < count; k++ ) {

			int32_t child = node.children [ static_cast < size_t > ( k ) ];
			const assets::kv3_item& part = tree.items [ static_cast < size_t > ( child ) ];
			double value = part.kind == assets::kv3_kind::REAL ? part.real : static_cast < double > ( part.integer );
			double edited = value;
			math::rect cell ( cells.x + static_cast < float > ( k ) * ( w + gap ), cells.y, w, cells.h );

			if ( part.kind == assets::kv3_kind::NONE ) {

				c.text ( L"\x2013", render::font::MONO, math::vec2 ( cell.x + 6.0f, cell.center ( ).y ), ink ( tone::INK_FAINT ) );

			} else if ( linked ) {

				c.text ( base::writer ( ).fixed ( value, part.kind == assets::kv3_kind::INTEGER ? 0 : 2 ).text ( ), render::font::MONO, math::vec2 ( cell.x + 4.0f, cell.center ( ).y ), ink ( tone::INK_FAINT ), render::align::LEFT, cell.w - 6.0f );

			} else if ( editor_number ( make_id ( "editor_value", static_cast < int32_t > ( part.id ) ), cell, edited, editor_step ( editor_drag_start, part.kind == assets::kv3_kind::INTEGER ) ) && edited != value ) {

				if ( colored )
					edited = base::clamp ( edited, 0.0, 255.0 );

				if ( chained )
					editor_scale_vector ( tree, item, k, value, edited );
				else
					assets::tree_set_number ( tree, child, part.kind == assets::kv3_kind::INTEGER ? static_cast < double > ( static_cast < int64_t > ( edited ) ) : edited );

				commit ( L"Change", editor_merge_base ^ ( chained ? node.id : part.id ) );

				return false;

			}

		}

		y += row_h;

		if ( picking ) {

			bool dropping = editor_eyedrop == node.id;
			math::rect drop ( left + indent + 4.0f, y + 2.0f, right - left - indent - 4.0f, row_h - 2.0f );
			uint64_t drop_id = make_id ( "editor_eyedrop", static_cast < int32_t > ( node.id ) );

			if ( button ( drop_id, drop, dropping ? L"Click a particle in the preview\x2026" : L"Pick from the preview", icons::LOCATION, dropping ) )
				editor_eyedrop = dropping ? 0 : node.id;

			if ( over ( drop ) )
				tip ( drop_id, dropping ? L"Click again to cancel" : L"Take this colour from a particle in the preview", drop );

			y += row_h + 10.0f;

			if ( draw_editor_picker ( node.id, left + indent + 4.0f, right, y, rgb ) ) {

				for ( int32_t k = 0; k < 3; k++ ) {

					int32_t child = node.children [ static_cast < size_t > ( k ) ];

					if ( tree.items [ static_cast < size_t > ( child ) ].kind == assets::kv3_kind::NONE )
						tree.items [ static_cast < size_t > ( child ) ].kind = assets::kv3_kind::INTEGER;

					assets::tree_set_number ( tree, child, tree.items [ static_cast < size_t > ( child ) ].kind == assets::kv3_kind::INTEGER ? static_cast < double > ( static_cast < int64_t > ( rgb [ k ] + 0.5 ) ) : rgb [ k ] );

				}

				commit ( L"Colour", editor_merge_base ^ node.id );

			}

		}

		return false;

	}

	if ( node.kind == assets::kv3_kind::STRING && ( ( param && param->type == assets::schema_type::ENUM ) || editor_enum_like ( node.text.get ( ) ) ) ) {

		enum_field ( item, value_area, param );

		return false;

	}

	if ( editor_texture_field ( node ) ) {

		uint64_t pick_id = make_id ( "editor_texture_pick", static_cast < int32_t > ( node.id ) );
		widget& pick_state = state ( pick_id );
		bool open = editor_texture_open == node.id && !linked;
		const wchar_t* value = node.text.get ( ) && *node.text.get ( ) ? node.text.get ( ) : nullptr;

		if ( !linked && interact ( pick_id, value_area, pick_state ) ) {

			editor_texture_open = open ? 0 : node.id;
			open = !open;

			if ( open )
				set_field_text ( editor_texture_query, L"" );

		}

		c.fill ( value_area, metric::radius, ink ( open ? tone::SELECT : pick_state.hover > 0.01f && !linked ? tone::HOVER : tone::SUNKEN ) );
		c.icon ( icons::PICTURE, math::vec2 ( value_area.x + 10.0f, value_area.center ( ).y ), 10.0f, ink ( tone::INK_SOFT ) );
		c.text ( value ? editor_leaf ( value ) : L"(none)", render::font::SMALL, math::vec2 ( value_area.x + 22.0f, value_area.center ( ).y ), linked ? ink ( tone::INK_FAINT ) : ink ( tone::INK ), render::align::LEFT, value_area.w - 40.0f );

		if ( !linked )
			c.icon ( open ? icons::CHEVRON_UP : icons::CHEVRON_DOWN, math::vec2 ( value_area.right ( ) - 10.0f, value_area.center ( ).y ), 8.0f, ink ( tone::INK_FAINT ) );

		if ( pick_state.hover > 0.5f )
			tip ( pick_id, value ? value : L"No texture set", value_area );

		y += row_h;

		if ( open ) {

			y += 4.0f;

			if ( draw_editor_texture ( tree, item, left + indent + 4.0f, right, y ) )
				commit ( L"Set", 0 );

		}

		return false;

	}

	if ( node.kind == assets::kv3_kind::STRING || node.kind == assets::kv3_kind::NONE || node.kind == assets::kv3_kind::BLOB ) {

		base::writer shown;

		if ( node.kind == assets::kv3_kind::STRING )
			shown.add ( node.text.get ( ) && *node.text.get ( ) ? editor_leaf ( node.text.get ( ) ) : L"(none)" );
		else if ( node.kind == assets::kv3_kind::BLOB )
			shown.add ( L"binary, " ).number ( node.blob.count ( ) ).add ( L" bytes" );
		else
			shown.add ( L"null" );

		math::rect text_area ( value_area.x, value_area.y, value_area.w, value_area.h );
		uint64_t text_id = make_id ( "editor_text", static_cast < int32_t > ( node.id ) );

		c.text ( shown.text ( ), render::font::SMALL, math::vec2 ( value_area.x, value_area.center ( ).y ), ink ( tone::INK_FAINT ), render::align::LEFT, value_area.w );

		if ( node.kind == assets::kv3_kind::STRING && node.text.get ( ) && mouse.x >= text_area.x && mouse.x < text_area.right ( ) && mouse.y >= text_area.y && mouse.y < text_area.bottom ( ) )
			tip ( text_id, tree.items [ static_cast < size_t > ( item ) ].text.get ( ), text_area );

		y += row_h;

		return false;

	}

	const wchar_t* input_type = node.kind == assets::kv3_kind::OBJECT ? assets::tree_string ( tree, item, L"m_nType" ) : nullptr;

	if ( input_type && !*input_type )
		input_type = nullptr;
	if ( input_type && base::starts_with ( input_type, base::text_length ( input_type ), L"PF_TYPE" ) )
		inner = assets::schema_find ( editor_schema, L"CPerParticleFloatInput" );
	else if ( input_type && base::starts_with ( input_type, base::text_length ( input_type ), L"PVEC_TYPE" ) )
		inner = assets::schema_find ( editor_schema, L"CPerParticleVecInput" );

	if ( input_type ) {

		int32_t type_item = assets::tree_child ( tree, item, L"m_nType" );

		enum_field ( type_item, value_area, assets::schema_find_param ( inner, L"m_nType" ) );

	} else {

		c.text ( node.kind == assets::kv3_kind::ARRAY ? base::writer ( ).number ( node.children.count ( ) ).add ( node.children.count ( ) == 1 ? L" item" : L" items" ).text ( ) : L"", render::font::SMALL, math::vec2 ( value_area.x, value_area.center ( ).y ), ink ( tone::INK_FAINT ) );
		y += row_h;

	}

	skip_type = input_type != nullptr;

	return !editor_edited;

}

void particles::editor::draw_editor_unset ( assets::kv3_tree& tree, int32_t item, const assets::schema_class* owner, float left, float right, float& y ) {

	if ( !owner || editor_edited )
		return;

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	bool linked = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].linked;
	base::list < int32_t > missing;

	for ( int32_t p = 0; p < owner->params.count ( ); p++ )
		if ( assets::tree_child ( tree, item, owner->params [ static_cast < size_t > ( p ) ].key.get ( ) ) < 0 )
			missing.push ( p );

	if ( missing.empty ( ) )
		return;

	y += 6.0f;

	math::rect head ( left - 6.0f, y, right - left + 12.0f, row_h );
	uint64_t head_id = make_id ( "editor_unset_head" );
	widget& head_state = state ( head_id );

	if ( interact ( head_id, head, head_state ) )
		editor_unset_open = !editor_unset_open;

	if ( head_state.hover > 0.01f )
		c.fill ( head, metric::radius, ink ( tone::HOVER ).fade ( head_state.hover ) );

	c.icon ( editor_unset_open ? icons::CHEVRON_DOWN : icons::CHEVRON_RIGHT, math::vec2 ( left + 4.0f, head.center ( ).y ), 8.0f, ink ( tone::INK_FAINT ) );
	c.text ( base::writer ( ).add ( L"Not set  " ).number ( missing.count ( ) ).text ( ), render::font::SMALL_STRONG, math::vec2 ( left + 16.0f, head.center ( ).y ), ink ( tone::INK_SOFT ) );
	c.text ( L"uses the game's default", render::font::SMALL, math::vec2 ( right, head.center ( ).y ), ink ( tone::INK_FAINT ), render::align::RIGHT, ( right - left ) * 0.5f );
	y += row_h;

	if ( !editor_unset_open )
		return;

	float key_right = base::max ( base::min ( left + ( right - left ) * editor_key_width, right - editor_value_least ), left + editor_key_least );

	for ( int32_t p : missing ) {

		const assets::schema_param& param = owner->params [ static_cast < size_t > ( p ) ];
		bool addable = assets::schema_addable ( param ) && !linked;
		math::rect line ( left - 6.0f, y, right - left + 12.0f, row_h );
		uint64_t id = make_id ( "editor_unset", p );
		widget& row = state ( id );

		if ( addable && interact ( id, line, row ) ) {

			assets::schema_add_value ( tree, item, param );
			editor_changed ( base::writer ( ).add ( L"Set " ).add ( param.label.get ( ) ).text ( ), 0 );
			editor_edited = true;

			return;

		}

		if ( addable && row.hover > 0.01f ) {

			c.fill ( line, metric::radius, ink ( tone::HOVER ).fade ( row.hover ) );
			c.icon ( icons::ADD, math::vec2 ( right - 6.0f, line.center ( ).y ), 9.0f, ink ( tone::INK_SOFT ) );
			tip ( id, param.key.get ( ), line );

		}

		float focus_fade = base::same_text ( editor_focus_key.get ( ), param.key.get ( ) ) ? static_cast < float > ( 1.0 - ( clock - editor_focus_at ) / 2.5 ) : 0.0f;

		if ( focus_fade > 0.0f ) {

			if ( clock - editor_focus_at < 0.2 )
				editor_inspector_scroll.target = base::max ( editor_inspector_scroll.offset + y - editor_inspector_top - 120.0f, 0.0f );

			c.outline ( line, metric::radius, ink ( tone::ACCENT ).fade ( 0.12f * focus_fade ), 1.5f, ink ( tone::ACCENT ).fade ( focus_fade ) );
			redraw ( 2 );

		}

		c.text ( param.label.get ( ), render::font::SMALL, math::vec2 ( left, line.center ( ).y ), ink ( tone::INK_FAINT ), render::align::LEFT, key_right - left );

		base::writer hint;

		if ( param.type == assets::schema_type::ENUM )
			assets::schema_enum_text ( param.fallback.get ( ), &param, hint );
		else if ( param.type == assets::schema_type::FLOAT_INPUT || param.type == assets::schema_type::VECTOR_INPUT )
			hint.add ( L"input" );
		else if ( param.type == assets::schema_type::OBJECT || param.type == assets::schema_type::ARRAY || param.type == assets::schema_type::RAW )
			hint.add ( L"structure" );
		else if ( !param.fallback.empty ( ) ) {

			hint.add ( L"often " );

			for ( const wchar_t* at = param.fallback.get ( ); *at; at++ ) {

				if ( at [ 0 ] == L'n' && at [ 1 ] == L'u' && at [ 2 ] == L'l' && at [ 3 ] == L'l' ) {

					hint.add ( L'\x2013' );
					at += 3;

					continue;

				}

				hint.add ( *at );

			}

		}

		c.text ( hint.text ( ), render::font::SMALL, math::vec2 ( key_right + 6.0f, line.center ( ).y ), ink ( tone::INK_FAINT ).fade ( 0.7f ), render::align::LEFT, right - key_right - 24.0f );
		y += row_h;

	}

}

void particles::editor::draw_editor_inspector ( math::rect area ) {

	plugin::painter& c = paint ( );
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
	editor_number_last = editor_number_ids;
	editor_number_ids.clear ( );
	editor_inspector_top = area.y;

	float y = area.y + 10.0f - editor_inspector_scroll.offset;
	assets::effect_system& system = editor_effect.systems [ static_cast < size_t > ( editor_system ) ];
	assets::kv3_tree& tree = system.tree;
	int32_t item = editor_item ? assets::tree_find_id ( tree, editor_item ) : tree.root;
	bool child_entry = item >= 0 && editor_item && section_of_list ( tree, tree.items [ static_cast < size_t > ( item ) ].parent ) == editor_children_section;
	const wchar_t* class_name = !editor_item ? L"CParticleSystemDefinition" : child_entry ? L"ParticleChildrenInfo_t" : assets::tree_string ( tree, item, L"_class" );
	const assets::schema_class* owner = assets::schema_find ( editor_schema, class_name );
	base::writer title;

	if ( !editor_item )
		title.add ( L"System settings" );
	else if ( child_entry ) {

		title.add ( L"Child: " );
		editor_system_label ( assets::tree_string ( tree, item, L"m_ChildRef" ), editor_effect.name.get ( ), title );

	} else if ( owner )
		title.add ( owner->friendly.get ( ) );
	else
		assets::schema_friendly ( class_name, title );

	c.text ( title.text ( ),render::font::UI_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, right - left );
	y += row_h + 2.0f;

	base::writer sub;
	uint32_t glyph = icons::SETTINGS;

	if ( editor_item && owner ) {

		glyph = editor_category_icon ( owner->category );
		sub.add ( assets::schema_category_titles [ static_cast < int32_t > ( owner->category ) ] ).add ( L"  \x00B7  " ).add ( class_name );

	} else if ( editor_item )
		sub.add ( class_name ? class_name : L"" );
	else
		sub.add ( editor_system == 0 ? editor_effect.name.get ( ) : system.path.get ( ) );

	c.icon ( glyph, math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 11.0f, ink ( tone::INK_SOFT ) );
	c.text ( sub.text ( ), render::font::SMALL, math::vec2 ( left + 18.0f, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left - 18.0f );
	y += row_h;

	if ( editor_item && !child_entry && !editor_simulated ( class_name, owner ? owner->section.get ( ) : L"" ) ) {

		c.icon ( icons::WARNING, math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 10.0f, ink ( tone::INK_SOFT ) );
		c.text ( L"Not simulated in the preview yet; kept and saved as is", render::font::SMALL, math::vec2 ( left + 18.0f, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left - 18.0f );
		y += row_h;

	}

	float cost = item >= 0 && editor_item ? editor_module_cost ( editor_system, item ) : -1.0f;

	if ( cost >= 0.0f ) {

		c.icon ( icons::GAUGE, math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 10.0f, ink ( tone::INK_SOFT ) );
		c.text ( base::writer ( ).add ( L"Costs " ).fixed ( cost * 1000000.0f, cost < 0.00001f ? 2 : 1 ).add ( L" \x00B5s per step in the preview" ).text ( ), render::font::SMALL, math::vec2 ( left + 18.0f, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left - 18.0f );
		y += row_h;

	}

	if ( system.linked ) {

		c.icon ( icons::LINK, math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 10.0f, ink ( tone::INK_SOFT ) );
		c.text ( L"Linked game system, read-only", render::font::SMALL, math::vec2 ( left + 18.0f, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left - 112.0f );

		math::rect fork ( right - 92.0f, y, 92.0f, row_h );

		if ( button ( make_id ( "editor_fork_linked" ), fork, L"Fork to edit", icons::COPY, false ) ) {

			c.pop_clip ( );
			editor_fork_linked ( editor_system );

			return;

		}

		if ( over ( fork ) )
			tip ( make_id ( "editor_fork_linked" ), L"Copy this game system and its children into the effect's folder and point every reference at the copy", fork );

		y += row_h;

	}

	if ( owner && owner->help.get ( ) && *owner->help.get ( ) )
		y += c.paragraph ( owner->help.get ( ), render::font::SMALL, math::vec2 ( left, y + 4.0f ), right - left, ink ( tone::INK_SOFT ) ) + 8.0f;

	if ( editor_item && item >= 0 )
		draw_editor_actions ( left, right, y );

	y += 6.0f;
	c.fill ( math::rect ( left, y, right - left, 1.0f ), 0.0f, ink ( tone::LINE ) );
	y += 8.0f;

	if ( item >= 0 ) {

		base::list < int32_t > fields = tree.items [ static_cast < size_t > ( item ) ].children;
		int32_t advanced = 0;

		for ( int32_t pass = 0; pass < 2; pass++ ) {

			if ( pass == 1 ) {

				if ( advanced == 0 || editor_edited )
					break;

				y += 6.0f;

				math::rect head ( left - 6.0f, y, right - left + 12.0f, row_h );
				uint64_t head_id = make_id ( "editor_advanced_head" );
				widget& head_state = state ( head_id );

				if ( interact ( head_id, head, head_state ) )
					editor_advanced_open = !editor_advanced_open;

				if ( head_state.hover > 0.01f )
					c.fill ( head, metric::radius, ink ( tone::HOVER ).fade ( head_state.hover ) );

				c.icon ( editor_advanced_open ? icons::CHEVRON_DOWN : icons::CHEVRON_RIGHT, math::vec2 ( left + 4.0f, head.center ( ).y ), 8.0f, ink ( tone::INK_FAINT ) );
				c.text ( base::writer ( ).add ( L"Advanced  " ).number ( advanced ).text ( ), render::font::SMALL_STRONG, math::vec2 ( left + 16.0f, head.center ( ).y ), ink ( tone::INK_SOFT ) );
				c.text ( L"strength, fades, timing, end cap", render::font::SMALL, math::vec2 ( right, head.center ( ).y ), ink ( tone::INK_FAINT ), render::align::RIGHT, ( right - left ) * 0.55f );
				y += row_h;

				if ( !editor_advanced_open )
					break;

			}

			for ( int32_t child : fields ) {

				if ( editor_edited )
					break;

				const assets::kv3_item& node = tree.items [ static_cast < size_t > ( child ) ];

				if ( !node.alive )
					continue;

				bool listed = false;

				for ( int32_t s = 0; s < assets::schema_section_count && !editor_item; s++ )
					listed = listed || ( node.keyed && base::same_text ( node.key.get ( ), assets::schema_section_keys [ s ] ) );

				if ( listed || ( !editor_item && node.keyed && base::same_text ( node.key.get ( ), L"m_Children" ) ) )
					continue;

				bool extra = editor_item && !child_entry && node.keyed && editor_advanced_key ( node.key.get ( ) );

				if ( pass == 0 && extra )
					advanced++;

				if ( extra != ( pass == 1 ) )
					continue;

				draw_editor_value ( tree, child, owner, 0, left, right, y );

			}

		}

		if ( !editor_edited )
			draw_editor_unset ( tree, item, owner, left, right, y );

	}

	y += 10.0f;
	c.pop_clip ( );

	float content = y + editor_inspector_scroll.offset - area.y;

	editor_inspector_scroll.target = base::min ( editor_inspector_scroll.target, base::max ( content - area.h, 0.0f ) );

}

void particles::editor::draw_editor_history ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + editor_pane_gap;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( math::rect ( area.x, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::HISTORY, math::vec2 ( left + 6.0f, area.y + 6.0f + row_h * 0.5f ), 11.0f, ink ( tone::INK_SOFT ) );
	c.text ( base::writer ( ).add ( L"History  " ).number ( editor_effect.history.count ( ) ).text ( ), render::font::SMALL_STRONG, math::vec2 ( left + 20.0f, area.y + 6.0f + row_h * 0.5f ), ink ( tone::INK_SOFT ) );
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

		c.text ( editor_effect.history [ static_cast < size_t > ( i ) ].label.get ( ), render::font::SMALL, math::vec2 ( left + 20.0f, line.center ( ).y ), i > editor_effect.at ? ink ( tone::INK_FAINT ) : ink ( tone::INK ), render::align::LEFT, area.w - editor_pane_gap * 2.0f - 20.0f );
		y += row_h;

	}

	c.pop_clip ( );

}