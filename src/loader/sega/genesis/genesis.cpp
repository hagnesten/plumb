#include "loader/sega/genesis/genesis.h"
#include "loader/firmware/images/images.h"

const wchar_t* const loader::genesis_vectors [ 64 ] = {
	nullptr, L"reset", L"bus_error", L"address_error", L"illegal_instruction", L"zero_divide", L"chk_exception", L"trapv_exception",
	L"privilege_violation", L"trace", L"line_a", L"line_f", nullptr, nullptr, L"format_error", L"uninitialized_interrupt",
	nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
	L"spurious_interrupt", L"irq1", L"external_interrupt", L"irq3", L"hblank_interrupt", L"irq5", L"vblank_interrupt", L"irq7",
	L"trap_0", L"trap_1", L"trap_2", L"trap_3", L"trap_4", L"trap_5", L"trap_6", L"trap_7",
	L"trap_8", L"trap_9", L"trap_10", L"trap_11", L"trap_12", L"trap_13", L"trap_14", L"trap_15",
	nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
	nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
};

bool loader::genesis_header ( const uint8_t* data, uint64_t size ) {

	if ( size < 0x200 || size > 0x1000000 )
		return false;

	bool sega = data [ 0x100 ] == 'S' && data [ 0x101 ] == 'E' && data [ 0x102 ] == 'G' && data [ 0x103 ] == 'A';
	bool spaced = data [ 0x101 ] == 'S' && data [ 0x102 ] == 'E' && data [ 0x103 ] == 'G' && data [ 0x104 ] == 'A';

	if ( !sega && !spaced )
		return false;

	uint32_t reset = image_big32 ( data, size, 4 );

	return reset >= 0x200 && reset < size && !( reset & 1 );

}

bool loader::genesis_parse ( binary& file ) {

	const uint8_t* data = file.data;
	uint64_t size = file.size;

	if ( !genesis_header ( data, size ) )
		return false;

	image_reset ( file, format::GENESIS, machine::M68K );
	file.code_bits = 1;
	file.base = 0;
	file.entry = image_big32 ( data, size, 4 );

	image_section ( file, L"ROM", 0, 0, 0, 0, kind::HEADER );
	image_section ( file, L"vectors", 0, 0, 0x100, 0x100, kind::CONSTANT );
	image_section ( file, L"header", 0x100, 0x100, 0x100, 0x100, kind::CONSTANT );
	image_section ( file, L"rom", 0x200, 0x200, size - 0x200, size - 0x200, kind::CODE );
	image_section ( file, L"z80", 0xA00000, 0, 0x10000, 0, kind::EMPTY );
	image_section ( file, L"io", 0xA10000, 0, 0x10000, 0, kind::EMPTY );
	image_section ( file, L"vdp", 0xC00000, 0, 0x20, 0, kind::EMPTY );
	image_section ( file, L"ram", 0xFF0000, 0, 0x10000, 0, kind::EMPTY );
	image_symbol ( file, L"reset", file.entry, true );

	for ( int32_t v = 2; v < 64; v++ ) {

		uint32_t target = image_big32 ( data, size, static_cast < uint64_t > ( v ) * 4 );

		if ( !genesis_vectors [ v ] || target < 0x200 || target >= size || ( target & 1 ) )
			continue;

		image_symbol ( file, genesis_vectors [ v ], target, false );

	}

	return true;

}
