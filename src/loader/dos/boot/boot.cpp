#include "loader/dos/boot/boot.h"
#include "loader/dos/segments/segments.h"

const loader::boot_type loader::boot_types [ ] = {
	{ 0x01, L"FAT12" },
	{ 0x04, L"FAT16 under 32 MB" },
	{ 0x05, L"extended" },
	{ 0x06, L"FAT16" },
	{ 0x07, L"NTFS, exFAT or HPFS" },
	{ 0x0B, L"FAT32 (CHS)" },
	{ 0x0C, L"FAT32 (LBA)" },
	{ 0x0E, L"FAT16 (LBA)" },
	{ 0x0F, L"extended (LBA)" },
	{ 0x11, L"hidden FAT12" },
	{ 0x12, L"diagnostics or recovery" },
	{ 0x14, L"hidden FAT16 under 32 MB" },
	{ 0x16, L"hidden FAT16" },
	{ 0x17, L"hidden NTFS" },
	{ 0x1B, L"hidden FAT32" },
	{ 0x1C, L"hidden FAT32 (LBA)" },
	{ 0x1E, L"hidden FAT16 (LBA)" },
	{ 0x27, L"Windows recovery" },
	{ 0x42, L"Windows dynamic disk" },
	{ 0x63, L"Unix System V" },
	{ 0x82, L"Linux swap" },
	{ 0x83, L"Linux" },
	{ 0x85, L"Linux extended" },
	{ 0x8E, L"Linux LVM" },
	{ 0xA5, L"FreeBSD" },
	{ 0xA6, L"OpenBSD" },
	{ 0xA8, L"Apple UFS" },
	{ 0xA9, L"NetBSD" },
	{ 0xAF, L"Apple HFS" },
	{ 0xEE, L"GPT protective" },
	{ 0xEF, L"EFI system" },
	{ 0xFB, L"VMware VMFS" },
	{ 0xFD, L"Linux RAID" },
};

const int32_t loader::boot_type_count = static_cast < int32_t > ( sizeof ( boot_types ) / sizeof ( boot_types [ 0 ] ) );

const wchar_t* const loader::boot_images [ ] = { L".mbr", L".vbr", L".bin", L".img", L".ima", L".bs", L".boot", L".sec", L".dsk", L".flp", L".vfd" };

const int32_t loader::boot_image_count = static_cast < int32_t > ( sizeof ( boot_images ) / sizeof ( boot_images [ 0 ] ) );

const wchar_t* loader::boot_type_name ( uint8_t id ) {

	for ( int32_t i = 0; i < boot_type_count; i++ ) {

		if ( boot_types [ i ].id == id )
			return boot_types [ i ].name;

	}

	return L"unknown";

}

bool loader::boot_signed ( const binary& file ) {

	return file.size >= 512 && file.data [ 510 ] == 0x55 && file.data [ 511 ] == 0xAA;

}

bool loader::boot_named ( const binary& file ) {

	if ( file.size == 512 )
		return true;

	for ( int32_t i = 0; i < boot_image_count; i++ ) {

		if ( real_extension ( file, boot_images [ i ] ) )
			return true;

	}

	return false;

}

loader::boot_kind loader::boot_classify ( const binary& file, uint64_t& parameters_end ) {

	const uint8_t* b = file.data;
	bool jump = ( b [ 0 ] == 0xEB && b [ 2 ] == 0x90 ) || b [ 0 ] == 0xE9;
	uint16_t sector = file.read16 ( 11 );
	uint8_t cluster = b [ 13 ];

	parameters_end = 0;

	if ( jump && ( sector == 512 || sector == 1024 || sector == 2048 || sector == 4096 ) && cluster && !( cluster & ( cluster - 1 ) ) ) {

		if ( b [ 3 ] == 'N' && b [ 4 ] == 'T' && b [ 5 ] == 'F' && b [ 6 ] == 'S' ) {

			parameters_end = 0x54;

			return boot_kind::NTFS;

		}

		if ( file.read16 ( 14 ) && b [ 16 ] ) {

			if ( !file.read16 ( 22 ) && file.read32 ( 36 ) ) {

				parameters_end = 0x5A;

				return boot_kind::FAT32;

			}

			parameters_end = 0x3E;

			return boot_kind::FAT;

		}

	}

	boot_partition parts [ 4 ];

	if ( boot_read_partitions ( file, parts ) > 0 )
		return boot_kind::MASTER;

	return boot_kind::PLAIN;

}

int32_t loader::boot_read_partitions ( const binary& file, boot_partition* out ) {

	int32_t used = 0;

	for ( int32_t i = 0; i < 4; i++ ) {

		uint64_t at = 0x1BE + static_cast < uint64_t > ( i ) * 16;
		boot_partition& item = out [ i ];

		item.status = file.data [ at ];
		item.type = file.data [ at + 4 ];
		item.start = file.read32 ( at + 8 );
		item.sectors = file.read32 ( at + 12 );

		if ( item.status != 0 && item.status != 0x80 )
			return -1;

		if ( !item.type )
			continue;

		if ( !item.sectors )
			return -1;

		used++;

	}

	return used;

}

void loader::boot_label ( binary& file, const wchar_t* name, uint64_t address ) {

	symbol& item = file.labels.emplace ( );

	item.name.set ( name );
	item.address = address;
	item.type = symbol_kind::EXPORT;

}

