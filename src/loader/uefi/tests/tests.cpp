#include "loader/uefi/tests/tests.h"
#include "loader/uefi/volume/volume.h"
#include "loader/uboot/image/image.h"
#include "loader/devicetree/fdt/fdt.h"
#include "base/lzma/lzma.h"
#include "base/inflate/inflate.h"
#include "base/strings/strings.h"

void loader::uefi_test_pe ( crash_bytes& out ) {

	out.ascii ( "MZ", false );
	out.zeros ( 0x3A );
	out.u32 ( 0x40 );
	out.ascii ( "PE", false );
	out.u16 ( 0 );
	out.u16 ( 0x8664 );
	out.u16 ( 1 );
	out.zeros ( 12 );
	out.u16 ( 0xF0 );
	out.u16 ( 0x2022 );

	uint32_t optional = out.at ( );

	out.u16 ( 0x20B );
	out.zeros ( 14 );
	out.u32 ( 0x1000 );
	out.u32 ( 0x1000 );
	out.u64 ( 0x10000 );
	out.zeros ( 0xF0 - ( out.at ( ) - optional ) );
	out.put32 ( optional + 56, 0x2000 );
	out.put32 ( optional + 60, 0x200 );
	out.put32 ( optional + 68, 11 );
	out.ascii ( ".text", false );
	out.zeros ( 3 );
	out.u32 ( 0x10 );
	out.u32 ( 0x1000 );
	out.u32 ( 0x200 );
	out.u32 ( 0x200 );
	out.zeros ( 12 );
	out.u32 ( 0x60000020 );
	out.zeros ( 0x200 - out.at ( ) );
	out.u8 ( 0xC3 );
	out.zeros ( 0x1FF );

}

void loader::uefi_test_te ( crash_bytes& out ) {

	out.ascii ( "VZ", false );
	out.u16 ( 0x8664 );
	out.u8 ( 1 );
	out.u8 ( 11 );
	out.u16 ( 0x188 );
	out.u32 ( 0x200 );
	out.u32 ( 0x200 );
	out.u64 ( 0xFFFC0000ull );
	out.zeros ( 16 );
	out.ascii ( ".text", false );
	out.zeros ( 3 );
	out.u32 ( 0x20 );
	out.u32 ( 0x200 );
	out.u32 ( 0x20 );
	out.u32 ( 0x200 );
	out.zeros ( 12 );
	out.u32 ( 0x60000020 );
	out.zeros ( 0xA0 - out.at ( ) );
	out.u8 ( 0x90 );
	out.u8 ( 0xC3 );
	out.zeros ( 0x1E );

}

void loader::uefi_test_section ( crash_bytes& out, uint8_t type, const crash_bytes& body ) {

	out.align ( 4 );

	uint32_t span = 4 + static_cast < uint32_t > ( body.bytes.size ( ) );

	out.u8 ( span & 0xFF );
	out.u8 ( ( span >> 8 ) & 0xFF );
	out.u8 ( ( span >> 16 ) & 0xFF );
	out.u8 ( type );
	out.raw ( body.bytes.data ( ), body.bytes.size ( ) );

}

void loader::uefi_test_ui ( crash_bytes& out, const char* name ) {

	crash_bytes body;

	for ( int32_t i = 0; name [ i ]; i++ )
		body.u16 ( static_cast < uint8_t > ( name [ i ] ) );

	body.u16 ( 0 );
	uefi_test_section ( out, 0x15, body );

}

