#include "ui/plugins/manager/manager.h"
#include "ui/plugins/registry/registry.h"
#include "ui/core/commands/commands.h"
#include "ui/views/wire/wire.h"
#include "ui/style/icons/icons.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

void ui::app::draw_plugins ( math::rect area ) {

	render::canvas& c = canvas;
	math::rect header ( area.x, area.y, area.w, metric::header );
	int32_t loaded = 0;

	for ( const plugin_slot& item : plugins )
		loaded += item.loaded ? 1 : 0;

	c.fill ( area, 0.0f, ink ( tone::BASE ) );
	c.fill ( header, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( header.x, header.bottom ( ) - 1.0f, header.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.icon ( icons::PUZZLE, math::vec2 ( area.x + 19.0f, header.center ( ).y ), 12.0f, ink ( tone::INK_SOFT ) );

	float title_w = c.text ( L"Plugins", render::font::SMALL_STRONG, math::vec2 ( area.x + 32.0f, header.center ( ).y ), ink ( tone::INK_SOFT ) );

	c.text ( base::writer ( ).number ( loaded ).add ( L" of " ).number ( plugins.count ( ) ).add ( L" loaded" ).text ( ), render::font::SMALL, math::vec2 ( area.x + 46.0f + title_w, header.center ( ).y ), ink ( tone::INK_FAINT ) );

	if ( !file.loaded ( ) && plugins_alone && icon_button ( make_id ( "plugins_close" ), math::vec2 ( header.right ( ) - 18.0f, header.center ( ).y ), 22.0f, icons::CANCEL, 9.0f, L"Close Plugins" ) )
		plugins_alone = false;

	math::rect body ( area.x, header.bottom ( ), area.w, area.bottom ( ) - header.bottom ( ) );
	uint64_t scroll_id = make_id ( "plugins_scroll" );

	scroll_region ( scroll_id, body );
	plugins_scroll.target = base::max ( plugins_scroll.target - take_wheel ( scroll_id ) * 40.0f, 0.0f );
	plugins_scroll.offset += ( plugins_scroll.target - plugins_scroll.offset ) * 0.35f;
	c.push_clip ( body );

	float column = base::min ( plugins_column, body.w - 48.0f );
	float left = body.x + base::max ( ( body.w - column ) * 0.5f, 24.0f );
	float right = left + column;
	float y = body.y + 20.0f - plugins_scroll.offset;

	c.paragraph ( L"Plugins add tools that are not part of reverse engineering. Load one to add its tab, its commands in the Plugins menu and its start-screen button. Plumb remembers which plugins are loaded.", render::font::SMALL, math::vec2 ( left, y ), column, ink ( tone::INK_SOFT ) );
	y += 44.0f;

	for ( int32_t i = 0; i < plugins.count ( ); i++ ) {

		plugin_slot& item = plugins [ static_cast < size_t > ( i ) ];
		float top = y;

		c.fill ( math::rect ( left, y, column, 1.0f ), 0.0f, ink ( tone::LINE ) );
		y += 14.0f;

		math::rect badge ( left, y, 34.0f, 34.0f );

		c.outline ( badge, metric::radius, item.loaded ? ink ( tone::ACCENT ).fade ( 0.12f ) : ink ( tone::RAISED ), 1.0f, item.loaded ? ink ( tone::ACCENT ).fade ( 0.5f ) : ink ( tone::LINE ) );
		c.icon ( item.glyph ? item.glyph : icons::PUZZLE, badge.center ( ), 15.0f, item.loaded ? ink ( tone::ACCENT ) : ink ( tone::INK_SOFT ) );

		float text_x = left + 48.0f;
		float button_x = right - plugins_button_width;
		float name_w = c.text ( item.name.get ( ), render::font::UI_STRONG, math::vec2 ( text_x, y + 9.0f ), ink ( tone::INK ), render::align::LEFT, button_x - text_x - 12.0f );
		base::writer detail;

		const wchar_t* leaf = item.file.get ( );

		for ( const wchar_t* at = leaf; *at; at++ )
			leaf = *at == L'\\' || *at == L'/' ? at + 1 : leaf;

		detail.add ( L"version " ).add ( item.version.get ( ) ).add ( L", id " ).add ( item.id.get ( ) ).add ( L", " ).add ( item.built_in ? L"built in" : leaf );

		if ( item.failed )
			detail.add ( L", could not start" );

		c.text ( detail.text ( ), render::font::SMALL, math::vec2 ( text_x + name_w + 10.0f, y + 9.0f ), item.failed ? ink ( tone::DANGER ) : ink ( tone::INK_FAINT ), render::align::LEFT, button_x - text_x - name_w - 22.0f );

		math::rect action ( button_x, y, plugins_button_width, 28.0f );

		if ( button ( make_id ( "plugin_toggle", i ), action, item.loaded ? L"Unload" : L"Load", item.loaded ? icons::CANCEL : icons::ADD, !item.loaded ) ) {

			if ( item.loaded )
				plugin_unload ( i );
			else
				plugin_load ( i );

		}

		y += 24.0f;
		y += c.paragraph ( item.summary.get ( ), render::font::SMALL, math::vec2 ( text_x, y ), button_x - text_x - 16.0f, ink ( tone::INK_SOFT ) ) + 8.0f;

		if ( item.loaded ) {

			float chip_x = text_x;

			for ( int32_t k = 0; k < item.tool->command_count ( ); k++ ) {

				const plugin::command_info* info = item.tool->command ( k );

				if ( !info )
					continue;

				wchar_t label [ 200 ];
				base::writer text;

				short_label ( info->label, label, 200 );
				text.add ( label );

				if ( info->keys && *info->keys )
					text.add ( L"  " ).add ( info->keys );

				float w = wire_chip_width ( c, text.text ( ) ) + 18.0f;

				if ( chip_x + w > right ) {

					chip_x = text_x;
					y += metric::field;

				}

				math::rect chip ( chip_x, y, w, metric::field - 4.0f );

				if ( gauge_chip ( make_id ( "plugin_command", i * 32 + k ), chip, text.text ( ), false, true ) )
					item.tool->run ( k );

				c.icon ( info->glyph, math::vec2 ( chip.x + 9.0f, chip.center ( ).y ), 9.0f, ink ( tone::INK_SOFT ) );
				chip_x += w + 6.0f;

			}

			y += metric::field + 4.0f;

		}

		y = base::max ( y, top + 70.0f ) + 6.0f;

	}

	if ( plugins.empty ( ) ) {

		c.fill ( math::rect ( left, y, column, 1.0f ), 0.0f, ink ( tone::LINE ) );
		y += 14.0f;
		y += c.paragraph ( L"No plugins were found. Plugins are DLLs in the plugins folder next to Plumb.exe.", render::font::UI, math::vec2 ( left, y ), column, ink ( tone::INK_FAINT ) ) + 14.0f;

	}

	c.fill ( math::rect ( left, y, column, 1.0f ), 0.0f, ink ( tone::LINE ) );
	y += 16.0f;
	c.text ( L"Writing a plugin", render::font::UI_STRONG, math::vec2 ( left, y + 8.0f ), ink ( tone::INK_SOFT ) );
	y += 24.0f;

	base::writer api;

	api.add ( L"A plugin implements plugin::tool from plugins/api/api.h (API version " ).number ( plugin::api_version ).add ( L") and talks to Plumb only through plugin::host: drawing, widgets, input, the 3D scene, file requests, logging and services other plugins publish. plugins/kit gives a base class with the usual helpers. Build it as a DLL that exports plumb_plugin and put it in the plugins folder." );
	y += c.paragraph ( api.text ( ), render::font::SMALL, math::vec2 ( left, y ), column, ink ( tone::INK_FAINT ) ) + 20.0f;

	c.pop_clip ( );

	float content = y + plugins_scroll.offset - body.y;

	plugins_scroll.target = base::min ( plugins_scroll.target, base::max ( content - body.h, 0.0f ) );

}