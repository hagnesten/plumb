#include "ui/plugins/bridge/bridge.h"
#include "ui/views/wire/wire.h"
#include "platform/process/process.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"

const ui::tone ui::plugin_tones [ static_cast < int32_t > ( plugin::tone::COUNT ) ] = {
	tone::BASE, tone::PANEL, tone::RAISED, tone::SUNKEN, tone::LINE, tone::LINE_STRONG, tone::INK, tone::INK_SOFT, tone::INK_FAINT, tone::ACCENT, tone::ACCENT_SOFT, tone::ACCENT_INK,
	tone::SELECT, tone::SELECT_LINE, tone::HOVER, tone::PRESS, tone::SHADOW, tone::NUMBER, tone::STRING, tone::COMMENT, tone::ADDRESS, tone::NAME, tone::TITLE, tone::DANGER, tone::SUCCESS,
	tone::WARNING, tone::KEYWORD, tone::TYPE, tone::FUNCTION
};

const void* ui::scene_claimant = nullptr;

static_assert ( sizeof ( plugin::widget ) == sizeof ( ui::widget ), "plugin widget layout" );

static_assert ( sizeof ( plugin::field ) == sizeof ( ui::field ), "plugin field layout" );

static_assert ( sizeof ( plugin::scroller ) == sizeof ( ui::scroller ), "plugin scroller layout" );

uint32_t ui::plugin_bridge::version ( ) const {

	return plugin::api_version;

}

plugin::painter& ui::plugin_bridge::paint ( ) {

	return *this;

}

const plugin::input& ui::plugin_bridge::now ( ) const {

	live.mouse = owner.mouse;
	live.press_at = owner.press_at;
	live.mouse_down = owner.mouse_down;
	live.press_event = owner.press_event;
	live.mouse_inside = owner.mouse_inside;
	live.shift = owner.key_shift;
	live.control = owner.key_control;
	live.alt = owner.key_alt;
	live.active_id = owner.active_id;
	live.clock = owner.clock;
	live.dpi = owner.dpi;
	live.held = owner.keys_held;

	return live;

}

render::color ui::plugin_bridge::ink ( plugin::tone value ) const {

	int32_t index = static_cast < int32_t > ( value );

	return owner.ink ( index >= 0 && index < static_cast < int32_t > ( plugin::tone::COUNT ) ? plugin_tones [ index ] : tone::INK );

}

plugin::widget& ui::plugin_bridge::state ( uint64_t id ) {

	return reinterpret_cast < plugin::widget& > ( owner.state ( id ) );

}

bool ui::plugin_bridge::interact ( uint64_t id, math::rect area, plugin::widget& item ) {

	return owner.interact ( id, area, reinterpret_cast < widget& > ( item ) );

}

bool ui::plugin_bridge::over ( math::rect area ) const {

	return owner.over ( area );

}

void ui::plugin_bridge::scroll_region ( uint64_t id, math::rect area ) {

	owner.scroll_region ( id, area );

}

float ui::plugin_bridge::take_wheel ( uint64_t id ) {

	return owner.take_wheel ( id );

}

void ui::plugin_bridge::tip ( uint64_t id, const wchar_t* text, math::rect anchor ) {

	owner.tip ( id, text, anchor );

}

bool ui::plugin_bridge::icon_button ( uint64_t id, math::vec2 center, float size, uint32_t glyph, float glyph_size, const wchar_t* text ) {

	return owner.icon_button ( id, center, size, glyph, glyph_size, text );

}

bool ui::plugin_bridge::button ( uint64_t id, math::rect area, const wchar_t* label, uint32_t glyph, bool primary ) {

	return owner.button ( id, area, label, glyph, primary );

}

bool ui::plugin_bridge::text_field ( uint64_t id, plugin::field& value, math::rect area, const wchar_t* placeholder, uint32_t glyph, render::font role ) {

	return owner.text_field ( id, reinterpret_cast < field& > ( value ), area, placeholder, glyph, role );

}

void ui::plugin_bridge::set_field_text ( plugin::field& value, const wchar_t* text ) {

	owner.set_field_text ( reinterpret_cast < field& > ( value ), text );

}

bool ui::plugin_bridge::focused ( const plugin::field& value ) const {

	return owner.focused_field == reinterpret_cast < const field* > ( &value );

}

void ui::plugin_bridge::focus ( uint64_t id, plugin::field& value, bool select ) {

	owner.focus_field ( id, reinterpret_cast < field& > ( value ), select );

}

bool ui::plugin_bridge::editing ( ) const {

	return owner.focused_field != nullptr;

}

