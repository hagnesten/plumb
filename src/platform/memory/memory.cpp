#include "platform/memory/memory.h"

#if defined ( _WIN32 )
#include <windows.h>
#elif defined ( __linux__ )
#include "platform/syscalls/syscalls.h"
#endif

int32_t platform::heap_class_of ( size_t size ) {

	if ( size <= 16 )
		return 0;

	if ( size <= 128 )
		return static_cast < int32_t > ( ( size + 15 ) / 16 ) - 1;

	int32_t power = 63 - __builtin_clzll ( static_cast < uint64_t > ( size - 1 ) );

	if ( power > 15 )
		return -1;

	size_t base = size_t ( 1 ) << power;
	size_t step = base / 4;
	int32_t part = static_cast < int32_t > ( ( size - base + step - 1 ) / step );

	return 8 + ( power - 7 ) * 4 + part - 1;

}

size_t platform::heap_class_size ( int32_t index ) {

	if ( index < 8 )
		return static_cast < size_t > ( index + 1 ) * 16;

	int32_t power = 7 + ( index - 8 ) / 4;
	int32_t part = ( index - 8 ) % 4 + 1;
	size_t base = size_t ( 1 ) << power;

	return base + static_cast < size_t > ( part ) * ( base / 4 );

}

void* platform::pages_allocate ( size_t size ) {

#if defined ( _WIN32 )
	return VirtualAlloc ( nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE );
#else
	long mapped = kernel::call ( kernel::MMAP, 0, static_cast < long > ( ( size + 4095 ) & ~size_t ( 4095 ) ), kernel::PROTECT_READ | kernel::PROTECT_WRITE, kernel::MAP_PRIVATE | kernel::MAP_ANONYMOUS, -1, 0 );

	return kernel::failed ( mapped ) ? nullptr : reinterpret_cast < void* > ( mapped );
#endif

}

void platform::pages_release ( void* at, size_t size ) {

	if ( !at )
		return;

#if defined ( _WIN32 )
	( void ) size;
	VirtualFree ( at, 0, MEM_RELEASE );
#else
	kernel::call ( kernel::MUNMAP, reinterpret_cast < long > ( at ), static_cast < long > ( ( size + 4095 ) & ~size_t ( 4095 ) ) );
#endif

}

bool platform::pages_protect ( void* at, size_t size, access mode ) {

#if defined ( _WIN32 )
	DWORD previous = 0;
	DWORD wanted = mode == access::READ_EXECUTE ? PAGE_EXECUTE_READ : ( mode == access::READ ? PAGE_READONLY : PAGE_READWRITE );

	return VirtualProtect ( at, size, wanted, &previous ) != FALSE;
#else
	long wanted = mode == access::READ_EXECUTE ? kernel::PROTECT_READ | kernel::PROTECT_EXECUTE : ( mode == access::READ ? kernel::PROTECT_READ : kernel::PROTECT_READ | kernel::PROTECT_WRITE );

	return !kernel::failed ( kernel::call ( kernel::MPROTECT, reinterpret_cast < long > ( at ), static_cast < long > ( ( size + 4095 ) & ~size_t ( 4095 ) ), wanted ) );
#endif

}

void platform::flush_code ( void* at, size_t size ) {

#if defined ( _WIN32 )
	FlushInstructionCache ( GetCurrentProcess ( ), at, size );
#elif defined ( __aarch64__ )
	uintptr_t start = reinterpret_cast < uintptr_t > ( at ) & ~static_cast < uintptr_t > ( 63 );
	uintptr_t end = reinterpret_cast < uintptr_t > ( at ) + size;

	for ( uintptr_t line = start; line < end; line += 64 )
		__asm__ volatile ( "dc cvau, %0" : : "r" ( line ) : "memory" );

	__asm__ volatile ( "dsb ish" : : : "memory" );

	for ( uintptr_t line = start; line < end; line += 64 )
		__asm__ volatile ( "ic ivau, %0" : : "r" ( line ) : "memory" );

	__asm__ volatile ( "dsb ish\n\tisb" : : : "memory" );
#else
	( void ) at;
	( void ) size;
#endif

}

