#pragma once

#include "typelib/store/store.h"

namespace typelib {

	struct layout_state {

		int64_t bits = 0;
		int64_t size = 0;
		int32_t align = 1;
		bool unit_open = false;
		int64_t unit_start = 0;
		int64_t unit_size = 0;
		int32_t unit_used = 0;
		bool flexible = false;

	};

	int64_t round_up ( int64_t value, int64_t step );

	int32_t member_alignment ( const store& db, const field_entry& item, int32_t pack, bool packed );

	void layout_field_msvc ( const store& db, field_entry& item, layout_state& state, int32_t pack, bool packed, bool unified );

	void layout_field_sysv ( const store& db, field_entry& item, layout_state& state, int32_t pack, bool packed, bool unified );

	void layout_record ( store& db, int32_t type );

	void layout_enum ( store& db, int32_t type, int64_t low, int64_t high, bool packed );

}