bool ui::plugin_bridge::chip ( uint64_t id, math::rect area, const wchar_t* label, bool picked, bool enabled ) {

	return owner.gauge_chip ( id, area, label, picked, enabled );

}

float ui::plugin_bridge::chip_width ( const wchar_t* label ) {

	return wire_chip_width ( owner.canvas, label );

}

int32_t ui::plugin_bridge::list ( const char* name, math::rect area, plugin::scroller& scroll, int32_t total, int32_t& first, float& shift, bool& doubled ) {

	return owner.gauge_list ( name, area, reinterpret_cast < scroller& > ( scroll ), total, first, shift, doubled );

}

void ui::plugin_bridge::scrollbar ( uint64_t id, math::rect track, plugin::scroller& item, float content, float page ) {

	owner.draw_scrollbar ( id, track, reinterpret_cast < scroller& > ( item ), content, page );

}

bool ui::plugin_bridge::splitter ( uint64_t id, math::rect area, bool vertical ) {

	return owner.splitter ( id, area, vertical );

}

void ui::plugin_bridge::cursor ( plugin::pointer kind ) {

	owner.wanted_cursor = static_cast < pointer > ( kind );

}

void ui::plugin_bridge::redraw ( int32_t frames ) {

	owner.pending = base::max ( owner.pending, frames );

}

void ui::plugin_bridge::ask ( plugin::request kind, const wchar_t* filter ) {

	switch ( kind ) {

		case plugin::request::FULLSCREEN:
			owner.pending_request = request::FULLSCREEN;
			break;

		case plugin::request::WINDOWED:
			owner.pending_request = request::WINDOWED;
			break;

		case plugin::request::OPEN_FILE:
			owner.plugin_file_owner = slot;
			owner.plugin_file_filter = base::text ( filter ? filter : L"" );
			owner.pending_request = request::OPEN_PLUGIN_FILE;
			break;

		default:
			break;

	}

}

void ui::plugin_bridge::log ( plugin::note kind, const wchar_t* text ) {

	owner.log ( static_cast < log_kind > ( kind ), text );

}

void ui::plugin_bridge::remember_recent ( const wchar_t* path ) {

	owner.remember_recent ( path );

}

bool ui::plugin_bridge::binary_loaded ( ) const {

	return owner.file.loaded ( );

}

void ui::plugin_bridge::show ( plugin::tool& ) {

	owner.plugin_show ( slot );

}

bool ui::plugin_bridge::shown ( const plugin::tool& ) const {

	return slot >= 0 && slot < plugin_view_slots && owner.view_shown ( static_cast < view > ( static_cast < int32_t > ( view::PLUGIN_0 ) + slot ) );

}

void* ui::plugin_bridge::service ( const wchar_t* name ) {

	return owner.plugin_service ( name );

}

const wchar_t* ui::plugin_bridge::argument ( const wchar_t* name ) const {

	wchar_t** values = nullptr;
	int32_t count = platform::arguments ( values );

	for ( int32_t i = 1; values && i + 1 < count; i++ )
		if ( base::same_text ( values [ i ], name ) )
			return values [ i + 1 ];

	return nullptr;

}

bool ui::plugin_bridge::scene_ready ( ) const {

	return owner.gpu && owner.gpu->scene_ready ( );

}

bool ui::plugin_bridge::scene_claim ( const void* who ) {

	if ( scene_claimant == who )
		return false;

	scene_claimant = who;

	return true;

}

void ui::plugin_bridge::scene_size ( int32_t, int32_t ) {

}

bool ui::plugin_bridge::scene_mesh ( const float* vertices, int32_t vertex_count, const uint32_t* indices, int32_t index_count ) {

	return owner.gpu && owner.gpu->scene_mesh ( vertices, vertex_count, indices, index_count );

}

bool ui::plugin_bridge::scene_texture ( int32_t slot_index, const uint8_t* data, int32_t width, int32_t height, int32_t format ) {

	return owner.gpu && owner.gpu->scene_texture ( slot_index, data, width, height, format );

}

void ui::plugin_bridge::scene_forget_textures ( ) {

	if ( owner.gpu )
		owner.gpu->scene_forget_textures ( );

}

void ui::plugin_bridge::scene_parts ( const int32_t* parts, int32_t count ) {

	if ( owner.gpu )
		owner.gpu->scene_parts ( parts, count );

}

bool ui::plugin_bridge::scene_lines ( const float* vertices, int32_t count ) {

	return owner.gpu && owner.gpu->scene_lines ( vertices, count );

}

bool ui::plugin_bridge::scene_update_vertices ( const float* vertices, int32_t count ) {

	return owner.gpu && owner.gpu->scene_update_vertices ( vertices, count );

}

