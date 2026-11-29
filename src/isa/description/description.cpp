#include "isa/description/description.h"

int32_t isa::unit_bytes ( const description& cpu ) {

	return cpu.unit_bits >= 32 ? 4 : ( cpu.unit_bits >= 16 ? 2 : 1 );

}

uint32_t isa::read_unit ( const description& cpu, const uint8_t* bytes ) {

	int32_t size = unit_bytes ( cpu );
	uint32_t value = 0;

	for ( int32_t i = 0; i < size; i++ )
		value |= static_cast < uint32_t > ( bytes [ i ] ) << ( cpu.big ? ( size - 1 - i ) * 8 : i * 8 );

	return value;

}

const char* isa::table_name ( const description& cpu, int32_t table, int64_t index ) {

	if ( table < 0 || table >= cpu.table_count || !cpu.tables || index < 0 )
		return nullptr;

	const name_table& names = cpu.tables [ table ];

	if ( index >= names.count )
		return nullptr;

	return names.names [ index ];

}
