#include "cpus/pic/hooks/hooks.h"
#include "cpus/pic/table/table.h"

bool cpus::pic::hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	int64_t value = 0;
	int32_t width = 0;

	if ( out.control == isa::flow::BRANCH ) {

		isa::aim ( out, out.address + 4 );

		return true;

	}

	if ( !isa::field ( out, 'k', value, width ) )
		return false;

	uint64_t word = ( ( out.address >> 1 ) & ~0x7FFull ) | static_cast < uint64_t > ( value );

	isa::set_field ( out, 't', static_cast < int64_t > ( ( word << 1 ) & 0xFFFF ), 64 );

	return true;

}

bool cpus::pic::print ( const isa::description& cpu, const isa::instruction& ins, int32_t variant, int64_t value, isa::text_line& out ) {

	if ( value >= 0 && value < 12 ) {

		out.put ( registers [ value ] );

		return true;

	}

	return false;

}

void cpus::pic::track ( const isa::description& cpu, const isa::instruction& ins, isa::tracked& state, isa::insight& out ) {

	uint32_t word = ins.units [ 0 ] & 0x3FFF;

	if ( word == 0x000B || word == 0x0782 )
		isa::table_at ( out, ins.next ( ), 2, 0, isa::STUB_TABLE );

}