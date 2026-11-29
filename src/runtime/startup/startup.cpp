#include "runtime/startup/startup.h"
#include "platform/process/process.h"

runtime_callback runtime::exit_callbacks [ 64 ];

int runtime::exit_callback_count = 0;

extern "C" int atexit ( runtime_callback callback ) {

	if ( runtime::exit_callback_count >= 64 )
		return 1;

	runtime::exit_callbacks [ runtime::exit_callback_count++ ] = callback;

	return 0;

}

extern "C" void runtime_exit ( int code ) {

	while ( runtime::exit_callback_count > 0 )
		runtime::exit_callbacks [ --runtime::exit_callback_count ] ( );

	platform::quit ( code );

}

#if defined ( _WIN32 )

extern "C" int _fltused = 0;

#pragma section ( ".CRT$XCA", long, read )
#pragma section ( ".CRT$XCZ", long, read )

extern "C" __declspec ( allocate ( ".CRT$XCA" ) ) runtime_callback runtime_initializers_begin [ ] = { nullptr };
extern "C" __declspec ( allocate ( ".CRT$XCZ" ) ) runtime_callback runtime_initializers_end [ ] = { nullptr };

extern "C" int _purecall ( ) {

	platform::quit ( 3 );

}

extern "C" void start ( ) {

	for ( runtime_callback* entry = runtime_initializers_begin + 1; entry < runtime_initializers_end; entry++ ) {

		if ( *entry )
			( *entry ) ( );

	}

	runtime_exit ( program_main ( ) );

}

#elif defined ( __linux__ )

extern "C" {

	extern runtime_callback __init_array_start [ ] __attribute__ ( ( weak ) );
	extern runtime_callback __init_array_end [ ] __attribute__ ( ( weak ) );

	void* __dso_handle = nullptr;

	int __cxa_atexit ( void ( * ) ( void* ), void*, void* ) {

		return 0;

	}

	void __cxa_pure_virtual ( ) {

		platform::quit ( 3 );

	}

	__attribute__ ( ( used ) ) void runtime_linux_start ( long* stack ) {

		int32_t count = static_cast < int32_t > ( stack [ 0 ] );
		char** values = reinterpret_cast < char** > ( stack + 1 );
		char** environment = values + count + 1;

		platform::remember_startup ( count, values, environment );

		for ( runtime_callback* entry = __init_array_start; entry && entry < __init_array_end; entry++ ) {

			if ( *entry )
				( *entry ) ( );

		}

		runtime_exit ( program_main ( ) );

	}

}

#if defined ( __x86_64__ )

__asm__ (
	".text\n"
	".globl _start\n"
	".type _start, @function\n"
	"_start:\n"
	"	xor %ebp, %ebp\n"
	"	mov %rsp, %rdi\n"
	"	and $-16, %rsp\n"
	"	call runtime_linux_start\n"
	"	hlt\n"
);

#elif defined ( __aarch64__ )

__asm__ (
	".text\n"
	".globl _start\n"
	".type _start, %function\n"
	"_start:\n"
	"	mov x29, xzr\n"
	"	mov x0, sp\n"
	"	bl runtime_linux_start\n"
	"	brk #0\n"
);

#endif

#endif
