#include "plugins/particles/views/actions/actions.h"
#include "plugins/particles/tools/edits/edits.h"
#include "base/writer/writer.h"

void particles::editor::draw_editor_actions ( float left, float right, float& y ) {

	plugin::painter& c = paint ( );
	bool editable = editor_editable ( );
	float cy = y + 4.0f + editor_action_size * 0.5f;
	float x = left + editor_action_size * 0.5f;
	int32_t item = editor_selected ( );

	if ( item < 0 )
		return;

	const assets::kv3_tree& tree = editor_effect.systems [ static_cast < size_t > ( editor_system ) ].tree;
	int32_t list = tree.items [ static_cast < size_t > ( item ) ].parent;
	int32_t at = assets::tree_position ( tree, item );
	int32_t count = list >= 0 ? tree.items [ static_cast < size_t > ( list ) ].children.count ( ) : 0;
	int32_t section = section_of_list ( tree, list );

	if ( section < 0 )
		return;

	auto action = [ & ] ( const char* name, uint32_t glyph, const wchar_t* text, bool usable ) -> bool {

		bool hit = false;

		if ( usable )
			hit = icon_button ( make_id ( name ), math::vec2 ( x, cy ), editor_action_size, glyph, 11.0f, text );
		else
			c.icon ( glyph, math::vec2 ( x, cy ), 11.0f, ink ( tone::INK_FAINT ).fade ( 0.45f ) );

		x += editor_action_size + editor_action_gap;

		return hit;

	};

	if ( action ( "editor_action_up", icons::CHEVRON_UP, L"Move up (Alt+Up)", editable && at > 0 ) )
		editor_move_module ( -1 );

	if ( action ( "editor_action_down", icons::CHEVRON_DOWN, L"Move down (Alt+Down)", editable && at + 1 < count ) )
		editor_move_module ( 1 );

	x += 6.0f;

	if ( action ( "editor_action_duplicate", icons::LAYERS, L"Duplicate (Ctrl+D)", editable ) )
		editor_duplicate_module ( );

	if ( action ( "editor_action_copy", icons::COPY, L"Copy, then paste into any system (Ctrl+C)", true ) )
		editor_copy_module ( );

	if ( action ( "editor_action_paste", icons::IMPORT, L"Paste after this module (Ctrl+V)", editable && editor_clip_ready ) )
		editor_paste_module ( );

	x += 6.0f;

	bool disabled = assets::tree_number ( tree, item, section == editor_children_section ? L"m_bDisableChild" : L"m_bDisableOperator", 0.0 ) > 0.5;

	if ( action ( "editor_action_enable", disabled ? icons::CANCEL : icons::CHECK, disabled ? L"Enable" : L"Disable", editable ) )
		editor_toggle_module ( editor_item );

	if ( action ( "editor_action_delete", icons::REMOVE, L"Delete (Del)", editable ) )
		editor_delete_selected ( );

	if ( disabled )
		c.text ( L"Disabled", render::font::SMALL, math::vec2 ( right, cy ), ink ( tone::WARNING ), render::align::RIGHT );

	y += editor_action_size + 8.0f;

}