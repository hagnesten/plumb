#pragma once

#include "plugins/api/api.h"
#include "ui/style/metrics/metrics.h"
#include "ui/style/icons/icons.h"

namespace plugin {

	namespace metric = ui::metric;

	struct words {

		const wchar_t* cursor = nullptr;

		bool next ( wchar_t* out, int32_t room );

		double number ( );

		int64_t whole ( );

	};

	class kit {

	public:

		void bind ( host& owner, const char* salt );

		void sync ( );

		painter& paint ( ) { return owner->paint ( ); }

		uint64_t make_id ( const char* name, int64_t index = 0 ) const;

		render::color ink ( tone value ) const { return owner->ink ( value ); }

		widget& state ( uint64_t id ) { return owner->state ( id ); }

		bool interact ( uint64_t id, math::rect area, widget& item ) { return owner->interact ( id, area, item ); }

		bool over ( math::rect area ) const { return owner->over ( area ); }

		void scroll_region ( uint64_t id, math::rect area ) { owner->scroll_region ( id, area ); }

		float take_wheel ( uint64_t id ) { return owner->take_wheel ( id ); }

		void tip ( uint64_t id, const wchar_t* text, math::rect anchor ) { owner->tip ( id, text, anchor ); }

		bool icon_button ( uint64_t id, math::vec2 center, float size, uint32_t glyph, float glyph_size, const wchar_t* text ) { return owner->icon_button ( id, center, size, glyph, glyph_size, text ); }

		bool button ( uint64_t id, math::rect area, const wchar_t* label, uint32_t glyph, bool primary ) { return owner->button ( id, area, label, glyph, primary ); }

		bool text_field ( uint64_t id, field& value, math::rect area, const wchar_t* placeholder, uint32_t glyph, render::font role ) { return owner->text_field ( id, value, area, placeholder, glyph, role ); }

		void set_field_text ( field& value, const wchar_t* text ) { owner->set_field_text ( value, text ); }

		bool focused ( const field& value ) const { return owner->focused ( value ); }

		void focus ( uint64_t id, field& value, bool select ) { owner->focus ( id, value, select ); }

		bool gauge_chip ( uint64_t id, math::rect area, const wchar_t* label, bool picked, bool enabled ) { return owner->chip ( id, area, label, picked, enabled ); }

		float chip_width ( const wchar_t* label ) { return owner->chip_width ( label ); }

		int32_t gauge_list ( const char* name, math::rect area, scroller& scroll, int32_t total, int32_t& first, float& shift, bool& doubled ) { return owner->list ( name, area, scroll, total, first, shift, doubled ); }

		void draw_scrollbar ( uint64_t id, math::rect track, scroller& item, float content, float page ) { owner->scrollbar ( id, track, item, content, page ); }

		bool splitter ( uint64_t id, math::rect area, bool vertical ) { return owner->splitter ( id, area, vertical ); }

		void cursor ( pointer kind ) { owner->cursor ( kind ); }

		void redraw ( int32_t frames ) { owner->redraw ( frames ); }

		void ask ( request kind, const wchar_t* filter = nullptr ) { owner->ask ( kind, filter ); }

		void log ( note kind, const wchar_t* text ) { owner->log ( kind, text ); }

		void remember_recent ( const wchar_t* path ) { owner->remember_recent ( path ); }

		bool binary_loaded ( ) const { return owner->binary_loaded ( ); }

		uint64_t active_id ( ) const { return owner->now ( ).active_id; }

		host* owner = nullptr;
		host* gpu = nullptr;
		math::vec2 mouse;
		math::vec2 press_at;
		bool mouse_down = false;
		bool press_event = false;
		bool mouse_inside = false;
		bool key_shift = false;
		bool key_control = false;
		bool key_alt = false;
		double clock = 0.0;
		float dpi = 1.0f;
		const bool* keys_held = nullptr;

	private:

		uint64_t salt_hash = 0;

	};

}