void loader::uefi_test_volume ( crash_bytes& out ) {

	crash_bytes pe;
	crash_bytes te;
	crash_bytes first;
	crash_bytes inner;
	crash_bytes wrapped;
	crash_bytes second;

	uefi_test_pe ( pe );
	uefi_test_te ( te );
	uefi_test_section ( first, 0x10, pe );
	uefi_test_ui ( first, "Demo" );
	uefi_test_section ( inner, 0x12, te );
	uefi_test_ui ( inner, "Tiny" );
	wrapped.u32 ( inner.bytes.size ( ) );
	wrapped.u8 ( 0 );
	wrapped.raw ( inner.bytes.data ( ), inner.bytes.size ( ) );
	uefi_test_section ( second, 0x01, wrapped );

	out.zeros ( 16 );
	out.u32 ( 0x8C8CE578 );
	out.u16 ( 0x8A3D );
	out.u16 ( 0x4F1C );
	out.u8 ( 0x99 );
	out.u8 ( 0x35 );
	out.u8 ( 0x89 );
	out.u8 ( 0x61 );
	out.u8 ( 0x85 );
	out.u8 ( 0xC3 );
	out.u8 ( 0x2D );
	out.u8 ( 0xD3 );
	out.u64 ( 0 );
	out.ascii ( "_FVH", false );
	out.u32 ( 0x0004FEFF );
	out.u16 ( 0x48 );
	out.u16 ( 0 );
	out.u16 ( 0 );
	out.u8 ( 0 );
	out.u8 ( 2 );
	out.u32 ( 1 );
	out.u32 ( 0x10000 );
	out.u32 ( 0 );
	out.u32 ( 0 );

	const crash_bytes* bodies [ 2 ] = { &first, &second };
	const uint8_t types [ 2 ] = { 0x07, 0x09 };

	for ( int32_t f = 0; f < 2; f++ ) {

		out.align ( 8 );

		uint32_t span = 24 + static_cast < uint32_t > ( bodies [ f ]->bytes.size ( ) );

		for ( int32_t g = 0; g < 16; g++ )
			out.u8 ( 0x10 * f + g );

		out.u16 ( 0xAA55 );
		out.u8 ( types [ f ] );
		out.u8 ( 0 );
		out.u8 ( span & 0xFF );
		out.u8 ( ( span >> 8 ) & 0xFF );
		out.u8 ( ( span >> 16 ) & 0xFF );
		out.u8 ( 0xF8 );
		out.raw ( bodies [ f ]->bytes.data ( ), bodies [ f ]->bytes.size ( ) );

	}

	out.align ( 8 );

	while ( out.at ( ) < 0x2000 )
		out.u8 ( 0xFF );

	out.put64 ( 0x20, out.bytes.size ( ) );

	uint32_t sum = 0;

	for ( uint32_t k = 0; k < 0x48; k += 2 )
		sum += out.bytes [ k ] | static_cast < uint32_t > ( out.bytes [ k + 1 ] ) << 8;

	uint32_t fix = ( 0x10000 - ( sum & 0xFFFF ) ) & 0xFFFF;

	out.bytes [ 0x32 ] = static_cast < uint8_t > ( fix & 0xFF );
	out.bytes [ 0x33 ] = static_cast < uint8_t > ( fix >> 8 );

}

void loader::uefi_test_uboot ( crash_bytes& out ) {

	uint8_t payload [ 16 ] = { 0x00, 0x00, 0xA0, 0xE1, 0x1E, 0xFF, 0x2F, 0xE1, 0x00, 0x00, 0xA0, 0xE1, 0x1E, 0xFF, 0x2F, 0xE1 };

	out.big = true;
	out.u32 ( 0x27051956 );
	out.u32 ( 0 );
	out.u32 ( 0 );
	out.u32 ( 16 );
	out.u32 ( 0x8000 );
	out.u32 ( 0x8000 );
	out.u32 ( base::crc32 ( payload, 16 ) );
	out.u8 ( 5 );
	out.u8 ( 2 );
	out.u8 ( 2 );
	out.u8 ( 0 );
	out.ascii ( "Plumb kernel", false );
	out.zeros ( 64 - out.at ( ) );
	out.put32 ( 4, base::crc32 ( out.bytes.data ( ), 64 ) );
	out.raw ( payload, 16 );

}

