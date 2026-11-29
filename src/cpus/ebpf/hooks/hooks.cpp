#include "cpus/ebpf/hooks/hooks.h"

bool cpus::ebpf::function_hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	int64_t value = 0;
	int32_t width = 0;

	if ( !isa::field ( out, 'i', value, width ) )
		return false;

	isa::set_field ( out, 't', static_cast < int64_t > ( out.address + 8 + static_cast < uint64_t > ( isa::sign_extend ( value, 32 ) * 8 ) ), 64 );

	return true;

}

bool cpus::ebpf::classic_hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	int64_t taken = 0;
	int64_t fallen = 0;
	int32_t width = 0;

	if ( !isa::field ( out, 't', taken, width ) || !isa::field ( out, 'f', fallen, width ) )
		return false;

	uint64_t yes = out.next ( ) + static_cast < uint64_t > ( taken ) * 8;
	uint64_t no = out.next ( ) + static_cast < uint64_t > ( fallen ) * 8;

	isa::set_field ( out, 'a', static_cast < int64_t > ( yes ), 64 );
	isa::set_field ( out, 'b', static_cast < int64_t > ( no ), 64 );
	isa::aim ( out, !taken && fallen ? no : yes );

	if ( taken && fallen ) {

		out.forked = true;
		out.fallback = no;

	}

	return true;

}

size_t cpus::ebpf::big_normalize ( const isa::description& cpu, const uint8_t* bytes, size_t size, uint8_t* out, size_t room ) {

	size_t whole = size < room ? size : room;
	size_t done = 0;

	whole -= whole % 8;

	for ( size_t at = 0; at < whole; at += 8 ) {

		const uint8_t* in = bytes + at;
		uint8_t* to = out + at;

		to [ 0 ] = in [ 0 ];
		to [ 1 ] = static_cast < uint8_t > ( ( in [ 1 ] >> 4 ) | ( in [ 1 ] << 4 ) );
		to [ 2 ] = in [ 3 ];
		to [ 3 ] = in [ 2 ];
		to [ 4 ] = in [ 7 ];
		to [ 5 ] = in [ 6 ];
		to [ 6 ] = in [ 5 ];
		to [ 7 ] = in [ 4 ];
		done = at + 8;

	}

	return done;

}
