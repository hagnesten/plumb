#pragma once

#include "base/list/list.h"

namespace platform {

	struct clipboard_hooks {

		void ( *claim ) ( const wchar_t* text, int32_t length ) = nullptr;
		bool ( *fetch ) ( base::list < wchar_t >& out ) = nullptr;

	};

	extern clipboard_hooks clipboard_link;

	extern base::list < wchar_t > clip_text;

	extern uint8_t held_keys [ 256 ];

	void set_title ( void* window, const wchar_t* text );

	bool clipboard_put ( void* window, const wchar_t* text, int32_t length );

	bool clipboard_take ( void* window, base::list < wchar_t >& out );

	bool clipboard_has_text ( );

	bool key_held ( uint32_t code );

	void note_key ( uint32_t code, bool down );

	void wake ( void* window, uint32_t code, uint64_t value );

	int32_t system_folder ( wchar_t* out, int32_t room, bool wow64 );

	int32_t compare_ordinal ( const wchar_t* a, int32_t a_length, const wchar_t* b, int32_t b_length, bool fold );

	int64_t standard_input ( );

	int64_t standard_output ( );

}