void loader::uefi_test_fdt ( crash_bytes& out ) {

	crash_bytes body;
	crash_bytes strings;

	body.big = true;
	strings.ascii ( "model", true );
	strings.ascii ( "compatible", true );
	strings.ascii ( "reg", true );

	body.u32 ( 1 );
	body.u32 ( 0 );
	body.u32 ( 3 );
	body.u32 ( 12 );
	body.u32 ( 0 );
	body.ascii ( "Plumb Board", true );
	body.align ( 4 );
	body.u32 ( 3 );
	body.u32 ( 23 );
	body.u32 ( 6 );
	body.ascii ( "plumb,board", true );
	body.ascii ( "plumb,base", true );
	body.align ( 4 );
	body.u32 ( 1 );
	body.ascii ( "cpus", true );
	body.align ( 4 );
	body.u32 ( 1 );
	body.ascii ( "cpu@0", true );
	body.align ( 4 );
	body.u32 ( 3 );
	body.u32 ( 4 );
	body.u32 ( 17 );
	body.u32 ( 0 );
	body.u32 ( 2 );
	body.u32 ( 2 );
	body.u32 ( 2 );
	body.u32 ( 9 );

	uint32_t structure = 40 + 16;
	uint32_t strings_at = structure + static_cast < uint32_t > ( body.bytes.size ( ) );
	uint32_t total = strings_at + static_cast < uint32_t > ( strings.bytes.size ( ) );

	out.big = true;
	out.u32 ( 0xD00DFEED );
	out.u32 ( total );
	out.u32 ( structure );
	out.u32 ( strings_at );
	out.u32 ( 40 );
	out.u32 ( 17 );
	out.u32 ( 16 );
	out.u32 ( 0 );
	out.u32 ( static_cast < uint32_t > ( strings.bytes.size ( ) ) );
	out.u32 ( static_cast < uint32_t > ( body.bytes.size ( ) ) );
	out.zeros ( 16 );
	out.raw ( body.bytes.data ( ), body.bytes.size ( ) );
	out.raw ( strings.bytes.data ( ), strings.bytes.size ( ) );

}

void loader::uefi_test_lzma ( crash_report& report ) {

	static const uint8_t first [ 51 ] = { 0x5D, 0x00, 0x00, 0x01, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x34, 0x19, 0x49, 0xEE, 0x8D, 0xE9, 0x56, 0x0C, 0x61, 0x2A, 0x6F, 0x6B, 0xD3, 0x0A, 0xD6, 0x2B, 0x3F, 0xE8, 0x0D, 0x01, 0xF5, 0x95, 0xA0, 0x09, 0x30, 0x18, 0x18, 0xE1, 0x8E, 0x36, 0x8B, 0x63, 0xFF, 0xEE, 0x36, 0x80, 0x00 };
	static const char expected [ ] = "hello hello hello hello world, hello lzma stream!";
	base::list < uint8_t > out;

	bool same = base::lzma_decode ( first, sizeof ( first ), out, 1 << 20 ) && out.count ( ) == 49;

	for ( int32_t i = 0; same && i < 49; i++ )
		same = out [ static_cast < size_t > ( i ) ] == static_cast < uint8_t > ( expected [ i ] );

	report.check ( same, L"lzma with an end marker" );

	uint8_t sized [ 51 ];

	for ( int32_t i = 0; i < 51; i++ )
		sized [ i ] = first [ i ];

	sized [ 5 ] = 49;

	for ( int32_t i = 6; i < 13; i++ )
		sized [ i ] = 0;

	report.check ( base::lzma_decode ( sized, sizeof ( sized ), out, 1 << 20 ) && out.count ( ) == 49 && out [ 48 ] == '!', L"lzma with a known size" );

	uint8_t broken [ 51 ];

	for ( int32_t i = 0; i < 51; i++ )
		broken [ i ] = first [ i ];

	broken [ 30 ] ^= 0x55;
	out.clear ( );

	bool rejected = !base::lzma_decode ( broken, sizeof ( broken ), out, 1 << 20 ) || out.count ( ) != 49;

	report.check ( rejected, L"lzma damage noticed" );

}

