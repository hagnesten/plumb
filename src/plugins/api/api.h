#pragma once

#include "base/types/types.h"
#include "base/math/math.h"
#include "render/colors/colors.h"
#include "render/fonts/fonts.h"

namespace plugin {

	constexpr uint32_t api_version = 5;

	constexpr const char* entry_name = "plumb_plugin";

	constexpr int32_t particle_texture_slots = 32;

	constexpr int32_t scene_material_slots = 32;

	constexpr int32_t scene_map_count = 4;

	constexpr int32_t scene_flag_normal = 1;

	constexpr int32_t scene_flag_material = 2;

	constexpr int32_t scene_flag_occlusion = 4;

	constexpr int32_t scene_flag_hemi = 8;

	constexpr int32_t scene_flag_two_channel = 16;

	constexpr int32_t scene_flag_rough_only = 32;

	enum class tone : int32_t {

		BASE,
		PANEL,
		RAISED,
		SUNKEN,
		LINE,
		LINE_STRONG,
		INK,
		INK_SOFT,
		INK_FAINT,
		ACCENT,
		ACCENT_SOFT,
		ACCENT_INK,
		SELECT,
		SELECT_LINE,
		HOVER,
		PRESS,
		SHADOW,
		NUMBER,
		STRING,
		COMMENT,
		ADDRESS,
		NAME,
		TITLE,
		DANGER,
		SUCCESS,
		WARNING,
		KEYWORD,
		TYPE,
		FUNCTION,
		COUNT,

	};

	enum class request : int32_t {

		NONE,
		FULLSCREEN,
		WINDOWED,
		OPEN_FILE,

	};

	enum class pointer : int32_t {

		ARROW,
		TEXT,
		HAND,
		SIZE_WE,
		SIZE_NS,

	};

	enum class note : int32_t {

		INFO,
		GOOD,
		WARN,
		FAIL,

	};

	enum class scene_view : int32_t {

		LIT,
		ALBEDO,
		NORMALS,
		UV,
		CLAY,
		WIREFRAME,
		OVERDRAW,
		ROUGHNESS,
		METALNESS,
		COUNT,

	};

	struct widget {

		uint64_t id = 0;
		float hover = 0.0f;
		float press = 0.0f;
		float value = 0.0f;
		uint32_t seen = 0;

	};

	struct scroller {

		float offset = 0.0f;
		float target = 0.0f;
		float limit = 0.0f;
		float shown = 0.0f;

	};

	struct field {

		wchar_t text [ 256 ] = { };
		int32_t length = 0;
		int32_t caret = 0;
		int32_t anchor = 0;
		float scroll = 0.0f;
		uint32_t revision = 0;

	};

	struct input {

		math::vec2 mouse;
		math::vec2 press_at;
		bool mouse_down = false;
		bool press_event = false;
		bool mouse_inside = false;
		bool shift = false;
		bool control = false;
		bool alt = false;
		uint64_t active_id = 0;
		double clock = 0.0;
		float dpi = 1.0f;
		const bool* held = nullptr;

	};

	struct mcp_tool_info {

		const char* name;
		const char* description;
		const char* params;

	};

	struct mcp_argument {

		const wchar_t* key;
		const wchar_t* value;

	};

	constexpr int32_t mcp_reply_room = 1 << 20;

	struct command_info {

		const wchar_t* label;
		const wchar_t* keys;
		uint32_t key;
		uint32_t glyph;
		bool start;

	};

	struct about {

		const wchar_t* id;
		const wchar_t* name;
		const wchar_t* summary;
		const wchar_t* version;
		const wchar_t* author;
		uint32_t glyph;

	};

	class painter {

	public:

		virtual ~painter ( ) = default;

		virtual float text ( const wchar_t* value, render::font role, math::vec2 at, render::color tint, render::align placement = render::align::LEFT, float max_width = 0.0f ) = 0;

		virtual float measure ( const wchar_t* value, render::font role ) = 0;

		virtual float paragraph ( const wchar_t* value, render::font role, math::vec2 at, float width, render::color tint ) = 0;

		virtual void fill ( math::rect area, float radius, render::color tint ) = 0;

		virtual void outline ( math::rect area, float radius, render::color inside, float width, render::color border ) = 0;

		virtual void icon ( uint32_t code, math::vec2 center, float size, render::color tint ) = 0;

		virtual void circle ( math::vec2 center, float radius, render::color tint ) = 0;

		virtual void ring ( math::vec2 center, float radius, float width, float start, float sweep, render::color tint ) = 0;

		virtual void push_clip ( math::rect area ) = 0;

		virtual void pop_clip ( ) = 0;

		virtual void push_alpha ( float alpha ) = 0;

		virtual void pop ( ) = 0;

		virtual void scene ( math::rect area, float radius, float alpha ) = 0;

		virtual void picture ( math::rect area, math::rect uv, bool sharp, float light, float dark ) = 0;

	};

	class tool;

	class host {

	public:

		virtual ~host ( ) = default;

		virtual uint32_t version ( ) const = 0;

		virtual painter& paint ( ) = 0;

		virtual const input& now ( ) const = 0;

		virtual render::color ink ( tone value ) const = 0;

		virtual widget& state ( uint64_t id ) = 0;

		virtual bool interact ( uint64_t id, math::rect area, widget& item ) = 0;

		virtual bool over ( math::rect area ) const = 0;

		virtual void scroll_region ( uint64_t id, math::rect area ) = 0;

		virtual float take_wheel ( uint64_t id ) = 0;

