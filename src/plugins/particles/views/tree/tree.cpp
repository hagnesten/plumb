#include "plugins/particles/views/tree/tree.h"
#include "plugins/particles/views/editor/editor.h"
#include "plugins/particles/tools/edits/edits.h"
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
		return assets::particle_renderer_known ( name );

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

int32_t particles::editor::editor_system_owner ( int32_t system ) const {

	if ( system <= 0 || system >= editor_effect.systems.count ( ) )
		return -1;

	const wchar_t* path = editor_effect.systems [ static_cast < size_t > ( system ) ].path.get ( );

	for ( int32_t s = 0; s < system; s++ ) {

		base::list < base::text > children;

		assets::effect_children ( editor_effect.systems [ static_cast < size_t > ( s ) ], children );

		for ( const base::text& line : children ) {

			base::writer child;

			for ( const wchar_t* at = line.get ( ); at && *at && *at != L'|'; at++ )
				child.add ( *at );

			if ( path && base::same_text ( child.text ( ), path ) )
				return s;

		}

	}

	return -1;

}

void particles::editor::editor_system_title ( int32_t system, int32_t owner, base::writer& out ) const {

	if ( system < 0 || system >= editor_effect.systems.count ( ) )
		return;

	if ( system == 0 ) {

		out.add ( editor_effect.name.get ( ) );
		return;

	}

	const wchar_t* path = editor_effect.systems [ static_cast < size_t > ( system ) ].path.get ( );
	base::writer owner_name;
	base::writer whole;
	base::writer trimmed;

	if ( owner > 0 && owner < editor_effect.systems.count ( ) )
		editor_system_label ( editor_effect.systems [ static_cast < size_t > ( owner ) ].path.get ( ), L"", owner_name );

	editor_system_label ( path, L"", whole );

	if ( owner_name.size ( ) )
		editor_system_label ( path, owner_name.text ( ), trimmed );

	if ( !trimmed.size ( ) || base::same_text ( trimmed.text ( ), whole.text ( ) ) ) {

		trimmed = base::writer ( );
		editor_system_label ( path, editor_effect.name.get ( ), trimmed );

	}

	out.add ( trimmed.text ( ) );

}

