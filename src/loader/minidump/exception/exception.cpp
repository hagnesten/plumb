#include "loader/minidump/exception/exception.h"
#include "loader/minidump/threads/threads.h"

const loader::minidump_status loader::minidump_statuses [ ] = {
	{ 0xC0000005u, L"EXCEPTION_ACCESS_VIOLATION", L"access violation" },
	{ 0xC0000006u, L"EXCEPTION_IN_PAGE_ERROR", L"page could not be read in" },
	{ 0xC0000008u, L"EXCEPTION_INVALID_HANDLE", L"invalid handle" },
	{ 0xC000001Du, L"EXCEPTION_ILLEGAL_INSTRUCTION", L"illegal instruction" },
	{ 0xC0000025u, L"EXCEPTION_NONCONTINUABLE_EXCEPTION", L"continued after a noncontinuable exception" },
	{ 0xC0000026u, L"EXCEPTION_INVALID_DISPOSITION", L"handler returned an invalid disposition" },
	{ 0xC000008Cu, L"EXCEPTION_ARRAY_BOUNDS_EXCEEDED", L"array bounds exceeded" },
	{ 0xC000008Du, L"EXCEPTION_FLT_DENORMAL_OPERAND", L"denormal floating-point operand" },
	{ 0xC000008Eu, L"EXCEPTION_FLT_DIVIDE_BY_ZERO", L"floating-point division by zero" },
	{ 0xC000008Fu, L"EXCEPTION_FLT_INEXACT_RESULT", L"inexact floating-point result" },
	{ 0xC0000090u, L"EXCEPTION_FLT_INVALID_OPERATION", L"invalid floating-point operation" },
	{ 0xC0000091u, L"EXCEPTION_FLT_OVERFLOW", L"floating-point overflow" },
	{ 0xC0000092u, L"EXCEPTION_FLT_STACK_CHECK", L"floating-point stack check" },
	{ 0xC0000093u, L"EXCEPTION_FLT_UNDERFLOW", L"floating-point underflow" },
	{ 0xC0000094u, L"EXCEPTION_INT_DIVIDE_BY_ZERO", L"integer division by zero" },
	{ 0xC0000095u, L"EXCEPTION_INT_OVERFLOW", L"integer overflow" },
	{ 0xC0000096u, L"EXCEPTION_PRIV_INSTRUCTION", L"privileged instruction" },
	{ 0xC00000FDu, L"EXCEPTION_STACK_OVERFLOW", L"stack overflow" },
	{ 0xC0000135u, L"STATUS_DLL_NOT_FOUND", L"a DLL was not found" },
	{ 0xC0000139u, L"STATUS_ENTRYPOINT_NOT_FOUND", L"an imported function was not found" },
	{ 0xC000013Au, L"STATUS_CONTROL_C_EXIT", L"ended by Ctrl+C" },
	{ 0xC0000142u, L"STATUS_DLL_INIT_FAILED", L"a DLL failed to initialize" },
	{ 0xC0000194u, L"EXCEPTION_POSSIBLE_DEADLOCK", L"possible deadlock" },
	{ 0xC0000374u, L"STATUS_HEAP_CORRUPTION", L"heap corruption" },
	{ 0xC0000409u, L"STATUS_STACK_BUFFER_OVERRUN", L"fail fast or stack cookie check" },
	{ 0xC0000417u, L"STATUS_INVALID_CRUNTIME_PARAMETER", L"invalid C runtime parameter" },
	{ 0xC000041Du, L"STATUS_FATAL_USER_CALLBACK_EXCEPTION", L"exception in a user callback" },
	{ 0xC0000420u, L"STATUS_ASSERTION_FAILURE", L"assertion failure" },
	{ 0xC0000602u, L"STATUS_FAIL_FAST_EXCEPTION", L"fail fast" },
	{ 0xC06D007Eu, L"VcppException module not found", L"delay-loaded DLL not found" },
	{ 0xC06D007Fu, L"VcppException procedure not found", L"delay-loaded function not found" },
	{ 0xE06D7363u, L"C++ exception", L"thrown C++ exception" },
	{ 0xE0434352u, L"CLR exception", L"managed .NET exception" },
	{ 0x80000001u, L"EXCEPTION_GUARD_PAGE", L"guard page touched" },
	{ 0x80000002u, L"EXCEPTION_DATATYPE_MISALIGNMENT", L"misaligned data access" },
	{ 0x80000003u, L"EXCEPTION_BREAKPOINT", L"breakpoint" },
	{ 0x80000004u, L"EXCEPTION_SINGLE_STEP", L"single step" },
	{ 0x4000001Fu, L"STATUS_WX86_BREAKPOINT", L"breakpoint in WOW64 code" },
	{ 0x40010005u, L"DBG_CONTROL_C", L"Ctrl+C in a console process" },
	{ 0x406D1388u, L"MS_VC_EXCEPTION", L"thread naming" }
};