		virtual void tip ( uint64_t id, const wchar_t* text, math::rect anchor ) = 0;

		virtual bool icon_button ( uint64_t id, math::vec2 center, float size, uint32_t glyph, float glyph_size, const wchar_t* text ) = 0;

		virtual bool button ( uint64_t id, math::rect area, const wchar_t* label, uint32_t glyph, bool primary ) = 0;

		virtual bool text_field ( uint64_t id, field& value, math::rect area, const wchar_t* placeholder, uint32_t glyph, render::font role ) = 0;

		virtual void set_field_text ( field& value, const wchar_t* text ) = 0;

		virtual bool focused ( const field& value ) const = 0;

		virtual void focus ( uint64_t id, field& value, bool select ) = 0;

		virtual bool editing ( ) const = 0;

		virtual bool chip ( uint64_t id, math::rect area, const wchar_t* label, bool picked, bool enabled ) = 0;

		virtual float chip_width ( const wchar_t* label ) = 0;

		virtual int32_t list ( const char* name, math::rect area, scroller& scroll, int32_t total, int32_t& first, float& shift, bool& doubled ) = 0;

		virtual void scrollbar ( uint64_t id, math::rect track, scroller& item, float content, float page ) = 0;

		virtual bool splitter ( uint64_t id, math::rect area, bool vertical ) = 0;

		virtual void cursor ( pointer kind ) = 0;

		virtual void redraw ( int32_t frames ) = 0;

		virtual void ask ( request kind, const wchar_t* filter ) = 0;

		virtual void log ( note kind, const wchar_t* text ) = 0;

		virtual void remember_recent ( const wchar_t* path ) = 0;

		virtual bool binary_loaded ( ) const = 0;

		virtual void show ( tool& owner ) = 0;

		virtual bool shown ( const tool& owner ) const = 0;

		virtual void* service ( const wchar_t* name ) = 0;

		virtual const wchar_t* argument ( const wchar_t* name ) const = 0;

		virtual bool scene_ready ( ) const = 0;

		virtual bool scene_claim ( const void* who ) = 0;

		virtual void scene_size ( int32_t width, int32_t height ) = 0;

		virtual bool scene_mesh ( const float* vertices, int32_t vertex_count, const uint32_t* indices, int32_t index_count ) = 0;

		virtual bool scene_texture ( int32_t slot, const uint8_t* data, int32_t width, int32_t height, int32_t format ) = 0;

		virtual void scene_forget_textures ( ) = 0;

		virtual void scene_parts ( const int32_t* parts, int32_t count ) = 0;

		virtual bool scene_lines ( const float* vertices, int32_t count ) = 0;

		virtual bool scene_update_vertices ( const float* vertices, int32_t count ) = 0;

		virtual bool scene_render ( const float* matrix, const float* light, const float* eye, int32_t width, int32_t height, render::color background ) = 0;

		virtual void scene_mode ( scene_view mode ) = 0;

		virtual void scene_material_flags ( int32_t material, int32_t flags ) = 0;

		virtual void scene_shadow_bounds ( const float* center, float radius, bool enabled ) = 0;

		virtual void scene_show_mesh ( bool shown ) = 0;

		virtual bool particle_texture ( int32_t slot, const uint8_t* data, int32_t width, int32_t height, int32_t format ) = 0;

		virtual bool particle_upload ( const float* vertices, int32_t count, const int32_t* batches, int32_t batch_count ) = 0;

		virtual bool picture_upload ( const uint8_t* bgra, int32_t width, int32_t height ) = 0;

		virtual void picture_forget ( ) = 0;

		virtual uint32_t picture_stamp ( ) const = 0;

		virtual bool scene_read ( uint8_t* bgra, int32_t room, int32_t& width, int32_t& height ) = 0;

	};

	class tool {

	public:

		virtual ~tool ( ) = default;

		virtual const about& describe ( ) const = 0;

		virtual void attach ( host& owner ) = 0;

		virtual void detach ( ) { }

		virtual int32_t command_count ( ) const { return 0; }

		virtual const command_info* command ( int32_t ) const { return nullptr; }

		virtual bool enabled ( int32_t ) const { return true; }

		virtual void run ( int32_t ) { }

		virtual void draw ( math::rect ) { }

		virtual bool alone ( ) const { return false; }

		virtual bool fullscreen ( ) const { return false; }

		virtual void draw_fullscreen ( math::rect ) { }

		virtual bool wants_scene ( ) const { return false; }

		virtual void render_scene ( ) { }

		virtual void lost_device ( ) { }

		virtual bool key ( uint32_t ) { return false; }

		virtual double wake ( double ) const { return -1.0; }

		virtual bool claims ( const wchar_t* ) const { return false; }

		virtual bool open ( const wchar_t* ) { return false; }

		virtual bool script ( const wchar_t*, const wchar_t* ) { return false; }

		virtual int32_t self_test ( wchar_t*, int32_t ) { return 0; }

		virtual bool harness ( ) { return false; }

		virtual void* service ( const wchar_t* ) { return nullptr; }

		virtual int32_t mcp_tool_count ( ) const { return 0; }

		virtual const mcp_tool_info* mcp_tool ( int32_t ) const { return nullptr; }

		virtual bool mcp_call ( int32_t, const mcp_argument*, int32_t, wchar_t* out, int32_t room ) {

			if ( out && room > 0 )
				out [ 0 ] = 0;

			return false;

		}

	};

	using entry = tool* ( * ) ( uint32_t version );

}