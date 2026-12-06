#include "debugger/ptrace/calls/calls.h"

#if defined ( __linux__ )

#include "platform/syscalls/syscalls.h"

long debugger::trace::request ( long kind, int32_t id, uint64_t address, uint64_t data ) {

	return platform::kernel::call ( platform::kernel::PTRACE, kind, id, static_cast < long > ( address ), static_cast < long > ( data ) );

}

debugger::trace::wait_result debugger::trace::wait_for ( int32_t id, bool block ) {

	wait_result result;
	int32_t status = 0;

	while ( true ) {

		long got = platform::kernel::call ( platform::kernel::WAIT4, id, reinterpret_cast < long > ( &status ), WAIT_ALL | ( block ? 0 : WAIT_NOHANG ), 0 );

		if ( got == -4 )
			continue;

		result.id = static_cast < int32_t > ( got );
		result.status = status;

		return result;

	}

}

int32_t debugger::trace::spawn ( const char* path, char* const* arguments, char* const* environment, const char* folder ) {

	long child = platform::kernel::call ( platform::kernel::CLONE, SIGNAL_CHILD, 0, 0, 0, 0 );

	if ( child != 0 )
		return static_cast < int32_t > ( child );

	platform::kernel::call ( platform::kernel::PRCTL, 1, SIGNAL_KILL );
	platform::kernel::call ( platform::kernel::PTRACE, TRACE_ME, 0, 0, 0 );
	platform::kernel::call ( platform::kernel::PERSONALITY, 0x0040000 );

	if ( folder && folder [ 0 ] )
		platform::kernel::call ( platform::kernel::CHDIR, reinterpret_cast < long > ( folder ) );

	platform::kernel::call ( platform::kernel::EXECVE, reinterpret_cast < long > ( path ), reinterpret_cast < long > ( arguments ), reinterpret_cast < long > ( environment ) );
	platform::kernel::call ( platform::kernel::EXIT_GROUP, 127 );

	return -1;

}

bool debugger::trace::signal_thread ( int32_t process, int32_t thread, int32_t number ) {

	return !platform::kernel::failed ( platform::kernel::call ( platform::kernel::TGKILL, process, thread, number ) );

}

bool debugger::trace::signal_process ( int32_t process, int32_t number ) {

	return !platform::kernel::failed ( platform::kernel::call ( platform::kernel::KILL, process, number ) );

}

int64_t debugger::trace::open_memory ( int32_t process ) {

	char path [ 64 ] = "/proc/";
	int32_t at = 6;
	char digits [ 12 ];
	int32_t count = 0;

	for ( uint32_t value = static_cast < uint32_t > ( process ); value || !count; value /= 10 )
		digits [ count++ ] = static_cast < char > ( '0' + value % 10 );

	while ( count )
		path [ at++ ] = digits [ --count ];

	const char* tail = "/mem";

	for ( int32_t i = 0; tail [ i ]; i++ )
		path [ at++ ] = tail [ i ];

	path [ at ] = 0;

	long file = platform::kernel::call ( platform::kernel::OPENAT, platform::kernel::HERE, reinterpret_cast < long > ( path ), platform::kernel::READ_WRITE | platform::kernel::CLOSE_ON_EXEC );

	return platform::kernel::failed ( file ) ? -1 : file;

}

void debugger::trace::close_memory ( int64_t file ) {

	if ( file >= 0 )
		platform::kernel::call ( platform::kernel::CLOSE, static_cast < long > ( file ) );

}

bool debugger::trace::memory_read ( int64_t file, uint64_t address, void* out, size_t size ) {

	uint8_t* into = static_cast < uint8_t* > ( out );

	if ( file < 0 || address >> 63 )
		return false;

	while ( size ) {

		long got = platform::kernel::call ( platform::kernel::PREAD, static_cast < long > ( file ), reinterpret_cast < long > ( into ), static_cast < long > ( size ), static_cast < long > ( address ) );

		if ( got == -4 )
			continue;

		if ( got <= 0 )
			return false;

		into += got;
		address += static_cast < uint64_t > ( got );
		size -= static_cast < size_t > ( got );

	}

	return true;

}

bool debugger::trace::memory_write ( int64_t file, uint64_t address, const void* data, size_t size ) {

	const uint8_t* from = static_cast < const uint8_t* > ( data );

	if ( file < 0 || address >> 63 )
		return false;

	while ( size ) {

		long put = platform::kernel::call ( platform::kernel::PWRITE, static_cast < long > ( file ), reinterpret_cast < long > ( from ), static_cast < long > ( size ), static_cast < long > ( address ) );

		if ( put == -4 )
			continue;

		if ( put <= 0 )
			return false;

		from += put;
		address += static_cast < uint64_t > ( put );
		size -= static_cast < size_t > ( put );

	}

	return true;

}

#if defined ( __x86_64__ )

bool debugger::trace::read_registers ( int32_t thread, user_registers& out ) {

	return !platform::kernel::failed ( request ( GET_REGISTERS, thread, 0, reinterpret_cast < uint64_t > ( out.value ) ) );

}

bool debugger::trace::write_registers ( int32_t thread, const user_registers& in ) {

	return !platform::kernel::failed ( request ( SET_REGISTERS, thread, 0, reinterpret_cast < uint64_t > ( in.value ) ) );

}

int32_t debugger::trace::user_slot ( int32_t index ) {

	const int32_t order [ 18 ] = { 10, 11, 12, 5, 19, 4, 13, 14, 9, 8, 7, 6, 3, 2, 1, 0, 16, 18 };

	return index >= 0 && index < 18 ? order [ index ] : -1;

}

void debugger::trace::to_snapshot ( const user_registers& in, uint64_t* out ) {

	for ( int32_t i = 0; i < 18; i++ )
		out [ i ] = in.value [ user_slot ( i ) ];

}

