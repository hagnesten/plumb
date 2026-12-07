#include "plugins/particles/views/checks/checks.h"
#include "plugins/particles/views/tree/tree.h"
#include "plugins/particles/views/editor/editor.h"
#include "plugins/particles/tools/edits/edits.h"
#include "plugins/particles/tools/templates/templates.h"
#include "ui/style/icons/icons.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

const wchar_t* const particles::preset_names [ preset_count ] = { L"Gravity", L"Drag", L"Fade in and out", L"Grow", L"Warm colours", L"Spin" };

const wchar_t* const particles::preset_notes [ preset_count ] = {
	L"Basic Movement pulling particles down at 400 units per second squared",
	L"Basic Movement with drag that slows particles down",
	L"Fade In Simple and Fade Out Simple over the particle's life",
	L"Interpolate Radius from half size to 1.6 times over life",
	L"Random Color between orange and deep red",
	L"Spin at 90 degrees per second"
};

const wchar_t* const particles::shortcut_keys [ shortcut_count ] = { L"Space", L"R or Home", L", and .", L"F", L"Ctrl+N", L"Ctrl+I", L"Ctrl+L", L"Ctrl+F", L"Ctrl+S", L"Ctrl+Z / Ctrl+Y", L"Ctrl+C / Ctrl+V", L"Ctrl+D", L"Del", L"Alt+Up / Alt+Down", L"W A S D Q E" };

const wchar_t* const particles::shortcut_actions [ shortcut_count ] = { L"Play or pause", L"Restart the preview", L"Step one frame back or forward", L"Frame the effect", L"New effect from a template", L"Game particle browser", L"Module library", L"Search the module library", L"Save into the folder in the save pane", L"Undo and redo", L"Copy and paste the selected module", L"Duplicate the selected module", L"Delete the selected module", L"Move the selected module", L"Fly the camera over the preview" };

bool particles::editor::editor_apply_preset ( int32_t preset ) {

	if ( preset < 0 || preset >= preset_count || editor_read_only ( ) )
		return false;

	assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
	int32_t initializers = tb_list ( tree, L"m_Initializers" );
	int32_t operators = tb_list ( tree, L"m_Operators" );
	int32_t made = -1;

	switch ( preset ) {

		case 0:
			made = tb_module ( tree, operators, L"C_OP_BasicMovement" );
			tb_vector ( tree, made, L"m_Gravity", 0.0, 0.0, -400.0 );
			break;

		case 1:
			made = tb_module ( tree, operators, L"C_OP_BasicMovement" );
			tb_number ( tree, made, L"m_fDrag", 0.08, false );
			break;

		case 2:
			tb_number ( tree, tb_module ( tree, operators, L"C_OP_FadeInSimple" ), L"m_flFadeInTime", 0.15, false );
			made = tb_module ( tree, operators, L"C_OP_FadeOutSimple" );
			tb_number ( tree, made, L"m_flFadeOutTime", 0.4, false );
			break;

		case 3:
			made = tb_module ( tree, operators, L"C_OP_InterpolateRadius" );
			tb_number ( tree, made, L"m_flStartScale", 0.5, false );
			tb_number ( tree, made, L"m_flEndScale", 1.6, false );
			break;

		case 4:
			made = tb_module ( tree, initializers, L"C_INIT_RandomColor" );
			tb_color ( tree, made, L"m_ColorMin", 255, 170, 60 );
			tb_color ( tree, made, L"m_ColorMax", 200, 50, 20 );
			break;

		default:
			made = tb_module ( tree, operators, L"C_OP_Spin" );
			tb_number ( tree, made, L"m_nSpinRateDegrees", 90.0, true );
			break;

	}

	editor_item = tree.items [ static_cast < size_t > ( made ) ].id;
	editor_changed ( base::writer ( ).add ( L"Preset " ).add ( preset_names [ preset ] ).text ( ), 0 );

	return true;

}

void particles::editor::editor_jump_warning ( int32_t system, uint32_t item, const wchar_t* field, const wchar_t* library ) {

	editor_system = system;
	editor_item = item;
	editor_inspector_scroll = scroller ( );
	editor_focus_key.set ( field ? field : L"" );
	editor_focus_at = clock;

	if ( field )
		editor_unset_open = true;

	if ( library ) {

		editor_tree_mode = 1;
		set_field_text ( editor_library_query, library );

	}

}

void particles::editor::editor_ab_toggle ( ) {

	float now = editor_scene.time;

	if ( key_shift ) {

		editor_ab.clear ( );
		editor_ab_showing = false;

	} else if ( editor_ab.empty ( ) )
		editor_ab = editor_effect.systems;
	else
		editor_ab_showing = !editor_ab_showing;

	editor_rebuild ( true );
	editor_seek ( now );

}

