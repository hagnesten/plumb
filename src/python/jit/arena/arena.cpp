#include "python/jit/arena/arena.h"
#include "platform/memory/memory.h"

python::jit_arena::~jit_arena ( ) {

	release ( );

}

void* python::jit_arena::place ( const uint8_t* bytes, int32_t size ) {

	size_t wanted = ( static_cast < size_t > ( size ) + 15 ) & ~static_cast < size_t > ( 15 );
	arena_block* home = nullptr;

	if ( !blocks.empty ( ) && blocks.back ( ).size - blocks.back ( ).used >= wanted )
		home = &blocks.back ( );

	if ( !home ) {

		size_t room = 64 * 1024;

		while ( room < wanted )
			room *= 2;

		void* made = platform::pages_allocate ( room );

		if ( !made )
			return nullptr;

		arena_block& fresh = blocks.emplace ( );

		fresh.start = static_cast < uint8_t* > ( made );
		fresh.size = room;
		home = &fresh;

	} else if ( !platform::pages_protect ( home->start, home->size, platform::access::READ_WRITE ) )
		return nullptr;

	uint8_t* target = home->start + home->used;

	for ( int32_t i = 0; i < size; i++ )
		target [ i ] = bytes [ i ];

	home->used += wanted;

	if ( !platform::pages_protect ( home->start, home->size, platform::access::READ_EXECUTE ) )
		return nullptr;

	platform::flush_code ( home->start, home->size );

	return target;

}

void python::jit_arena::release ( ) {

	for ( const arena_block& item : blocks )
		platform::pages_release ( item.start, item.size );

	blocks.clear ( );

}

size_t python::jit_arena::total ( ) const {

	size_t sum = 0;

	for ( const arena_block& item : blocks )
		sum += item.used;

	return sum;

}