platform::heap_class platform::heap_pools [ platform::heap_classes ];

void platform::heap_hold ( volatile int32_t* busy ) {

	while ( __atomic_exchange_n ( busy, 1, __ATOMIC_ACQUIRE ) ) {

		while ( __atomic_load_n ( busy, __ATOMIC_RELAXED ) ) {

#if defined ( __x86_64__ ) || defined ( _M_X64 ) || defined ( __i386__ ) || defined ( _M_IX86 )
			__builtin_ia32_pause ( );
#else
			__asm__ volatile ( "yield" );
#endif

		}

	}

}

void platform::heap_drop ( volatile int32_t* busy ) {

	__atomic_store_n ( busy, 0, __ATOMIC_RELEASE );

}

void* platform::pool_allocate ( size_t size, bool zero ) {

	int32_t index = heap_class_of ( size + sizeof ( heap_header ) );

	if ( index < 0 ) {

		size_t total = ( size + sizeof ( heap_header ) + 4095 ) & ~size_t ( 4095 );
		heap_header* header = static_cast < heap_header* > ( pages_allocate ( total ) );

		if ( !header )
			return nullptr;

		header->size_class = heap_large;
		header->mark = heap_mark;
		header->mapped = total;

		return header + 1;

	}

	heap_class& owner = heap_pools [ index ];
	size_t span = heap_class_size ( index );
	heap_header* header = nullptr;
	bool fresh = false;

	heap_hold ( &owner.busy );

	if ( owner.free ) {

		header = static_cast < heap_header* > ( owner.free );
		owner.free = *reinterpret_cast < void** > ( header + 1 );

	} else {

		if ( !owner.next || owner.next + span > owner.end ) {

			size_t chunk = span * 64 > 1024 * 1024 ? span * 64 : 1024 * 1024;
			uint8_t* made = static_cast < uint8_t* > ( pages_allocate ( chunk ) );

			if ( !made ) {

				heap_drop ( &owner.busy );

				return nullptr;

			}

			owner.next = made;
			owner.end = made + chunk;

		}

		header = reinterpret_cast < heap_header* > ( owner.next );
		owner.next += span;
		fresh = true;

	}

	heap_drop ( &owner.busy );

	header->size_class = static_cast < uint32_t > ( index );
	header->mark = heap_mark;
	header->mapped = 0;

	if ( zero && !fresh )
		__builtin_memset ( header + 1, 0, span - sizeof ( heap_header ) );

	return header + 1;

}

void platform::pool_release ( void* block ) {

	if ( !block )
		return;

	heap_header* header = static_cast < heap_header* > ( block ) - 1;

	if ( header->mark != heap_mark )
		return;

	if ( header->size_class == heap_large ) {

		pages_release ( header, header->mapped );

		return;

	}

	if ( header->size_class >= static_cast < uint32_t > ( heap_classes ) )
		return;

	heap_class& owner = heap_pools [ header->size_class ];

	heap_hold ( &owner.busy );
	*reinterpret_cast < void** > ( block ) = owner.free;
	owner.free = header;
	heap_drop ( &owner.busy );

}

#if defined ( _WIN32 ) && !defined ( PLUMB_POOL )

void* platform::heap_allocate ( size_t size, bool zero ) {

	return HeapAlloc ( GetProcessHeap ( ), zero ? HEAP_ZERO_MEMORY : 0, size ? size : 1 );

}

void platform::heap_release ( void* block ) {

	if ( block )
		HeapFree ( GetProcessHeap ( ), 0, block );

}

#else

void* platform::heap_allocate ( size_t size, bool zero ) {

	return pool_allocate ( size, zero );

}

void platform::heap_release ( void* block ) {

	pool_release ( block );

}

#endif
