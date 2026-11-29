#pragma once

#include "ui/core/app/app.h"

struct HWND__;

namespace host {

#if defined ( _WIN64 )
	typedef long long window_long;
	typedef unsigned long long window_word;
#else
	typedef long window_long;
	typedef unsigned int window_word;
#endif

	void apply_dark_frame ( );

	void sync_size ( );

	window_long cursor_for ( ui::pointer kind );

	window_long __stdcall procedure ( HWND__* window, unsigned int message, window_word wide, window_long extra );

	bool system_light ( );

}