#pragma once

#include "loader/dwarf/context/context.h"

namespace loader::dwarf {

	struct origin_facts {

		int32_t name_die = -1;
		form_value linkage;
		form_value type;
		int32_t type_unit = -1;
		int32_t file = -1;
		uint32_t line = 0;
		bool located = false;
		bool inlined = false;
		bool external = false;
		bool artificial = false;

	};

	int32_t absorb_origin ( context& state, const die_view& current, origin_facts& out );

	void gather_origin ( context& state, const die_view& view, origin_facts& out );

	void collect_function ( context& state, int32_t die );

	void collect_variable ( context& state, int32_t die, base::list < variable >& out, bool inside );

	void add_static ( context& state, const variable& item );

	void collect_statics ( context& state, int32_t scope, int32_t depth );

	void collect_inline ( context& state, int32_t die, function& owner, int32_t depth );

	void walk_scope ( context& state, int32_t scope, function& owner, int32_t depth, bool top, bool collect, int32_t inline_depth );

	void collect_global ( context& state, int32_t die );

	bool global_scope ( const context& state, int32_t die );

	void walk_units ( context& state );

	void finish_result ( context& state );

}
