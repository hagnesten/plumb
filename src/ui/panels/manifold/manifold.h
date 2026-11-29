#pragma once

#include "base/list/list.h"
#include "base/text/text.h"
#include "ui/panels/classtree/classtree.h"

namespace loader::clr {

	class model;

}

namespace ui {

	extern const wchar_t* const manifold_shapes [ 5 ];

	enum class manifold_kind : uint8_t {

		ASSEMBLY,
		SPACE,
		TYPE,
		FIELD,
		METHOD,
		PROPERTY,
		EVENT,
		ROUTINE,

	};

	struct manifold_row {

		manifold_kind kind = manifold_kind::ASSEMBLY;
		int32_t index = -1;
		int32_t depth = 0;

	};

	struct manifold_state {

		const loader::clr::model* source = nullptr;
		base::list < manifold_row > rows;
		base::list < base::text > labels;
		base::list < base::text > sides;
		base::list < uint8_t > labeled;
		base::list < base::text > spaces;
		base::list < int32_t > space_start;
		base::list < int32_t > space_types;
		base::list < int32_t > child_start;
		base::list < int32_t > children;
		base::list < int32_t > member_start;
		base::list < int32_t > members;
		base::list < uint8_t > accessors;
		base::list < uint8_t > open_types;
		base::list < uint8_t > open_spaces;
		classtree_state bytecode;
		bool root_open = true;

	};

}
