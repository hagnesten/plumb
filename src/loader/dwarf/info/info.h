#pragma once

#include "loader/dwarf/context/context.h"
#include "base/sort/sort.h"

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

	template < typename type, typename less >
	void info_sort_once ( base::list < type >& items, less before ) {

		for ( size_t i = 1; i < items.size ( ); i++ ) {

			if ( before ( items [ i ], items [ i - 1 ] ) ) {

				base::sort ( items.data ( ), items.count ( ), before );

				return;

			}

		}

	}

	void info_set_text ( context& state, const die_view& view, bool qualified, base::text& out );

	void info_set_linkage ( context& state, const origin_facts& facts, base::text& out );

	void info_name_texts ( context& state, const die_view& view, const origin_facts& facts, base::text* plain, base::text* qualified );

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
