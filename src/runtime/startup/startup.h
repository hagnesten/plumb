#pragma once

typedef void ( *runtime_callback ) ( );

extern "C" {

	void runtime_exit ( int code );

	int atexit ( runtime_callback callback );

}

namespace runtime {

	extern runtime_callback exit_callbacks [ 64 ];

	extern int exit_callback_count;

}

int program_main ( );
