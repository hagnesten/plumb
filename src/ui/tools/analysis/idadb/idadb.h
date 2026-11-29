#pragma once

#include "ui/core/app/app.h"
#include "loader/idb/model/model.h"
#include "base/list/list.h"

namespace ui {

	uint64_t ida_delta ( const loader::binary& file, const loader::idb::database& data );

	bool ida_slot ( const base::list < uint64_t >& slots, uint64_t address );

	void ida_merge ( const base::list < loader::idb::comment_entry >& items, uint64_t delta, base::list < user_name >& out );

}
