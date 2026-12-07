#pragma once

#include "plugins/kit/kit.h"
#include "base/writer/writer.h"

namespace layout {

	enum class edge : int32_t {

		LEFT,
		RIGHT,
		TOP,
		BOTTOM,
		COUNT,

	};

	constexpr int32_t pane_limit = 8;

	constexpr float splitter_grip = 8.0f;

	constexpr float drag_threshold = 8.0f;

	constexpr float stack_minimum = 80.0f;

	constexpr float edge_zone = 0.24f;

	constexpr int32_t file_room = 4096;

	struct pane_spec {

		const char* key = "";
		const wchar_t* title = L"";
		edge home = edge::LEFT;
		int32_t slot = 0;
		float size = 280.0f;
		float minimum = 160.0f;
		float header = 30.0f;
		float cross_size = 0.0f;
		float cross_minimum = 0.0f;

	};

	struct pane {

		pane_spec spec;
		edge side = edge::LEFT;
		int32_t slot = 0;
		float size = 280.0f;
		float share = 1.0f;
		bool shown = true;
		math::rect area;

	};

	struct drop {

		edge side = edge::LEFT;
		int32_t slot = -1;
		math::rect preview;
		bool valid = false;

	};

	struct dock {

		const char* name = "";
		pane panes [ pane_limit ];
		int32_t count = 0;
		math::rect center;
		math::rect body;
		float center_width = 320.0f;
		float center_height = 200.0f;
		int32_t dragging = -1;
		bool moving = false;
		math::vec2 from;
		drop target;
		bool loaded = false;
		bool changed = false;

	};

	int32_t add_pane ( dock& layout, const pane_spec& spec );

	void reset ( dock& layout );

	int32_t find ( const dock& layout, const char* key );

	void show ( dock& layout, int32_t index, bool shown );

	math::rect area ( const dock& layout, int32_t index );

	void arrange ( dock& layout, math::rect body );

	void handles ( dock& layout, plugin::kit& kit );

	void overlay ( dock& layout, plugin::kit& kit );

	int32_t slot_count ( const dock& layout, edge side );

	float slot_thickness ( const dock& layout, edge side, int32_t slot );

	void set_slot_thickness ( dock& layout, edge side, int32_t slot, float value );

	void normalize_slots ( dock& layout );

	drop drop_at ( const dock& layout, math::vec2 at );

	void move_pane ( dock& layout, int32_t index, const drop& where );

	void write ( const dock& layout, base::writer& out );

	void read ( dock& layout, const char* text );

	bool horizontal ( edge side );

	float minimum_of ( const pane& item );

	float default_of ( const pane& item );

}