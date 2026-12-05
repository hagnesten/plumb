#include "loader/firmware/images/images.h"
#include "loader/amiga/hunk/hunk.h"
#include "loader/atari/prg/prg.h"
#include "loader/sega/genesis/genesis.h"
#include "loader/espressif/image/image.h"
#include "loader/crash/image/image.h"
#include "loader/uefi/volume/volume.h"
#include "loader/uboot/image/image.h"
#include "loader/devicetree/fdt/fdt.h"

bool loader::firmware_parse ( binary& file ) {

	return hunk_parse ( file ) || prg_parse ( file ) || esp_parse ( file ) || genesis_parse ( file ) || uefi_te_parse ( file ) || uboot_parse ( file ) || fdt_parse ( file ) || uefi_volume_parse ( file );

}

bool loader::firmware_format ( format type ) {

	return type == format::AMIGA_HUNK || type == format::ATARI_PRG || type == format::GENESIS || type == format::ESP_IMAGE || type == format::UEFI_TE || type == format::UEFI_VOLUME || type == format::UBOOT_IMAGE || type == format::DEVICE_TREE;

}

uint32_t loader::image_big32 ( const uint8_t* data, uint64_t size, uint64_t at ) {

	if ( at + 4 > size )
		return 0;

	return ( static_cast < uint32_t > ( data [ at ] ) << 24 ) | ( static_cast < uint32_t > ( data [ at + 1 ] ) << 16 ) | ( static_cast < uint32_t > ( data [ at + 2 ] ) << 8 ) | data [ at + 3 ];

}

uint32_t loader::image_big16 ( const uint8_t* data, uint64_t size, uint64_t at ) {

	if ( at + 2 > size )
		return 0;

	return ( static_cast < uint32_t > ( data [ at ] ) << 8 ) | data [ at + 1 ];

}

uint32_t loader::image_little32 ( const uint8_t* data, uint64_t size, uint64_t at ) {

	if ( at + 4 > size )
		return 0;

	return static_cast < uint32_t > ( data [ at ] ) | ( static_cast < uint32_t > ( data [ at + 1 ] ) << 8 ) | ( static_cast < uint32_t > ( data [ at + 2 ] ) << 16 ) | ( static_cast < uint32_t > ( data [ at + 3 ] ) << 24 );

}

void loader::image_section ( binary& file, const wchar_t* name, uint64_t address, uint64_t offset, uint64_t size, uint64_t raw, kind type ) {

	section& item = file.sections.emplace ( );

	crash_section_name ( item, name );
	item.address = address;
	item.offset = offset;
	item.size = size;
	item.raw = raw;
	item.type = type;
	item.read = true;
	item.write = type != kind::CODE && type != kind::HEADER;
	item.execute = type == kind::CODE;

}

void loader::image_symbol ( binary& file, const wchar_t* name, uint64_t address, bool entry ) {

	for ( const symbol& existing : file.functions ) {

		if ( existing.address == address )
			return;

	}

	symbol& item = file.functions.emplace ( );

	item.name.set ( name );
	item.address = address;
	item.type = entry ? symbol_kind::ENTRY : symbol_kind::EXPORT;

}

void loader::image_reset ( binary& file, format type, machine arch ) {

	file.sections.clear ( );
	file.functions.clear ( );
	file.labels.clear ( );
	file.type = type;
	file.arch = arch;
	file.base = 0;
	file.entry = 0;

}