bool ui::plugin_bridge::scene_render ( const float* matrix, const float* light, const float* eye, int32_t width, int32_t height, render::color background ) {

	return owner.gpu && owner.gpu->scene_render ( matrix, light, eye, width, height, background );

}

void ui::plugin_bridge::scene_mode ( plugin::scene_view mode ) {

	if ( owner.gpu )
		owner.gpu->scene_mode ( static_cast < render::scene_view > ( mode ) );

}

void ui::plugin_bridge::scene_material_flags ( int32_t material, int32_t flags ) {

	if ( owner.gpu )
		owner.gpu->scene_material_flags ( material, flags );

}

void ui::plugin_bridge::scene_shadow_bounds ( const float* center, float radius, bool enabled ) {

	if ( owner.gpu )
		owner.gpu->scene_shadow_bounds ( center, radius, enabled );

}

void ui::plugin_bridge::scene_show_mesh ( bool shown_mesh ) {

	if ( owner.gpu )
		owner.gpu->scene_show_mesh ( shown_mesh );

}

bool ui::plugin_bridge::particle_texture ( int32_t slot_index, const uint8_t* data, int32_t width, int32_t height, int32_t format ) {

	return owner.gpu && owner.gpu->particle_texture ( slot_index, data, width, height, format );

}

bool ui::plugin_bridge::particle_upload ( const float* vertices, int32_t count, const int32_t* batches, int32_t batch_count ) {

	return owner.gpu && owner.gpu->particle_upload ( vertices, count, batches, batch_count );

}

bool ui::plugin_bridge::picture_upload ( const uint8_t* bgra, int32_t width, int32_t height ) {

	owner.picture_stamp++;

	return owner.gpu && owner.gpu->picture_upload ( bgra, width, height );

}

void ui::plugin_bridge::picture_forget ( ) {

	owner.picture_stamp++;

	if ( owner.gpu )
		owner.gpu->picture_forget ( );

}

uint32_t ui::plugin_bridge::picture_stamp ( ) const {

	return owner.picture_stamp;

}

bool ui::plugin_bridge::scene_read ( uint8_t* bgra, int32_t room, int32_t& width, int32_t& height ) {

	base::list < uint8_t > pixels;

	width = 0;
	height = 0;

	if ( !owner.gpu || !owner.gpu->scene_read ( pixels, width, height ) )
		return false;

	if ( !bgra || room < pixels.count ( ) )
		return false;

	for ( int32_t i = 0; i < pixels.count ( ); i++ )
		bgra [ i ] = pixels [ static_cast < size_t > ( i ) ];

	return true;

}

float ui::plugin_bridge::text ( const wchar_t* value, render::font role, math::vec2 at, render::color tint, render::align placement, float max_width ) {

	return owner.canvas.text ( value, role, at, tint, placement, max_width );

}

float ui::plugin_bridge::measure ( const wchar_t* value, render::font role ) {

	return owner.canvas.measure ( value, role );

}

float ui::plugin_bridge::paragraph ( const wchar_t* value, render::font role, math::vec2 at, float width, render::color tint ) {

	return owner.canvas.paragraph ( value, role, at, width, tint );

}

void ui::plugin_bridge::fill ( math::rect area, float radius, render::color tint ) {

	owner.canvas.fill ( area, radius, tint );

}

void ui::plugin_bridge::outline ( math::rect area, float radius, render::color inside, float width, render::color border ) {

	owner.canvas.outline ( area, radius, inside, width, border );

}

void ui::plugin_bridge::icon ( uint32_t code, math::vec2 center, float size, render::color tint ) {

	owner.canvas.icon ( code, center, size, tint );

}

void ui::plugin_bridge::circle ( math::vec2 center, float radius, render::color tint ) {

	owner.canvas.circle ( center, radius, tint );

}

void ui::plugin_bridge::ring ( math::vec2 center, float radius, float width, float start, float sweep, render::color tint ) {

	owner.canvas.ring ( center, radius, width, start, sweep, tint );

}

void ui::plugin_bridge::push_clip ( math::rect area ) {

	owner.canvas.push_clip ( area );

}

void ui::plugin_bridge::pop_clip ( ) {

	owner.canvas.pop_clip ( );

}

void ui::plugin_bridge::push_alpha ( float alpha ) {

	owner.canvas.push_alpha ( alpha );

}

void ui::plugin_bridge::pop ( ) {

	owner.canvas.pop ( );

}

void ui::plugin_bridge::scene ( math::rect area, float radius, float alpha ) {

	owner.canvas.scene ( area, radius, alpha );

}

void ui::plugin_bridge::picture ( math::rect area, math::rect uv, bool sharp, float light, float dark ) {

	owner.canvas.picture ( area, uv, sharp, light, dark );

}