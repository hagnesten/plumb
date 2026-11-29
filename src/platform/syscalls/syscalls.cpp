#include "platform/syscalls/syscalls.h"

#if defined ( __linux__ )

#include "base/utf8/utf8.h"

bool platform::kernel::path_bytes ( const wchar_t* path, char* out, int32_t room ) {

	int32_t made = base::utf8_from_wide ( path, -1, out, room );

	if ( made <= 0 || out [ made - 1 ] != 0 )
		return false;

	for ( int32_t i = 0; i < made; i++ ) {

		if ( out [ i ] == '\\' )
			out [ i ] = '/';

	}

	return true;

}

void platform::kernel::wait_on ( volatile int32_t* word, int32_t value ) {

	call ( FUTEX, reinterpret_cast < long > ( word ), FUTEX_WAIT, value, 0 );

}

void platform::kernel::wait_shared ( volatile int32_t* word, int32_t value ) {

	call ( FUTEX, reinterpret_cast < long > ( word ), 0, value, 0 );

}

void platform::kernel::wake_all ( volatile int32_t* word ) {

	call ( FUTEX, reinterpret_cast < long > ( word ), FUTEX_WAKE, 0x7FFFFFFF );

}

extern "C" void platform_thread_main ( platform::kernel::thread_start* start ) {

	start->body ( start->argument );

	for ( ;; )
		platform::kernel::call ( platform::kernel::EXIT, 0 );

}

#if defined ( __x86_64__ )

__asm__ (
	".text\n"
	".globl platform_clone\n"
	".type platform_clone, @function\n"
	"platform_clone:\n"
	"	mov %rcx, %r10\n"
	"	mov $56, %eax\n"
	"	syscall\n"
	"	test %rax, %rax\n"
	"	jnz 1f\n"
	"	xor %ebp, %ebp\n"
	"	pop %rdi\n"
	"	and $-16, %rsp\n"
	"	call platform_thread_main\n"
	"	hlt\n"
	"1:	ret\n"
);

#elif defined ( __aarch64__ )

__asm__ (
	".text\n"
	".globl platform_clone\n"
	".type platform_clone, %function\n"
	"platform_clone:\n"
	"	mov x4, x3\n"
	"	mov x3, xzr\n"
	"	mov x8, #220\n"
	"	svc #0\n"
	"	cbnz x0, 1f\n"
	"	mov x29, xzr\n"
	"	ldr x0, [sp], #16\n"
	"	bl platform_thread_main\n"
	"	brk #0\n"
	"1:	ret\n"
);

#endif

#endif
