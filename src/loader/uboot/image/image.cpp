#include "loader/uboot/image/image.h"
#include "loader/firmware/images/images.h"
#include "loader/kernel/unpack/unpack.h"
#include "base/inflate/inflate.h"
#include "base/lzma/lzma.h"

bool loader::uboot_read ( const uint8_t* data, uint64_t size, uboot_header& out ) {

	out = uboot_header ( );

	if ( size < 64 || image_big32 ( data, size, 0 ) != 0x27051956u )
		return false;

	uint8_t header [ 64 ];

	for ( int32_t i = 0; i < 64; i++ )
		header [ i ] = data [ i ];

	uint32_t stored = image_big32 ( data, size, 4 );

	header [ 4 ] = header [ 5 ] = header [ 6 ] = header [ 7 ] = 0;

	if ( base::crc32 ( header, 64 ) != stored )
		return false;

	out.stamp = image_big32 ( data, size, 8 );
	out.size = image_big32 ( data, size, 12 );
	out.load = image_big32 ( data, size, 16 );
	out.entry = image_big32 ( data, size, 20 );
	out.os = data [ 28 ];
	out.arch = data [ 29 ];
	out.kind = data [ 30 ];
	out.compression = data [ 31 ];

	int32_t n = 0;

	for ( ; n < 32 && data [ 32 + n ]; n++ )
		out.name [ n ] = static_cast < wchar_t > ( data [ 32 + n ] >= 0x20 && data [ 32 + n ] < 0x7F ? data [ 32 + n ] : '?' );

	out.name [ n ] = 0;

	return out.size <= size - 64;

}

loader::machine loader::uboot_machine ( uint8_t arch, bool& big, bool& wide ) {

	big = false;
	wide = false;

	switch ( arch ) {

		case 2: return machine::ARM;
		case 3: return machine::X86;
		case 5: big = true; return machine::MIPS;
		case 6: big = true; wide = true; return machine::MIPS;
		case 7: big = true; return machine::PPC;
		case 9: return machine::SH;
		case 10: big = true; return machine::SPARC;
		case 12: big = true; return machine::M68K;
		case 22: wide = true; return machine::ARM64;
		case 24: wide = true; return machine::X64;
		case 25: return machine::XTENSA;
		case 26: wide = true; return machine::RISCV;
		default: return machine::UNKNOWN;

	}

}

const wchar_t* loader::uboot_kind ( uint8_t kind ) {

	switch ( kind ) {

		case 1: return L"standalone program";
		case 2: return L"kernel";
		case 3: return L"ramdisk";
		case 4: return L"multi-file image";
		case 5: return L"firmware";
		case 6: return L"script";
		case 7: return L"filesystem";
		case 8: return L"flat device tree";
		default: return L"image";

	}

}

const wchar_t* loader::uboot_compression ( uint8_t compression ) {

	switch ( compression ) {

		case 0: return L"uncompressed";
		case 1: return L"gzip";
		case 2: return L"bzip2";
		case 3: return L"lzma";
		case 4: return L"lzo";
		case 5: return L"lz4";
		case 6: return L"zstd";
		default: return L"unknown compression";

	}

}

bool loader::uboot_parse ( binary& file ) {

	uboot_header header;

	if ( !uboot_read ( file.data, file.size, header ) )
		return false;

	bool big = false;
	bool wide = false;
	machine arch = uboot_machine ( header.arch, big, wide );
	uint64_t payload = 64;
	uint64_t length = header.size;
	bool unpacked = false;
	bool supported = header.compression == 0;

	if ( header.compression == 1 || header.compression == 3 ) {

		base::list < uint8_t > out;
		bool good = header.compression == 1 ? gzip_member ( file.data + 64, header.size, out ) : base::lzma_decode ( file.data + 64, header.size, out, 0x20000000ull );

		if ( good ) {

			base::list < uint8_t > combined;
			uint64_t at = ( file.size + 15 ) & ~15ull;

			combined.resize ( static_cast < size_t > ( at + out.count ( ) ) );

			for ( uint64_t i = 0; i < file.size; i++ )
				combined [ static_cast < size_t > ( i ) ] = file.data [ i ];

			for ( int32_t i = 0; i < out.count ( ); i++ )
				combined [ static_cast < size_t > ( at ) + static_cast < size_t > ( i ) ] = out [ static_cast < size_t > ( i ) ];

			file.owned = base::move ( combined );
			file.data = file.owned.data ( );
			file.size = static_cast < uint64_t > ( file.owned.count ( ) );
			payload = at;
			length = static_cast < uint64_t > ( out.count ( ) );
			unpacked = true;
			supported = true;

		}

	}

	image_reset ( file, format::UBOOT_IMAGE, supported ? arch : machine::UNKNOWN );
	file.big_layout = big;
	file.wide_layout = wide;
	file.base = header.load;
	file.entry = header.entry;
	image_section ( file, L"header", header.load >= 64 ? header.load - 64 : 0, 0, header.load >= 64 ? 64 : 0, header.load >= 64 ? 64 : 0, kind::HEADER );
	image_section ( file, L"payload", header.load, payload, length, length, header.kind == 2 || header.kind == 1 || header.kind == 5 ? kind::CODE : kind::DATA );

	if ( supported && ( header.kind == 2 || header.kind == 1 || header.kind == 5 ) && header.entry >= header.load && header.entry < header.load + length )
		image_symbol ( file, L"start", header.entry, true );

	base::writer line;

	line.add ( L"U-Boot " ).add ( uboot_kind ( header.kind ) ).add ( L" \"" ).add ( header.name ).add ( L"\", " ).add ( uboot_compression ( header.compression ) ).add ( unpacked ? L" (unpacked), load 0x" : L", load 0x" ).hex ( header.load ).add ( L", entry 0x" ).hex ( header.entry ).add ( L"." );
	file.notes.push ( base::text ( line.text ( ) ) );

	if ( !supported )
		file.notes.push ( base::text ( L"Plumb can't unpack this compression yet, so the payload shows as data." ) );

	return true;

}