void loader::uefi_test_images ( crash_report& report ) {

	crash_bytes pe;
	crash_bytes te;
	efi_image image;

	uefi_test_pe ( pe );
	uefi_test_te ( te );

	report.check ( efi_image_read ( pe.bytes.data ( ), pe.bytes.size ( ), 0, pe.bytes.size ( ), false, image ) && image.base == 0x10000 && image.entry == 0x1000 && image.subsystem == 11 && image.sections.count ( ) == 1 && image.sections [ 0 ].offset == 0x200, L"pe image header" );
	report.check ( efi_image_read ( te.bytes.data ( ), te.bytes.size ( ), 0, te.bytes.size ( ), true, image ) && image.base == 0xFFFC0000ull && image.entry == 0x200 && image.sections [ 0 ].offset == 0xA0, L"te image header" );

	crash_bytes volume;
	fv_walk walk;

	uefi_test_volume ( volume );
	report.check ( fv_scan ( volume.bytes.data ( ), volume.bytes.size ( ), walk ) && walk.volumes == 1 && walk.files == 2, L"firmware volume files" );
	report.check ( walk.images.count ( ) == 2 && base::same_text ( walk.images [ 0 ].name.get ( ), L"Demo" ) && base::same_text ( walk.images [ 1 ].name.get ( ), L"Tiny" ) && walk.images [ 1 ].te, L"firmware volume sections and names" );

	binary file;
	base::writer problem;

	file.open_memory ( volume.bytes.data ( ), volume.bytes.size ( ), L"volume", problem );

	bool mapped = file.type == format::UEFI_VOLUME && file.arch == machine::X64 && file.functions.count ( ) == 2;
	bool entries = mapped && file.functions [ 0 ].address == 0x11000 && base::same_text ( file.functions [ 0 ].name.get ( ), L"Demo_ModuleEntryPoint" ) && file.functions [ 1 ].address == 0xFFFC0200ull;

	report.check ( mapped && entries, L"volume images mapped at their bases" );

	volume.bytes [ 0x40 ] ^= 1;
	walk = fv_walk ( );
	report.check ( !fv_scan ( volume.bytes.data ( ), volume.bytes.size ( ), walk ), L"volume checksum checked" );

}

void loader::uefi_test_boot ( crash_report& report ) {

	crash_bytes image;
	uboot_header header;

	uefi_test_uboot ( image );
	report.check ( uboot_read ( image.bytes.data ( ), image.bytes.size ( ), header ) && header.load == 0x8000 && header.arch == 2 && base::same_text ( header.name, L"Plumb kernel" ), L"uboot header" );

	binary file;
	base::writer problem;

	file.open_memory ( image.bytes.data ( ), image.bytes.size ( ), L"uimage", problem );
	report.check ( file.type == format::UBOOT_IMAGE && file.arch == machine::ARM && file.functions.count ( ) == 1 && file.functions [ 0 ].address == 0x8000, L"uboot payload mapped" );

	image.bytes [ 40 ] ^= 1;
	report.check ( !uboot_read ( image.bytes.data ( ), image.bytes.size ( ), header ), L"uboot header crc" );

	crash_bytes tree;
	fdt_info info;
	fdt_tree walked;
	wchar_t text [ 128 ];

	uefi_test_fdt ( tree );

	bool parsed = fdt_header ( tree.bytes.data ( ), tree.bytes.size ( ), info ) && fdt_walk ( tree.bytes.data ( ), tree.bytes.size ( ), info, walked );

	report.check ( parsed && walked.nodes.count ( ) == 3 && base::same_text ( walked.nodes [ 2 ].get ( ), L"/cpus/cpu@0" ) && walked.properties.count ( ) == 3, L"device tree nodes" );
	report.check ( fdt_text ( tree.bytes.data ( ), tree.bytes.size ( ), fdt_find ( walked, L"/", L"compatible" ), text, 128 ) && base::same_text ( text, L"plumb,board, plumb,base" ), L"device tree string lists" );

	binary dtb;

	dtb.open_memory ( tree.bytes.data ( ), tree.bytes.size ( ), L"dtb", problem );
	report.check ( dtb.type == format::DEVICE_TREE && dtb.labels.count ( ) == 6 && !dtb.notes.empty ( ) && base::contains_folded ( dtb.notes [ 0 ].get ( ), L"Plumb Board" ), L"device tree loaded" );

}

int32_t loader::uefi_self_test ( wchar_t* report, int32_t room ) {

	crash_report out;

	out.out = report;
	out.room = room;
	out.suite = L"firmware";

	if ( report && room > 0 )
		report [ 0 ] = 0;

	uefi_test_lzma ( out );
	uefi_test_images ( out );
	uefi_test_boot ( out );
	out.finish ( );

	return out.failures;

}