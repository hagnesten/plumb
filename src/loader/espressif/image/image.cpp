#include "loader/espressif/image/image.h"
#include "loader/firmware/images/images.h"

bool loader::esp_address ( uint32_t address ) {

	return ( address >= 0x3C000000 && address < 0x3E000000 ) || ( address >= 0x3F000000 && address < 0x40000000 ) || ( address >= 0x40000000 && address < 0x40900000 ) || ( address >= 0x42000000 && address < 0x44000000 ) || ( address >= 0x50000000 && address < 0x50100000 ) || ( address >= 0x60000000 && address < 0x60100000 );

}

bool loader::esp_code ( uint32_t address ) {

	return ( address >= 0x40000000 && address < 0x40900000 ) || ( address >= 0x42000000 && address < 0x44000000 );

}

bool loader::esp_walk ( const uint8_t* data, uint64_t size, uint64_t start, uint32_t count ) {

	uint64_t at = start;

	for ( uint32_t i = 0; i < count; i++ ) {

		if ( at + 8 > size )
			return false;

		uint32_t address = image_little32 ( data, size, at );
		uint32_t length = image_little32 ( data, size, at + 4 );

		if ( !esp_address ( address ) || !length || ( length & 3 ) || at + 8 + length > size )
			return false;

		at += 8 + length;

	}

	return true;

}

bool loader::esp_risc ( uint32_t chip ) {

	return chip == 5 || chip == 0xC || chip == 0xD || chip == 0x10 || chip == 0x12 || chip == 0x14 || chip == 0x17;

}

bool loader::esp_parse ( binary& file ) {

	const uint8_t* data = file.data;
	uint64_t size = file.size;

	if ( size < 32 || data [ 0 ] != 0xE9 )
		return false;

	uint32_t count = data [ 1 ];
	uint32_t entry = image_little32 ( data, size, 4 );
	uint32_t chip = image_big16 ( data, size, 12 );

	chip = ( ( chip & 0xFF ) << 8 ) | ( chip >> 8 );

	if ( !count || count > esp_segment_limit || !esp_code ( entry ) )
		return false;

	bool extended = chip < 0x20 && esp_walk ( data, size, 24, count );
	bool compact = !extended && esp_walk ( data, size, 8, count );

	if ( !extended && !compact )
		return false;

	machine arch = extended && esp_risc ( chip ) ? machine::RISCV : machine::XTENSA;

	image_reset ( file, format::ESP_IMAGE, arch );
	image_section ( file, L"ESP", 0, 0, 0, 0, kind::HEADER );

	uint64_t at = extended ? 24 : 8;

	for ( uint32_t i = 0; i < count; i++ ) {

		uint32_t address = image_little32 ( data, size, at );
		uint32_t length = image_little32 ( data, size, at + 4 );
		base::writer name;

		name.add ( esp_code ( address ) ? L"iram_" : L"dram_" ).number ( static_cast < int64_t > ( i ) );
		image_section ( file, name.text ( ), address, at + 8, length, length, esp_code ( address ) ? kind::CODE : kind::DATA );
		at += 8 + length;

	}

	file.entry = entry;
	image_symbol ( file, L"call_start_cpu0", entry, true );

	return true;

}
