#include "plugins/particles/views/tree/tree.h"
#include "plugins/particles/views/editor/editor.h"
#include "ui/style/icons/icons.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

const wchar_t* particles::editor_short_class ( const wchar_t* name ) {

	if ( !name )
		return L"";

	if ( name [ 0 ] == L'C' && name [ 1 ] == L'_' && name [ 2 ] == L'O' && name [ 3 ] == L'P' && name [ 4 ] == L'_' )
		return name + 5;

	if ( name [ 0 ] == L'C' && name [ 1 ] == L'_' && name [ 2 ] == L'I' && name [ 3 ] == L'N' && name [ 4 ] == L'I' && name [ 5 ] == L'T' && name [ 6 ] == L'_' )
		return name + 7;

	return name;

}

const wchar_t* particles::editor_field_name ( const wchar_t* key ) {

	if ( !key || key [ 0 ] != L'm' || key [ 1 ] != L'_' )
		return key ? key : L"";

	const wchar_t* rest = key + 2;
	const wchar_t* at = rest;

	while ( *at >= L'a' && *at <= L'z' )
		at++;

	return *at >= L'A' && *at <= L'Z' && at - rest <= 3 ? at : rest;

}

uint32_t particles::editor_category_icon ( assets::schema_category category ) {

	switch ( category ) {

		case assets::schema_category::EMIT: return icons::BOLT;
		case assets::schema_category::POSITION: return icons::LOCATION;
		case assets::schema_category::VELOCITY: return icons::ARROW_UP;
		case assets::schema_category::LIFETIME: return icons::STOPWATCH;
		case assets::schema_category::SIZE: return icons::ZOOM_IN;
		case assets::schema_category::COLOR: return icons::COLOR;
		case assets::schema_category::ROTATION: return icons::ROTATE;
		case assets::schema_category::SEQUENCE: return icons::VIDEO;
		case assets::schema_category::MOVEMENT: return icons::FLY;
		case assets::schema_category::CONSTRAINTS: return icons::LOCK;
		case assets::schema_category::CONTROL_POINTS: return icons::MAP_PIN;
		case assets::schema_category::REMAP: return icons::SWITCH;
		case assets::schema_category::CHILDREN: return icons::BRANCH;
		case assets::schema_category::RENDER: return icons::VIEW;
		default: return icons::PUZZLE;

	}

}

bool particles::editor_simulated ( const wchar_t* name, const wchar_t* section ) {

	if ( !name )
		return false;

	if ( base::same_text ( section, L"renderer" ) )
		return base::same_text ( name, L"C_OP_RenderSprites" ) || base::same_text ( name, L"C_OP_RenderTrails" ) || base::same_text ( name, L"C_OP_RenderRopes" );

	return assets::particle_class_kind ( name ) != assets::particle_kind::UNKNOWN;

}

const wchar_t* particles::editor_leaf ( const wchar_t* path ) {

	const wchar_t* leaf = path ? path : L"";

	for ( const wchar_t* at = leaf; *at; at++ )
		leaf = *at == L'/' ? at + 1 : leaf;

	return leaf;

}

void particles::editor_system_label ( const wchar_t* path, const wchar_t* root, base::writer& out ) {

	const wchar_t* leaf = editor_leaf ( path );
	size_t root_length = root ? base::text_length ( root ) : 0;

	if ( root_length && base::starts_with ( leaf, static_cast < int32_t > ( base::text_length ( leaf ) ), root ) &&leaf [ root_length ] == L'_' && leaf [ root_length + 1 ] && leaf [ root_length + 1 ] != L'.' )
		leaf += root_length + 1;

	for ( const wchar_t* at = leaf; *at && *at != L'.'; at++ )
		out.add ( *at );

}

