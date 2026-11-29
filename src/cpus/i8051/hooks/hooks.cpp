#include "cpus/i8051/hooks/hooks.h"
#include "cpus/i8051/table/table.h"

void cpus::i8051::put_direct ( isa::text_line& out, uint32_t address ) {

	const char* name = address >= 0x80 && address < 0x100 ? special_names [ address - 0x80 ] : nullptr;

	if ( name )
		out.put ( name );
	else
		isa::put_hex ( out, address );

}

void cpus::i8051::put_bit ( isa::text_line& out, uint32_t address ) {

	if ( address < 0x80 )
		isa::put_hex ( out, 0x20 + ( address >> 3 ) );
	else
		put_direct ( out, address & 0xF8 );

	out.put ( L'.' );
	isa::put_decimal ( out, address & 7 );

}

bool cpus::i8051::print ( const isa::description& cpu, const isa::instruction& ins, int32_t variant, int64_t value, isa::text_line& out ) {

	uint32_t address = static_cast < uint32_t > ( value ) & 0xFF;

	if ( variant == 2 )
		put_bit ( out, address );
	else
		put_direct ( out, address );

	return true;

}
