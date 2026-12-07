#include "plugins/particles/views/start/start.h"
#include "plugins/particles/views/import/import.h"
#include "plugins/particles/tools/templates/templates.h"
#include "ui/style/icons/icons.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

const wchar_t* const particles::template_files [ template_count ] = { L"untitled", L"smoke", L"sparks", L"tracer", L"trail", L"rope", L"explosion", L"dust_burst", L"embers", L"muzzle_flash", L"water_splash", L"magic_ring", L"rain" };

void particles::editor::editor_new_template ( int32_t kind, const wchar_t* name ) {

	kind = base::clamp ( kind, 0, template_count - 1 );
	build_template ( static_cast < effect_template > ( kind ), name ? name : template_files [ kind ], editor_effect );
	editor_disk_root = base::text ( );
	editor_open = true;
	editor_system = 0;
	editor_item = 0;
	editor_muted.clear ( );
	editor_solo = -1;
	editor_stop_time = -1.0f;
	editor_ab.clear ( );
	editor_ab_showing = false;

	for ( int32_t cp = 0; cp < assets::particle_control_limit; cp++ ) {

		editor_control_motion [ cp ] = 0;

		for ( int32_t i = 0; i < 3; i++ )
			editor_control_base [ cp ] [ i ] = 0.0f;

	}

	editor_control_motion [ 0 ] = template_motions [ kind ];
	editor_control_pick = 0;
	editor_scene = assets::particle_scene ( );
	assets::effect_commit ( editor_effect, base::writer ( ).add ( L"New " ).add ( template_names [ kind ] ).text ( ), 0 );
	editor_rebuild ( true );
	editor_control_tick ( );
	editor_frame_camera ( );
	editor_start_open = false;

	if ( kind == static_cast < int32_t > ( effect_template::TRACER ) || kind == static_cast < int32_t > ( effect_template::TRAIL ) || kind == static_cast < int32_t > ( effect_template::ROPE ) )
		editor_camera.distance = base::max ( editor_camera.distance, 260.0f );

}

void particles::editor::editor_template_previews ( ) {

	if ( editor_template_thumbs.count ( ) == template_count )
		return;

	editor_template_thumbs.clear ( );
	editor_template_thumbs.reserve ( template_count );

	for ( int32_t kind = 0; kind < template_count; kind++ ) {

		assets::particle_effect effect;
		import_thumb& thumb = editor_template_thumbs.emplace ( );

		build_template ( static_cast < effect_template > ( kind ), template_files [ kind ], effect );
		assets::effect_scene ( effect, thumb.scene, true );
		thumb.scene.control_motion [ 0 ] = template_motions [ kind ];
		assets::reset_particle_scene ( thumb.scene );
		thumb.entry = -1 - kind;
		thumb.ok = true;

	}

}

void particles::editor::draw_editor_start ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + 20.0f;
	float right = area.right ( ) - 20.0f;
	uint64_t scroll_id = make_id ( "editor_start_scroll" );

	editor_template_previews ( );
	c.fill ( area, 0.0f, ink ( tone::BASE ) );
	scroll_region ( scroll_id, area );
	editor_start_scroll.target = base::max ( editor_start_scroll.target - take_wheel ( scroll_id ) * 50.0f, 0.0f );
	editor_start_scroll.offset += ( editor_start_scroll.target - editor_start_scroll.offset ) * 0.35f;
	c.push_clip ( area );

	float y = area.y + 16.0f - editor_start_scroll.offset;
	float top = y;
	c.text ( L"New effect", render::font::UI_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK ) );

	if ( icon_button ( make_id ( "editor_start_close" ), math::vec2 ( right - 10.0f, y + row_h * 0.5f ), 22.0f, icons::CANCEL, 9.0f, L"Back to the current effect" ) )
		editor_start_open = false;

	y += row_h + 2.0f;
	c.text ( L"Start from a template. Each one is a normal effect you can edit, save and export.", render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left - 30.0f );
	y += row_h + 12.0f;

	int32_t columns = base::max ( static_cast < int32_t > ( ( right - left + editor_start_gap ) / ( editor_start_tile + editor_start_gap ) ), 2 );
	float tile_w = ( right - left - editor_start_gap * static_cast < float > ( columns - 1 ) ) / static_cast < float > ( columns );
	float tile_h = tile_w * 0.62f;
	base::writer recover_root;
	bool recover = editor_autosave_root ( recover_root );
	int32_t total = template_count + ( recover ? 1 : 0 );

	for ( int32_t k = 0; k < total; k++ ) {

		int32_t column = k % columns;
		int32_t row = k / columns;
		math::rect tile ( left + static_cast < float > ( column ) * ( tile_w + editor_start_gap ), y + static_cast < float > ( row ) * ( tile_h + row_h * 3.0f + editor_start_gap ), tile_w, tile_h );
		math::rect whole ( tile.x, tile.y, tile.w, tile.h + row_h * 3.0f );
		uint64_t id = make_id ( "editor_start_tile", k );
		widget& tile_state = state ( id );
		bool recovering = k == template_count;

		if ( interact ( id, whole, tile_state ) && over ( area ) ) {

			c.pop_clip ( );

			if ( recovering )
				editor_start_open = !editor_recover ( );
			else
				editor_new_template ( k );

			return;

		}

		if ( recovering ) {

			c.fill ( tile, metric::radius, ink ( tone::SUNKEN ) );
			c.icon ( icons::HISTORY, tile.center ( ), 22.0f, ink ( tone::INK_SOFT ) );

		} else {

			import_thumb& thumb = editor_template_thumbs [ static_cast < size_t > ( k ) ];

			thumb_step ( thumb, clock );
			draw_editor_thumb_scene ( tile, thumb );

		}

		c.outline ( tile, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), tile_state.hover > 0.01f ? 2.0f : 1.0f, tile_state.hover > 0.01f ? ink ( tone::ACCENT ) : ink ( tone::LINE ) );
		c.text ( recovering ? L"Recover autosave" : template_names [ k ], render::font::SMALL_STRONG, math::vec2 ( tile.x + 2.0f, tile.bottom ( ) + row_h * 0.55f ), ink ( tone::INK ), render::align::LEFT, tile.w - 4.0f );
		if ( recovering )
			c.text ( recover_root.text ( ), render::font::SMALL, math::vec2 ( tile.x + 2.0f, tile.bottom ( ) + row_h * 1.45f ), ink ( tone::INK_FAINT ), render::align::LEFT, tile.w - 4.0f );
		else
			c.paragraph ( template_notes [ k ], render::font::SMALL, math::vec2 ( tile.x + 2.0f, tile.bottom ( ) + row_h * 1.05f ), tile.w - 4.0f, ink ( tone::INK_FAINT ) );

		if ( tile_state.hover > 0.5f )
			tip ( id, recovering ? L"Open the effect the editor autosaved last" : template_notes [ k ], whole );

	}

	int32_t rows = ( total + columns - 1 ) / columns;
	float content = y - top + 16.0f + static_cast < float > ( rows ) * ( tile_h + row_h * 3.0f + editor_start_gap );

	c.pop_clip ( );
	editor_start_scroll.target = base::min ( editor_start_scroll.target, base::max ( content + 30.0f - area.h, 0.0f ) );
	redraw ( 2 );

}