void particles::editor::draw_editor_tree ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + editor_pane_gap;
	float right = area.right ( ) - editor_pane_gap;
	uint64_t scroll_id = make_id ( "editor_tree_scroll" );

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.right ( ) - 1.0f, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );
	scroll_region ( scroll_id, area );
	editor_tree_scroll.target = base::max ( editor_tree_scroll.target - take_wheel ( scroll_id ) * 40.0f, 0.0f );
	editor_tree_scroll.offset += ( editor_tree_scroll.target - editor_tree_scroll.offset ) * 0.35f;
	c.push_clip ( area );

	float y = area.y + 8.0f - editor_tree_scroll.offset;

	auto row = [ & ] ( uint64_t id, float indent, const wchar_t* label, bool picked, bool faint, uint32_t glyph ) -> bool {

		math::rect line ( area.x, y, area.w, row_h );
		widget& item = state ( id );
		bool clicked = interact ( id, line, item );

		if ( picked )
			c.fill ( math::rect ( area.x + 4.0f, y + 1.0f, area.w - 8.0f, row_h - 2.0f ), metric::radius, ink ( tone::SELECT ) );
		else if ( item.hover > 0.01f )
			c.fill ( math::rect ( area.x + 4.0f, y + 1.0f, area.w - 8.0f, row_h - 2.0f ), metric::radius, ink ( tone::HOVER ).fade ( item.hover ) );

		float text_x = left + indent;

		if ( glyph ) {

			c.icon ( glyph, math::vec2 ( text_x + 6.0f, line.center ( ).y ), 10.0f, ink ( tone::INK_FAINT ) );
			text_x += 18.0f;

		}

		c.text ( label, render::font::SMALL, math::vec2 ( text_x, line.center ( ).y ), faint ? ink ( tone::INK_FAINT ) : ink ( tone::INK ), render::align::LEFT, right - text_x );
		y += row_h;

		return clicked;

	};

	auto heading = [ & ] ( uint32_t glyph, const wchar_t* title, int32_t count ) {

		c.icon ( glyph, math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 11.0f, ink ( tone::INK_SOFT ) );

		float w = c.text ( title, render::font::SMALL_STRONG, math::vec2 ( left + 20.0f, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );

		if ( count >= 0 )
			c.text ( base::writer ( ).number ( count ).text ( ), render::font::SMALL, math::vec2 ( left + 28.0f + w, y + row_h * 0.5f ), ink ( tone::INK_FAINT ) );

		y += row_h + 2.0f;

	};

	base::list < int32_t > depth;

	depth.resize ( static_cast < size_t > ( editor_effect.systems.count ( ) ) );

	for ( int32_t s = 0; s < editor_effect.systems.count ( ); s++ ) {

		base::list < base::text > children;

		assets::effect_children ( editor_effect.systems [ static_cast < size_t > ( s ) ], children );

		for ( const base::text& line : children ) {

			base::writer path;

			for ( const wchar_t* at = line.get ( ); at && *at && *at != L'|'; at++ )
				path.add ( *at );

			int32_t child = assets::effect_find_system ( editor_effect, path.text ( ) );

			if ( child > s && depth [ static_cast < size_t > ( child ) ] == 0 )
				depth [ static_cast < size_t > ( child ) ] = depth [ static_cast < size_t > ( s ) ] + 1;

		}

	}

	heading ( icons::LAYERS, L"Systems", editor_effect.systems.count ( ) );

	for ( int32_t s = 0; s < editor_effect.systems.count ( ); s++ ) {

		const assets::effect_system& system = editor_effect.systems [ static_cast < size_t > ( s ) ];
		base::writer label;

		if ( s == 0 )
			label.add ( editor_effect.name.get ( ) );
		else
			editor_system_label ( system.path.get ( ), editor_effect.name.get ( ), label );

		if ( row ( make_id ( "editor_system", s ), static_cast < float > ( depth [ static_cast < size_t > ( s ) ] ) * editor_row_indent, label.text ( ), s == editor_system && editor_item == 0, false, system.linked ? icons::LINK : icons::STAR ) ) {

			editor_system = s;
			editor_item = 0;
			editor_inspector_scroll = scroller ( );

		}

	}

	y += 10.0f;

	if ( editor_system < 0 || editor_system >= editor_effect.systems.count ( ) ) {

		c.pop_clip ( );

		return;

	}

	const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;

	for ( int32_t s = 0; s < editor_section_count; s++ ) {

		int32_t list = assets::tree_child ( tree, tree.root, editor_section_keys [ s ] );
		int32_t count = 0;

		for ( int32_t i = 0; list >= 0 && i < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); i++ )
			count += tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( i ) ] ) ].alive ? 1 : 0;

		if ( s == 0 && count == 0 )
			continue;

		heading ( editor_section_icons [ s ], editor_section_titles [ s ], count );

		for ( int32_t i = 0; list >= 0 && i < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); i++ ) {

			int32_t module = tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( i ) ];
			const assets::kv3_item& node = tree.items [ static_cast < size_t > ( module ) ];

			if ( !node.alive )
				continue;

			const wchar_t* name = assets::tree_string ( tree, module, L"_class" );
			const assets::schema_class* owner = assets::schema_find ( editor_schema, name );
			bool known = editor_simulated ( name, assets::schema_section_names [ s ] );
			base::writer friendly;

			if ( owner )
				friendly.add ( owner->friendly.get ( ) );
			else
				assets::schema_friendly ( name, friendly );
			bool disabled = assets::tree_number ( tree, module, L"m_bDisableOperator", 0.0 ) > 0.5;

			if ( row ( make_id ( "editor_module", static_cast < int32_t > ( node.id ) ), 8.0f, friendly.text ( ), node.id == editor_item, !known || disabled, editor_category_icon ( owner ? owner->category : assets::schema_category_of ( name, assets::schema_section_names [ s ] ) ) ) ) {

				editor_item = node.id;
				editor_inspector_scroll = scroller ( );

			}

		}

		y += 8.0f;

	}

	base::list < base::text > children;

	assets::effect_children ( editor_effect.systems [ static_cast < size_t > ( editor_system ) ], children );
	heading ( icons::BRANCH, L"Children", children.count ( ) );

	for ( int32_t k = 0; k < children.count ( ); k++ ) {

		base::writer path;

		for ( const wchar_t* at = children [ static_cast < size_t > ( k ) ].get ( ); at && *at && *at != L'|'; at++ )
			path.add ( *at );

		int32_t child = assets::effect_find_system ( editor_effect, path.text ( ) );

		base::writer label;

		editor_system_label ( path.text ( ), editor_effect.name.get ( ), label );

		if ( row ( make_id ( "editor_child_row", k ), 8.0f, label.text ( ), false, child < 0, icons::LINK ) && child >= 0 ) {

			editor_system = child;
			editor_item = 0;

		}

	}

	y += 10.0f;
	c.pop_clip ( );

	float content = y + editor_tree_scroll.offset - area.y;

	editor_tree_scroll.target = base::min ( editor_tree_scroll.target, base::max ( content - area.h, 0.0f ) );

}