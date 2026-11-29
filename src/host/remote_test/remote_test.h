#pragma once

#include "debugger/control/session/session.h"
#include "base/list/list.h"

namespace host {

	debugger::snapshot remote_settle ( uint32_t after, int32_t limit_ms );

	void remote_report ( base::list < char >& out, const wchar_t* step, const debugger::snapshot& now, int32_t& failures, bool ok );

	debugger::snapshot remote_order ( debugger::order value, int32_t limit_ms = 4000 );

	bool remote_same ( const wchar_t* a, const wchar_t* b );

	bool remote_test_mode ( );

}
