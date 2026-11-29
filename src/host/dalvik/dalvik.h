#pragma once

#include "analysis/database/database.h"
#include "base/list/list.h"
#include "base/writer/writer.h"

namespace host {

	void dalvik_text_line ( base::list < char >& out, uint64_t address, const wchar_t* text, const wchar_t* note, uint8_t depth );

	void dalvik_head_text ( const analysis::database& db, uint64_t function, base::list < char >& out );

	void dalvik_event_text ( const analysis::database& db, uint64_t address, base::list < char >& out );

	void dalvik_class_text ( const analysis::database& db, base::list < char >& out );

}
