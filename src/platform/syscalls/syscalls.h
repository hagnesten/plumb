#pragma once

#include "base/types/types.h"

#if defined ( __linux__ )

namespace platform::kernel {

#if defined ( __x86_64__ )

	enum : long {

		READ = 0,
		WRITE = 1,
		CLOSE = 3,
		FSTAT = 5,
		MMAP = 9,
		MPROTECT = 10,
		MUNMAP = 11,
		NANOSLEEP = 35,
		CLONE = 56,
		EXIT = 60,
		FSYNC = 74,
		LIST = 217,
		SOCKET = 41,
		CONNECT = 42,
		POLL = 7,
		SHMGET = 29,
		SHMAT = 30,
		SHMCTL = 31,
		SHMDT = 67,
		FUTEX = 202,
		AFFINITY = 204,
		CLOCK = 228,
		EXIT_GROUP = 231,
		OPENAT = 257,
		MKDIRAT = 258,
		STATAT = 262,
		UNLINKAT = 263,
		RENAMEAT = 264,
		READLINKAT = 267,
		PREAD = 17,
		PWRITE = 18,
		GETPID = 39,
		EXECVE = 59,
		WAIT4 = 61,
		KILL = 62,
		CHDIR = 80,
		PTRACE = 101,
		PERSONALITY = 135,
		PRCTL = 157,
		TGKILL = 234,
		VM_READ = 310,
		VM_WRITE = 311,

	};

	inline long call ( long number, long a = 0, long b = 0, long c = 0, long d = 0, long e = 0, long f = 0 ) {

		register long r10 __asm__ ( "r10" ) = d;
		register long r8 __asm__ ( "r8" ) = e;
		register long r9 __asm__ ( "r9" ) = f;
		long result;

		__asm__ volatile ( "syscall" : "=a" ( result ) : "a" ( number ), "D" ( a ), "S" ( b ), "d" ( c ), "r" ( r10 ), "r" ( r8 ), "r" ( r9 ) : "rcx", "r11", "memory" );

		return result;

	}

#elif defined ( __aarch64__ )

	enum : long {

		READ = 63,
		WRITE = 64,
		CLOSE = 57,
		FSTAT = 80,
		MMAP = 222,
		MPROTECT = 226,
		MUNMAP = 215,
		NANOSLEEP = 101,
		CLONE = 220,
		EXIT = 93,
		FSYNC = 82,
		LIST = 61,
		SOCKET = 198,
		CONNECT = 203,
		POLL = 73,
		SHMGET = 194,
		SHMAT = 196,
		SHMCTL = 195,
		SHMDT = 197,
		FUTEX = 98,
		AFFINITY = 123,
		CLOCK = 113,
		EXIT_GROUP = 94,
		OPENAT = 56,
		MKDIRAT = 34,
		STATAT = 79,
		UNLINKAT = 35,
		RENAMEAT = 38,
		READLINKAT = 78,
		PREAD = 67,
		PWRITE = 68,
		GETPID = 172,
		EXECVE = 221,
		WAIT4 = 260,
		KILL = 129,
		CHDIR = 49,
		PTRACE = 117,
		PERSONALITY = 92,
		PRCTL = 167,
		TGKILL = 131,
		VM_READ = 270,
		VM_WRITE = 271,

	};

	inline long call ( long number, long a = 0, long b = 0, long c = 0, long d = 0, long e = 0, long f = 0 ) {

		register long x8 __asm__ ( "x8" ) = number;
		register long x0 __asm__ ( "x0" ) = a;
		register long x1 __asm__ ( "x1" ) = b;
		register long x2 __asm__ ( "x2" ) = c;
		register long x3 __asm__ ( "x3" ) = d;
		register long x4 __asm__ ( "x4" ) = e;
		register long x5 __asm__ ( "x5" ) = f;

		__asm__ volatile ( "svc #0" : "+r" ( x0 ) : "r" ( x8 ), "r" ( x1 ), "r" ( x2 ), "r" ( x3 ), "r" ( x4 ), "r" ( x5 ) : "memory" );

		return x0;

	}

#endif

	constexpr long HERE = -100;
	constexpr long READ_ONLY = 0;
	constexpr long WRITE_ONLY = 1;
	constexpr long READ_WRITE = 2;
	constexpr long CREATE = 0x40;
	constexpr long TRUNCATE = 0x200;
	constexpr long CLOSE_ON_EXEC = 0x80000;
	constexpr long PROTECT_READ = 1;
	constexpr long PROTECT_WRITE = 2;
	constexpr long PROTECT_EXECUTE = 4;
	constexpr long MAP_PRIVATE = 2;
	constexpr long MAP_ANONYMOUS = 0x20;
	constexpr long MAP_NORESERVE = 0x4000;
	constexpr long MAP_STACK = 0x20000;
	constexpr long FUTEX_WAIT = 128;
	constexpr long FUTEX_WAKE = 129;

	struct file_status {

		alignas ( 8 ) uint8_t raw [ 256 ];

		int64_t size ( ) const {

			return *reinterpret_cast < const int64_t* > ( raw + 48 );

		}

		bool directory ( ) const {

#if defined ( __x86_64__ )
			uint32_t mode = *reinterpret_cast < const uint32_t* > ( raw + 24 );
#else
			uint32_t mode = *reinterpret_cast < const uint32_t* > ( raw + 16 );
#endif

			return ( mode & 0xF000 ) == 0x4000;

		}

	};

	struct time_value {

		int64_t seconds;
		int64_t nanoseconds;

	};

	struct thread_start {

		uint32_t ( *body ) ( void* );
		void* argument;
		void* stack;
		uint64_t stack_size;
		volatile int32_t id;

	};

	extern "C" long platform_clone ( unsigned long flags, void* stack, volatile int32_t* parent, volatile int32_t* child );

	extern "C" void platform_thread_main ( thread_start* start );

	bool path_bytes ( const wchar_t* path, char* out, int32_t room );

	inline bool failed ( long result ) {

		return result < 0 && result > -4096;

	}

	void wait_on ( volatile int32_t* word, int32_t value );

	void wait_shared ( volatile int32_t* word, int32_t value );

	void wake_all ( volatile int32_t* word );

}

#endif
