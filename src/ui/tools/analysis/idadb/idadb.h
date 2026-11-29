#pragma once

#include "ui/core/app/app.h"
#include "loader/idb/model/model.h"
#include "base/list/list.h"
#include "base/writer/writer.h"

namespace ui {

	uint64_t ida_delta ( const loader::binary& file, const loader::idb::database& data );

	bool ida_slot ( const base::list < uint64_t >& slots, uint64_t address );

	void ida_merge ( const base::list < loader::idb::comment_entry >& items, uint64_t delta, base::list < user_name >& out );

	bool ida_slot_default ( const loader::binary& file, uint64_t slot, const wchar_t* name );

	void ida_permissions ( uint32_t permissions, base::writer& out );

	void section_permissions ( const loader::section& item, base::writer& out );

	void ida_join ( base::list < user_name >& list, uint64_t address, const wchar_t* text );

	void ida_append ( base::list < user_name >& list, uint64_t address, const wchar_t* text );

}