void particles::editor::draw_editor_tree ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + editor_pane_gap;
	float right = area.right ( ) - editor_pane_gap;
	uint64_t scroll_id = make_id ( "editor_tree_scroll" );
	bool editable = editor_editable ( );

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.right ( ) - 1.0f, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );
	scroll_region ( scroll_id, area );
	editor_tree_scroll.target = base::max ( editor_tree_scroll.target - take_wheel ( scroll_id ) * 40.0f, 0.0f );
	editor_tree_scroll.offset += ( editor_tree_scroll.target - editor_tree_scroll.offset ) * 0.35f;
	c.push_clip ( area );

	float y = area.y + 8.0f - editor_tree_scroll.offset;
	float row_y = y;
	float side_x = right;
	bool row_hot = false;

	auto row = [ & ] ( uint64_t id, float indent, const wchar_t* label, bool picked, bool faint, uint32_t glyph, float reserve ) -> bool {

		math::rect line ( area.x, y, area.w, row_h );
		widget& item = state ( id );
		bool clicked = interact ( id, line, item );

		row_y = y;
		side_x = right - 8.0f;
		row_hot = over ( line );

		if ( picked )
			c.fill ( math::rect ( area.x + 4.0f, y + 1.0f, area.w - 8.0f, row_h - 2.0f ), metric::radius, ink ( tone::SELECT ) );
		else if ( item.hover > 0.01f )
			c.fill ( math::rect ( area.x + 4.0f, y + 1.0f, area.w - 8.0f, row_h - 2.0f ), metric::radius, ink ( tone::HOVER ).fade ( item.hover ) );

		float text_x = left + indent;

		if ( glyph ) {

			c.icon ( glyph, math::vec2 ( text_x + 6.0f, line.center ( ).y ), 10.0f, ink ( tone::INK_FAINT ) );
			text_x += 18.0f;

		}

		c.text ( label, render::font::SMALL, math::vec2 ( text_x, line.center ( ).y ), faint ? ink ( tone::INK_FAINT ) : ink ( tone::INK ), render::align::LEFT, right - text_x - reserve );
		y += row_h;

		return clicked;

	};

	auto side = [ & ] ( uint64_t id, uint32_t glyph, const wchar_t* tip_text, bool lit, bool show ) -> bool {

		math::vec2 at ( side_x, row_y + row_h * 0.5f );
		bool hit = false;

		if ( show || lit ) {

			if ( lit )
				c.fill ( math::rect ( at.x - 9.0f, at.y - 9.0f, 18.0f, 18.0f ), metric::radius, ink ( tone::ACCENT ).fade ( 0.18f ) );

			hit = icon_button ( id, at, 18.0f, glyph, 9.0f, tip_text );
			side_x -= 20.0f;

		}

		return hit;

	};

	auto room = [ & ] ( int32_t buttons, int32_t lit, bool warned, int32_t count, float extra ) {

		bool hot = over ( math::rect ( area.x, y, area.w, row_h ) );
		float used = 8.0f + static_cast < float > ( hot ? buttons : lit ) * 20.0f + ( warned ? 20.0f : 0.0f ) + extra;

		if ( count > 0 )
			used += c.measure ( base::writer ( ).number ( count ).text ( ), render::font::SMALL ) + 6.0f;

		return used;

	};

	auto warn = [ & ] ( uint64_t id, const base::writer& text ) {

		if ( !text.size ( ) )
			return;

		math::rect spot ( side_x - 9.0f, row_y + 1.0f, 18.0f, row_h - 2.0f );

		c.icon ( icons::WARNING, spot.center ( ), 9.0f, ink ( tone::WARNING ) );

		if ( over ( spot ) )
			tip ( id, text.text ( ), spot );

		side_x -= 20.0f;

	};

	auto count_text = [ & ] ( int32_t value ) {

		if ( value <= 0 )
			return;

		base::writer text;

		text.number ( value );
		side_x -= c.text ( text.text ( ), render::font::SMALL, math::vec2 ( side_x + 8.0f, row_y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::RIGHT ) + 6.0f;

	};

	auto heading = [ & ] ( uint32_t glyph, const wchar_t* title, int32_t count ) {

		row_y = y;
		side_x = right - 8.0f;
		c.icon ( glyph, math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 11.0f, ink ( tone::INK_SOFT ) );

		float w = c.text ( title, render::font::SMALL_STRONG, math::vec2 ( left + 20.0f, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );

		if ( count >= 0 )
			c.text ( base::writer ( ).number ( count ).text ( ), render::font::SMALL, math::vec2 ( left + 28.0f + w, y + row_h * 0.5f ), ink ( tone::INK_FAINT ) );

		y += row_h + 2.0f;

	};

	base::list < int32_t > depth;
	base::list < int32_t > owners;

	depth.resize ( static_cast < size_t > ( editor_effect.systems.count ( ) ) );
	owners.resize ( static_cast < size_t > ( editor_effect.systems.count ( ) ) );

	for ( int32_t& owner_index : owners )
		owner_index = -1;

	for ( int32_t s = 0; s < editor_effect.systems.count ( ); s++ ) {

		base::list < base::text > children;

		assets::effect_children ( editor_effect.systems [ static_cast < size_t > ( s ) ], children );

		for ( const base::text& line : children ) {

			base::writer path;

			for ( const wchar_t* at = line.get ( ); at && *at && *at != L'|'; at++ )
				path.add ( *at );

			int32_t child = assets::effect_find_system ( editor_effect, path.text ( ) );

			if ( child > s && depth [ static_cast < size_t > ( child ) ] == 0 ) {

				depth [ static_cast < size_t > ( child ) ] = depth [ static_cast < size_t > ( s ) ] + 1;
				owners [ static_cast < size_t > ( child ) ] = s;

			}

		}

	}

	editor_muted.resize ( static_cast < size_t > ( editor_effect.systems.count ( ) ) );
	heading ( icons::LAYERS, L"Systems", editor_effect.systems.count ( ) );

	for ( int32_t s = 0; s < editor_effect.systems.count ( ); s++ ) {

		const assets::effect_system& system = editor_effect.systems [ static_cast < size_t > ( s ) ];
		base::writer label;
		base::writer problem;
		bool muted = editor_muted [ static_cast < size_t > ( s ) ] != 0;
		bool hidden = editor_solo >= 0 ? editor_solo != s : muted;

		editor_system_title ( s, owners [ static_cast < size_t > ( s ) ], label );

		editor_system_warning ( s, problem );

		int32_t system_live = editor_system_particles ( s );
		float system_room = room ( 2, ( muted ? 1 : 0 ) + ( editor_solo == s ? 1 : 0 ), problem.size ( ) > 0, system_live, 0.0f );

		if ( row ( make_id ( "editor_system", s ), static_cast < float > ( depth [ static_cast < size_t > ( s ) ] ) * editor_row_indent, label.text ( ), s == editor_system && editor_item == 0, hidden, system.linked ? icons::LINK : icons::STAR, system_room ) ) {

			editor_system = s;
			editor_item = 0;
			editor_inspector_scroll = scroller ( );

		}

		if ( side ( make_id ( "editor_mute", s ), icons::VIEW, muted ? L"Show this system in the preview" : L"Hide this system in the preview", muted, row_hot ) ) {

			editor_muted [ static_cast < size_t > ( s ) ] = muted ? 0 : 1;
			redraw ( 2 );

		}

		if ( side ( make_id ( "editor_solo", s ), icons::PIN, editor_solo == s ? L"Show every system again" : L"Show only this system in the preview", editor_solo == s, row_hot ) ) {

			editor_solo = editor_solo == s ? -1 : s;
			redraw ( 2 );

		}

		warn ( make_id ( "editor_system_warning", s ), problem );
		count_text ( system_live );

	}

	y += 10.0f;

	if ( editor_system < 0 || editor_system >= editor_effect.systems.count ( ) ) {

		c.pop_clip ( );

		return;

	}

	assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
	int32_t live = editor_system_particles ( editor_system );
	bool dropped = false;

	if ( row ( make_id ( "editor_settings_row" ), 8.0f, L"System settings", editor_item == 0, false, icons::SETTINGS, 0.0f ) ) {

		editor_item = 0;
		editor_inspector_scroll = scroller ( );

	}

	y += 8.0f;

	for ( int32_t s = 0; s < editor_section_count; s++ ) {

		int32_t list = assets::tree_child ( tree, tree.root, editor_section_keys [ s ] );
		int32_t count = list >= 0 ? tree.items [ static_cast < size_t > ( list ) ].children.count ( ) : 0;

		if ( s == 0 && count == 0 )
			continue;

		heading ( editor_section_icons [ s ], editor_section_titles [ s ], count );

		bool dragging_here = false;

		if ( editor_drag_module ) {

			int32_t dragged = assets::tree_find_id ( tree, editor_drag_module );

			dragging_here = dragged >= 0 && tree.items [ static_cast < size_t > ( dragged ) ].parent == list;

		}

		float list_top = y;

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t module = tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( i ) ];
			const assets::kv3_item& node = tree.items [ static_cast < size_t > ( module ) ];
			const wchar_t* name = assets::tree_string ( tree, module, L"_class" );
			const assets::schema_class* owner = assets::schema_find ( editor_schema, name );
			bool known = editor_simulated ( name, assets::schema_section_names [ s ] );
			bool disabled = assets::tree_number ( tree, module, L"m_bDisableOperator", 0.0 ) > 0.5;
			uint64_t id = make_id ( "editor_module", static_cast < int32_t > ( node.id ) );
			base::writer friendly;
			base::writer problem;

			if ( owner )
				friendly.add ( owner->friendly.get ( ) );
			else
				assets::schema_friendly ( name, friendly );

			bool module_muted = editor_module_is_muted ( node.id );
			bool module_solo = editor_module_solo == node.id;

			editor_module_warning ( tree, module, s, problem );

			bool counted = s == editor_section_count - 1 && !disabled;
			float module_room = room ( editable ? 3 : 2, ( editable && disabled ? 1 : 0 ) + ( module_muted ? 1 : 0 ) + ( module_solo ? 1 : 0 ), problem.size ( ) > 0, counted ? live : 0, 0.0f );

			if ( row ( id, 8.0f, friendly.text ( ), node.id == editor_item, !known || disabled || module_muted, editor_category_icon ( owner ? owner->category : assets::schema_category_of ( name, assets::schema_section_names [ s ] ) ), module_room ) ) {

				editor_item = node.id;
				editor_inspector_scroll = scroller ( );

			}

			if ( editable && side ( make_id ( "editor_enable", static_cast < int32_t > ( node.id ) ), disabled ? icons::CANCEL : icons::CHECK, disabled ? L"Enable this module (saved in the file)" : L"Disable this module (saved in the file)", disabled, row_hot ) )
				editor_toggle_module ( node.id );

			if ( side ( make_id ( "editor_module_mute", static_cast < int32_t > ( node.id ) ), icons::VIEW, module_muted ? L"Run this module in the preview again" : L"Mute this module in the preview only; the file is not changed", module_muted, row_hot ) ) {

				editor_module_mute ( node.id );
				redraw ( 2 );

			}

			if ( side ( make_id ( "editor_module_solo", static_cast < int32_t > ( node.id ) ), icons::PIN, module_solo ? L"Run every module of this section again" : L"Solo: run only this module of its section in the preview", module_solo, row_hot ) ) {

				editor_module_solo = module_solo ? 0 : node.id;
				redraw ( 2 );

			}

			warn ( make_id ( "editor_module_warning", static_cast < int32_t > ( node.id ) ), problem );

			if ( counted )
				count_text ( live );

			if ( editable && active_id ( ) == id && mouse_down ) {

				if ( press_event ) {

					editor_press_module = node.id;
					editor_drag_press = mouse;

				} else if ( editor_press_module == node.id && !editor_drag_module && math::abs ( mouse.y - editor_drag_press.y ) > editor_drag_start_distance )
					editor_drag_module = node.id;

			}

			if ( dragging_here && mouse.y >= row_y && mouse.y < row_y + row_h ) {

				editor_drop_list = list;
				editor_drop_at = mouse.y > row_y + row_h * 0.5f ? i + 1 : i;
				editor_drop_y = mouse.y > row_y + row_h * 0.5f ? row_y + row_h : row_y;
				dropped = true;

			}

		}

		if ( dragging_here && !dropped ) {

			editor_drop_list = list;
			editor_drop_at = mouse.y < list_top ? 0 : count;
			editor_drop_y = mouse.y < list_top ? list_top : y;
			dropped = true;

		}

		y += 8.0f;

	}

	int32_t children = assets::tree_child ( tree, tree.root, L"m_Children" );
	int32_t child_count = children >= 0 ? tree.items [ static_cast < size_t > ( children ) ].children.count ( ) : 0;

	heading ( icons::BRANCH, L"Children", child_count );

	if ( editable && icon_button ( make_id ( "editor_child_new" ), math::vec2 ( right - 8.0f, row_y + row_h * 0.5f ), 18.0f, icons::ADD, 9.0f, L"New child system" ) )
		editor_new_child ( );

	for ( int32_t k = 0; k < child_count; k++ ) {

		int32_t entry = tree.items [ static_cast < size_t > ( children ) ].children [ static_cast < size_t > ( k ) ];
		const assets::kv3_item& node = tree.items [ static_cast < size_t > ( entry ) ];
		const wchar_t* path = assets::tree_string ( tree, entry, L"m_ChildRef" );
		int32_t child = assets::effect_find_system ( editor_effect, path );
		bool disabled = assets::tree_number ( tree, entry, L"m_bDisableChild", 0.0 ) > 0.5;
		bool end_cap = assets::tree_number ( tree, entry, L"m_bEndCap", 0.0 ) > 0.5;
		double delay = assets::tree_number ( tree, entry, L"m_flDelay", 0.0 );
		base::writer label;
		base::writer problem;

		editor_system_label ( path, editor_effect.name.get ( ), label );
		editor_module_warning ( tree, entry, editor_children_section, problem );

		base::writer delay_text;

		if ( delay > 0.0 )
			delay_text.add ( L"+" ).fixed ( delay, 2 ).add ( L" s" );

		float child_extra = ( end_cap ? c.measure ( L"end cap", render::font::SMALL ) + 6.0f : 0.0f ) + ( delay > 0.0 ? c.measure ( delay_text.text ( ), render::font::SMALL ) + 6.0f : 0.0f );
		float child_room = room ( ( child >= 0 ? 1 : 0 ) + ( editable ? 1 : 0 ), editable && disabled ? 1 : 0, problem.size ( ) > 0, 0, child_extra );

		if ( row ( make_id ( "editor_child_row", static_cast < int32_t > ( node.id ) ), 8.0f, label.text ( ), node.id == editor_item, child < 0 || disabled, child >= 0 && editor_effect.systems [ static_cast < size_t > ( child ) ].linked ? icons::LINK : icons::STAR, child_room ) ) {

			editor_item = node.id;
			editor_inspector_scroll = scroller ( );

		}

		if ( child >= 0 && side ( make_id ( "editor_child_go", static_cast < int32_t > ( node.id ) ), icons::FORWARD, L"Open this child system", false, row_hot ) ) {

			editor_system = child;
			editor_item = 0;
			editor_inspector_scroll = scroller ( );

		}

		if ( editable && side ( make_id ( "editor_child_enable", static_cast < int32_t > ( node.id ) ), disabled ? icons::CANCEL : icons::CHECK, disabled ? L"Enable this child" : L"Disable this child", disabled, row_hot ) )
			editor_toggle_module ( node.id );

		warn ( make_id ( "editor_child_warning", static_cast < int32_t > ( node.id ) ), problem );

		if ( end_cap ) {

			side_x -= c.text ( L"end cap", render::font::SMALL, math::vec2 ( side_x + 8.0f, row_y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::RIGHT ) + 6.0f;

		}

		if ( delay > 0.0 )
			c.text ( delay_text.text ( ), render::font::SMALL, math::vec2 ( side_x + 8.0f, row_y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::RIGHT );

	}

	if ( editor_drag_module && dropped )
		c.fill ( math::rect ( left, editor_drop_y - 1.0f, right - left, 2.0f ), 1.0f, ink ( tone::ACCENT ) );

	if ( editor_drag_module && !mouse_down ) {

		if ( dropped )
			editor_place_module ( editor_drag_module, editor_drop_list, editor_drop_at );

		editor_drag_module = 0;
		editor_press_module = 0;

	} else if ( !mouse_down )
		editor_press_module = 0;

	y += 10.0f;
	c.pop_clip ( );

	float content = y + editor_tree_scroll.offset - area.y;

	editor_tree_scroll.target = base::min ( editor_tree_scroll.target, base::max ( content - area.h, 0.0f ) );

}