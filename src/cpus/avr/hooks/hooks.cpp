#include "cpus/avr/hooks/hooks.h"

bool cpus::avr::two_words ( uint32_t word ) {

	return ( word & 0xFE0Eu ) == 0x940Cu || ( word & 0xFE0Eu ) == 0x940Eu || ( word & 0xFE0Fu ) == 0x9000u || ( word & 0xFE0Fu ) == 0x9200u;

}

bool cpus::avr::skip_hook ( const isa::description& cpu, isa::instruction& out, const uint8_t* bytes, size_t size ) {

	uint64_t skipped = 2;

	if ( size >= 4 && two_words ( static_cast < uint32_t > ( bytes [ 2 ] ) | ( static_cast < uint32_t > ( bytes [ 3 ] ) << 8 ) ) )
		skipped = 4;

	isa::aim ( out, isa::wrap_target ( out, out.next ( ) + skipped ) );

	return true;

}