void loader::boot_volume_notes ( binary& file, boot_kind shape ) {

	base::writer line;
	wchar_t oem [ 9 ];

	for ( int32_t i = 0; i < 8; i++ ) {

		uint8_t c = file.data [ 3 + i ];

		oem [ i ] = c >= 32 && c < 127 ? static_cast < wchar_t > ( c ) : L'.';

	}

	oem [ 8 ] = 0;
	line.add ( shape == boot_kind::NTFS ? L"NTFS" : ( shape == boot_kind::FAT32 ? L"FAT32" : L"FAT12/FAT16" ) ).add ( L" volume boot record, OEM name \"" ).add ( oem ).add ( L"\", " ).number ( file.read16 ( 11 ) ).add ( L" bytes per sector, " ).number ( file.data [ 13 ] ).add ( L" sectors per cluster, " ).number ( file.read16 ( 24 ) ).add ( L" sectors per track, " ).number ( file.read16 ( 26 ) ).add ( L" heads, " ).number ( file.read32 ( 28 ) ).add ( L" hidden sectors." );
	real_note ( file, line );

	if ( shape == boot_kind::FAT || shape == boot_kind::FAT32 ) {

		uint64_t extended = shape == boot_kind::FAT32 ? 0x40 : 0x24;
		uint32_t total = file.read16 ( 19 ) ? file.read16 ( 19 ) : file.read32 ( 32 );

		line.clear ( );
		line.add ( L"Reserved sectors " ).number ( file.read16 ( 14 ) ).add ( L", " ).number ( file.data [ 16 ] ).add ( L" FATs of " ).number ( shape == boot_kind::FAT32 ? file.read32 ( 36 ) : file.read16 ( 22 ) ).add ( L" sectors, " ).number ( total ).add ( L" sectors in all, media " ).hex ( file.data [ 21 ], 2 ).add ( L"h, drive " ).hex ( file.data [ extended ], 2 ).add ( L"h." );
		real_note ( file, line );

	}

}

void loader::boot_partition_notes ( binary& file, const boot_partition* parts ) {

	for ( int32_t i = 0; i < 4; i++ ) {

		const boot_partition& item = parts [ i ];
		base::writer line;

		line.add ( L"Partition " ).number ( i + 1 ).add ( L": " );

		if ( !item.type ) {

			line.add ( L"empty." );
			real_note ( file, line );

			continue;

		}

		line.add ( item.status == 0x80 ? L"active, " : L"" ).add ( L"type " ).hex ( item.type, 2 ).add ( L"h " ).add ( boot_type_name ( item.type ) ).add ( L", start sector " ).number ( item.start ).add ( L", " ).number ( item.sectors ).add ( L" sectors (" ).grouped ( static_cast < uint64_t > ( item.sectors ) / 2048 ).add ( L" MB)." );
		real_note ( file, line );

	}

}

bool loader::boot_parse ( binary& file ) {

	if ( !boot_signed ( file ) || !boot_named ( file ) )
		return false;

	uint64_t parameters_end = 0;
	boot_kind shape = boot_classify ( file, parameters_end );
	uint64_t o = boot_origin;

	real_start ( file, format::BOOT, 16 );
	real_paragraph ( file, 0 );
	real_section ( file, L"memory", -1, 0, o, 0, 0, kind::EMPTY );

	if ( shape == boot_kind::MASTER ) {

		boot_partition parts [ 4 ];

		boot_read_partitions ( file, parts );
		real_section ( file, L"code", -1, o, 0x1BE, 0, 0x1BE, kind::CODE );
		real_section ( file, L"partitions", -1, o + 0x1BE, 64, 0x1BE, 64, kind::DATA );

		if ( file.read32 ( 0x1B8 ) )
			boot_label ( file, L"disk_signature", o + 0x1B8 );

		for ( int32_t i = 0; i < 4; i++ ) {

			wchar_t name [ 16 ] = { L'p', L'a', L'r', L't', L'i', L't', L'i', L'o', L'n', L'_', static_cast < wchar_t > ( L'1' + i ), 0 };

			boot_label ( file, name, o + 0x1BE + static_cast < uint64_t > ( i ) * 16 );

		}

		base::writer line;

		line.add ( parts [ 0 ].type == 0xEE ? L"Protective master boot record for a GPT disk, loaded at 0000:7C00." : L"Master boot record loaded at 0000:7C00. The partition table at 0000:7DBE is shown as data." );
		real_note ( file, line );
		boot_partition_notes ( file, parts );

	} else if ( parameters_end ) {

		uint64_t lead = file.data [ 0 ] == 0xE9 ? 3 : 2;

		real_section ( file, L"jump", -1, o, 3, 0, 3, kind::CODE );
		real_section ( file, L"bpb", -1, o + 3, parameters_end - 3, 3, parameters_end - 3, kind::DATA );
		real_section ( file, L"code", -1, o + parameters_end, 510 - parameters_end, parameters_end, 510 - parameters_end, kind::CODE );
		boot_label ( file, L"oem_name", o + 3 );
		boot_label ( file, L"bpb", o + 11 );
		boot_volume_notes ( file, shape );

		if ( lead == 2 && file.data [ 1 ] + 2 < parameters_end ) {

			base::writer line;

			line.add ( L"The jump at 0000:7C00 lands inside the parameter block." );
			real_note ( file, line );

		}

	} else {

		real_section ( file, L"code", -1, o, 510, 0, 510, kind::CODE );

		base::writer line;

		line.add ( L"Boot sector loaded at 0000:7C00 by the BIOS with DL holding the boot drive." );
		real_note ( file, line );

	}

	real_section ( file, L"signature", -1, o + 510, 2, 510, 2, kind::DATA );
	boot_label ( file, L"boot_signature", o + 510 );

	if ( file.size > 512 ) {

		base::writer line;

		line.add ( L"Only the first sector is loaded; " ).grouped ( file.size - 512 ).add ( L" more bytes follow in the image." );
		real_note ( file, line );

	}

	file.entry = o;

	symbol& entry = file.functions.emplace ( );

	entry.name.set ( L"start" );
	entry.address = o;
	entry.type = symbol_kind::ENTRY;

	return true;

}