const int32_t loader::minidump_status_count = static_cast < int32_t > ( sizeof ( minidump_statuses ) / sizeof ( minidump_statuses [ 0 ] ) );

const loader::minidump_status* loader::minidump_status_of ( uint32_t code ) {

	for ( int32_t i = 0; i < minidump_status_count; i++ ) {

		if ( minidump_statuses [ i ].code == code )
			return &minidump_statuses [ i ];

	}

	return nullptr;

}

bool loader::minidump_read_exception ( const minidump_reader& r, machine arch, crash_image& image ) {

	const minidump_stream* stream = r.find ( minidump_exception );

	if ( !stream || stream->size < 168 )
		return false;

	uint64_t at = stream->at;

	image.has_exception = true;
	image.fault_thread = r.u32 ( at );
	image.code = r.u32 ( at + 8 );
	image.flags = r.u32 ( at + 12 );
	image.fault_address = r.u64 ( at + 24 );
	image.parameter_count = base::min ( r.u32 ( at + 32 ), 15u );

	for ( uint32_t i = 0; i < image.parameter_count; i++ )
		image.parameters [ i ] = r.u64 ( at + 40 + static_cast < uint64_t > ( i ) * 8 );

	if ( ( image.code == 0xC0000005u || image.code == 0xC0000006u ) && image.parameter_count >= 2 ) {

		image.code_detail = static_cast < uint32_t > ( image.parameters [ 0 ] );
		image.fault_data = image.parameters [ 1 ];

	}

	if ( arch == machine::X86 || arch == machine::ARM )
		image.fault_address &= 0xFFFFFFFFull;

	for ( int32_t i = 0; i < image.threads.count ( ); i++ ) {

		if ( image.threads [ static_cast < size_t > ( i ) ].id == image.fault_thread )
			image.faulting = i;

	}

	if ( image.faulting < 0 ) {

		crash_thread& made = image.threads.emplace ( );

		made.id = image.fault_thread;
		image.faulting = image.threads.count ( ) - 1;

	}

	crash_thread& owner = image.threads [ static_cast < size_t > ( image.faulting ) ];
	crash_thread held = owner;

	if ( !minidump_read_context ( r, arch, r.u32 ( at + 160 ), r.u32 ( at + 164 ), image, owner ) ) {

		owner.first = held.first;
		owner.count = held.count;
		owner.pc = held.pc;
		owner.sp = held.sp;
		owner.context = held.context;

	}

	return true;

}

void loader::minidump_describe_exception ( const crash_image& image, base::writer& out ) {

	const minidump_status* known = minidump_status_of ( image.code );

	out.add ( L"Exception 0x" ).hex ( image.code, 8 );

	if ( known )
		out.add ( L" " ).add ( known->name ).add ( L", " ).add ( known->meaning );

	if ( image.code == 0xC0000005u || image.code == 0xC0000006u ) {

		const wchar_t* verb = image.code_detail == 1 ? L"writing" : ( image.code_detail == 8 ? L"executing" : L"reading" );

		out.add ( L" " ).add ( verb ).add ( L" 0x" ).hex ( image.fault_data );

	}

	out.add ( L", at " );
	crash_place ( image, image.fault_address, out );

	if ( crash_module_at ( image, image.fault_address ) >= 0 )
		out.add ( L" (0x" ).hex ( image.fault_address ).add ( L")" );

	out.add ( L" in thread 0x" ).hex ( image.fault_thread );

	if ( image.flags & 1 )
		out.add ( L", noncontinuable" );

	out.add ( L"." );

}