void particles::editor::draw_editor_checks ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + editor_pane_gap;
	float right = area.right ( ) - editor_pane_gap;
	uint64_t scroll_id = make_id ( "editor_checks_scroll" );

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( math::rect ( area.x, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );
	scroll_region ( scroll_id, area );
	editor_checks_scroll.target = base::max ( editor_checks_scroll.target - take_wheel ( scroll_id ) * 40.0f, 0.0f );
	editor_checks_scroll.offset += ( editor_checks_scroll.target - editor_checks_scroll.offset ) * 0.35f;

	float y = area.y + 6.0f;

	c.icon ( icons::WARNING, math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 11.0f, ink ( tone::INK_SOFT ) );

	if ( icon_button ( make_id ( "editor_checks_close" ), math::vec2 ( right - 8.0f, y + row_h * 0.5f ), 20.0f, icons::CANCEL, 8.0f, L"Close" ) )
		editor_checks_open = false;

	math::rect body ( area.x, y + row_h + 4.0f, area.w, area.bottom ( ) - y - row_h - 4.0f );
	int32_t found = 0;
	float top = body.y - editor_checks_scroll.offset;

	c.push_clip ( body );
	y = top;

	for ( int32_t s = 0; s < editor_effect.systems.count ( ); s++ ) {

		const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( s ) ].tree;
		base::writer system_note;
		base::writer label;

		editor_system_label ( editor_effect.systems [ static_cast < size_t > ( s ) ].path.get ( ), editor_effect.name.get ( ), label );

		auto row = [ & ] ( const wchar_t* where, const wchar_t* what, uint32_t item, const wchar_t* field, const wchar_t* library ) {

			math::rect line ( area.x + 4.0f, y, area.w - 8.0f, row_h * 2.0f );
			uint64_t id = make_id ( "editor_check_row", found );
			widget& row_state = state ( id );

			if ( interact ( id, line, row_state ) && over ( body ) )
				editor_jump_warning ( s, item, field, library );

			if ( editor_warning_jump == found ) {

				editor_warning_jump = -1;
				editor_jump_warning ( s, item, field, library );

			}

			if ( row_state.hover > 0.01f )
				c.fill ( line, metric::radius, ink ( tone::HOVER ).fade ( row_state.hover ) );

			c.icon ( icons::WARNING, math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 9.0f, ink ( tone::ACCENT ) );
			c.text ( where, render::font::SMALL_STRONG, math::vec2 ( left + 18.0f, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, right - left - 18.0f );
			c.text ( what, render::font::SMALL, math::vec2 ( left + 18.0f, y + row_h * 1.4f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left - 18.0f );

			if ( row_state.hover > 0.5f )
				tip ( id, what, line );

			y += row_h * 2.0f;
			found++;

		};

		if ( editor_system_warning ( s, system_note ) ) {

			int32_t emitters = assets::tree_child ( tree, tree.root, L"m_Emitters" );
			bool no_emitter = emitters < 0 || tree.items [ static_cast < size_t > ( emitters ) ].children.empty ( );

			row ( label.text ( ), system_note.text ( ), 0, nullptr, no_emitter ? L"emitter" : L"render" );

		}

		for ( int32_t section = 0; section <= assets::schema_section_count; section++ ) {

			int32_t list = assets::tree_child ( tree, tree.root, section < assets::schema_section_count ? assets::schema_section_keys [ section ] : L"m_Children" );

			for ( int32_t k = 0; list >= 0 && k < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); k++ ) {

				int32_t item = tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( k ) ];
				base::writer note;

				if ( !editor_module_warning ( tree, item, section < assets::schema_section_count ? section : editor_children_section, note ) )
					continue;

				base::writer where;
				const wchar_t* name = assets::tree_string ( tree, item, L"_class" );

				where.add ( label.text ( ) ).add ( L"  \x203A  " );

				if ( *name )
					assets::schema_friendly ( name, where );
				else
					where.add ( L"Child" );

				bool textureless = section == assets::schema_section_count - 1 && base::same_text ( name, L"C_OP_RenderSprites" ) && assets::tree_child ( tree, item, L"m_vecTexturesInput" ) < 0;

				row ( where.text ( ), note.text ( ), tree.items [ static_cast < size_t > ( item ) ].id, textureless ? L"m_vecTexturesInput" : nullptr, nullptr );

			}

		}

	}

	if ( !found ) {

		c.text ( L"No problems found", render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ) );
		y += row_h;

	}

	y += 10.0f;
	c.icon ( icons::KEY, math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 10.0f, ink ( tone::INK_SOFT ) );
	c.text ( L"Shortcuts", render::font::SMALL_STRONG, math::vec2 ( left + 20.0f, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );
	y += row_h;

	for ( int32_t k = 0; k < shortcut_count; k++ ) {

		c.text ( shortcut_keys [ k ], render::font::MONO, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, ( right - left ) * 0.4f );
		c.text ( shortcut_actions [ k ], render::font::SMALL, math::vec2 ( left + ( right - left ) * 0.42f, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, ( right - left ) * 0.58f );
		y += row_h;

	}

	c.pop_clip ( );
	c.text ( base::writer ( ).add ( L"Checks  " ).number ( found ).text ( ), render::font::SMALL_STRONG, math::vec2 ( left + 20.0f, area.y + 6.0f + row_h * 0.5f ), ink ( tone::INK_SOFT ) );

	float content = y - top + 10.0f;

	editor_checks_scroll.target = base::min ( editor_checks_scroll.target, base::max ( content - body.h, 0.0f ) );

}