uint64_t debugger::trace::program_counter ( const user_registers& in ) {

	return in.value [ 16 ];

}

void debugger::trace::set_program_counter ( user_registers& in, uint64_t value ) {

	in.value [ 16 ] = value;

}

bool debugger::trace::read_debug ( int32_t thread, int32_t index, uint64_t& value ) {

	value = 0;

	return !platform::kernel::failed ( request ( PEEK_USER, thread, debug_register_offset + static_cast < uint64_t > ( index ) * 8, reinterpret_cast < uint64_t > ( &value ) ) );

}

bool debugger::trace::write_debug ( int32_t thread, int32_t index, uint64_t value ) {

	return !platform::kernel::failed ( request ( POKE_USER, thread, debug_register_offset + static_cast < uint64_t > ( index ) * 8, value ) );

}

#else

bool debugger::trace::read_registers ( int32_t, user_registers& ) {

	return false;

}

bool debugger::trace::write_registers ( int32_t, const user_registers& ) {

	return false;

}

int32_t debugger::trace::user_slot ( int32_t ) {

	return -1;

}

void debugger::trace::to_snapshot ( const user_registers&, uint64_t* out ) {

	for ( int32_t i = 0; i < 18; i++ )
		out [ i ] = 0;

}

uint64_t debugger::trace::program_counter ( const user_registers& ) {

	return 0;

}

void debugger::trace::set_program_counter ( user_registers&, uint64_t ) {

}

bool debugger::trace::read_debug ( int32_t, int32_t, uint64_t& value ) {

	value = 0;

	return false;

}

bool debugger::trace::write_debug ( int32_t, int32_t, uint64_t ) {

	return false;

}

#endif

int32_t debugger::trace::proc_path ( int32_t process, const char* leaf, char* out ) {

	const char* head = "/proc/";
	int32_t at = 0;
	char digits [ 12 ];
	int32_t count = 0;

	for ( int32_t i = 0; head [ i ]; i++ )
		out [ at++ ] = head [ i ];

	for ( uint32_t value = static_cast < uint32_t > ( process ); value || !count; value /= 10 )
		digits [ count++ ] = static_cast < char > ( '0' + value % 10 );

	while ( count )
		out [ at++ ] = digits [ --count ];

	out [ at++ ] = '/';

	for ( int32_t i = 0; leaf [ i ] && at < 120; i++ )
		out [ at++ ] = leaf [ i ];

	out [ at ] = 0;

	return at;

}

int32_t debugger::trace::read_proc ( int32_t process, const char* leaf, char* out, int32_t room ) {

	char path [ 128 ];

	proc_path ( process, leaf, path );

	long file = platform::kernel::call ( platform::kernel::OPENAT, platform::kernel::HERE, reinterpret_cast < long > ( path ), platform::kernel::READ_ONLY | platform::kernel::CLOSE_ON_EXEC );

	if ( platform::kernel::failed ( file ) )
		return -1;

	int32_t total = 0;

	while ( total < room - 1 ) {

		long got = platform::kernel::call ( platform::kernel::READ, file, reinterpret_cast < long > ( out + total ), room - 1 - total );

		if ( got == -4 )
			continue;

		if ( got <= 0 )
			break;

		total += static_cast < int32_t > ( got );

	}

	platform::kernel::call ( platform::kernel::CLOSE, file );
	out [ total ] = 0;

	return total;

}

int32_t debugger::trace::link_target ( int32_t process, const char* leaf, char* out, int32_t room ) {

	char path [ 128 ];

	proc_path ( process, leaf, path );

	long got = platform::kernel::call ( platform::kernel::READLINKAT, platform::kernel::HERE, reinterpret_cast < long > ( path ), reinterpret_cast < long > ( out ), room - 1 );

	if ( platform::kernel::failed ( got ) ) {

		out [ 0 ] = 0;

		return 0;

	}

	out [ got ] = 0;

	return static_cast < int32_t > ( got );

}

bool debugger::trace::thread_of ( int32_t process, int32_t thread ) {

	char leaf [ 40 ] = "task/";
	int32_t at = 5;
	char digits [ 12 ];
	int32_t count = 0;

	for ( uint32_t value = static_cast < uint32_t > ( thread ); value || !count; value /= 10 )
		digits [ count++ ] = static_cast < char > ( '0' + value % 10 );

	while ( count )
		leaf [ at++ ] = digits [ --count ];

	leaf [ at ] = 0;

	char path [ 128 ];

	proc_path ( process, leaf, path );

	platform::kernel::file_status status;

	return !platform::kernel::failed ( platform::kernel::call ( platform::kernel::STATAT, platform::kernel::HERE, reinterpret_cast < long > ( path ), reinterpret_cast < long > ( &status ), 0 ) );

}

const wchar_t* debugger::trace::signal_name ( int32_t number ) {

	const wchar_t* names [ 32 ] = { L"signal 0", L"SIGHUP", L"SIGINT", L"SIGQUIT", L"SIGILL", L"SIGTRAP", L"SIGABRT", L"SIGBUS", L"SIGFPE", L"SIGKILL", L"SIGUSR1", L"SIGSEGV", L"SIGUSR2", L"SIGPIPE", L"SIGALRM", L"SIGTERM", L"SIGSTKFLT", L"SIGCHLD", L"SIGCONT", L"SIGSTOP", L"SIGTSTP", L"SIGTTIN", L"SIGTTOU", L"SIGURG", L"SIGXCPU", L"SIGXFSZ", L"SIGVTALRM", L"SIGPROF", L"SIGWINCH", L"SIGIO", L"SIGPWR", L"SIGSYS" };

	return number >= 0 && number < 32 ? names [ number ] : L"a real-time signal";

}

#endif