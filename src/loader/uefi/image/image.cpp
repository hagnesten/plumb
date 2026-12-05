#include "loader/uefi/image/image.h"
#include "loader/firmware/images/images.h"
#include "base/strings/strings.h"

loader::machine loader::efi_machine ( uint16_t code ) {

	switch ( code ) {

		case 0x014C: return machine::X86;
		case 0x8664: return machine::X64;
		case 0xAA64: return machine::ARM64;
		case 0x01C0:
		case 0x01C2:
		case 0x01C4: return machine::ARM;
		case 0x5032:
		case 0x5064: return machine::RISCV;
		case 0x6264: return machine::LOONGARCH;
		default: return machine::UNKNOWN;

	}

}

const wchar_t* loader::efi_subsystem ( uint16_t subsystem ) {

	switch ( subsystem ) {

		case 10: return L"UEFI application";
		case 11: return L"UEFI boot service driver";
		case 12: return L"UEFI runtime driver";
		case 13: return L"UEFI ROM image";
		default: return nullptr;

	}

}

bool loader::efi_image_read ( const uint8_t* data, uint64_t size, uint64_t at, uint64_t length, bool te, efi_image& out ) {

	out = efi_image ( );

	if ( at >= size || length > size - at || length < 64 )
		return false;

	const uint8_t* p = data + at;
	uint64_t sections_at = 0;
	uint32_t count = 0;
	uint64_t adjust = 0;

	auto u16 = [ & ] ( uint64_t offset ) { return offset + 2 <= length ? static_cast < uint32_t > ( p [ offset ] ) | static_cast < uint32_t > ( p [ offset + 1 ] ) << 8 : 0u; };
	auto u32 = [ & ] ( uint64_t offset ) { return offset + 4 <= length ? static_cast < uint32_t > ( u16 ( offset ) ) | static_cast < uint32_t > ( u16 ( offset + 2 ) ) << 16 : 0u; };
	auto u64 = [ & ] ( uint64_t offset ) { return static_cast < uint64_t > ( u32 ( offset ) ) | static_cast < uint64_t > ( u32 ( offset + 4 ) ) << 32; };

	if ( te ) {

		if ( p [ 0 ] != 'V' || p [ 1 ] != 'Z' )
			return false;

		uint32_t stripped = u16 ( 6 );

		out.te = true;
		out.machine_code = static_cast < uint16_t > ( u16 ( 2 ) );
		out.subsystem = p [ 5 ];
		out.entry = u32 ( 8 );
		out.base = u64 ( 16 );
		count = p [ 4 ];
		sections_at = 40;
		adjust = 40;

		if ( stripped < 40 )
			return false;

		adjust = static_cast < uint64_t > ( stripped ) - 40;

	} else {

		if ( p [ 0 ] != 'M' || p [ 1 ] != 'Z' )
			return false;

		uint32_t pe = u32 ( 0x3C );

		if ( pe + 24 > length || u32 ( pe ) != 0x00004550u )
			return false;

		uint32_t optional = pe + 24;
		uint32_t magic = u16 ( optional );

		out.machine_code = static_cast < uint16_t > ( u16 ( pe + 4 ) );
		count = u16 ( pe + 6 );
		out.entry = u32 ( optional + 16 );
		out.base = magic == 0x20B ? u64 ( optional + 24 ) : u32 ( optional + 28 );
		out.span = u32 ( optional + 56 );
		out.subsystem = static_cast < uint16_t > ( u16 ( optional + 68 ) );
		sections_at = optional + u16 ( pe + 20 );

	}

	if ( count > 96 || sections_at + count * 40ull > length )
		return false;

	for ( uint32_t i = 0; i < count; i++ ) {

		uint64_t s = sections_at + i * 40ull;
		efi_section& made = out.sections.emplace ( );
		int32_t n = 0;

		for ( ; n < 8 && p [ s + static_cast < uint64_t > ( n ) ]; n++ )
			made.name [ n ] = static_cast < wchar_t > ( p [ s + static_cast < uint64_t > ( n ) ] );

		made.name [ n ] = 0;
		made.size = u32 ( s + 8 );
		made.address = u32 ( s + 12 );
		made.raw = u32 ( s + 16 );
		made.offset = u32 ( s + 20 );
		made.flags = u32 ( s + 36 );

		if ( te ) {

			if ( made.offset < adjust )
				made.raw = 0;
			else
				made.offset -= adjust;

		}

		if ( made.offset > length )
			made.raw = 0;
		else if ( made.raw > length - made.offset )
			made.raw = static_cast < uint32_t > ( length - made.offset );

		made.offset += at;

		uint32_t end = made.address + ( made.size > made.raw ? made.size : made.raw );

		if ( end > out.span )
			out.span = end;

	}

	out.offset = at;
	out.length = length;

	return efi_machine ( out.machine_code ) != machine::UNKNOWN;

}

uint64_t loader::efi_map_image ( binary& file, const efi_image& image, uint64_t address ) {

	const wchar_t* name = image.name.empty ( ) ? L"image" : image.name.get ( );

	for ( int32_t index = 0; index < image.sections.count ( ); index++ ) {

		const efi_section& item = image.sections [ static_cast < size_t > ( index ) ];
		base::writer label;
		bool code = ( item.flags & 0x20000000u ) != 0;
		bool write = ( item.flags & 0x80000000u ) != 0;

		label.add ( name ).add ( item.name [ 0 ] == L'.' ? L"" : L"." );

		if ( item.name [ 0 ] )
			label.add ( item.name );
		else
			label.add ( L"section" ).number ( index + 1 );

		uint64_t span = item.size > item.raw ? item.size : item.raw;

		if ( !span )
			continue;

		image_section ( file, label.text ( ), address + item.address, item.offset, span, item.raw, code ? kind::CODE : ( write ? kind::DATA : kind::CONSTANT ) );
		file.sections.back ( ).write = write;

	}

	base::writer entry;
	bool thumb = efi_machine ( image.machine_code ) == machine::ARM && ( image.entry & 1 );
	uint64_t target = address + ( image.entry & ( thumb ? ~1u : ~0u ) );

	entry.add ( name ).add ( L"_ModuleEntryPoint" );

	if ( image.entry )
		image_symbol ( file, entry.text ( ), target, false );

	if ( image.entry && thumb ) {

		mapping& mark = file.mappings.emplace ( );

		mark.address = target;
		mark.kind = 't';

	}

	return address + ( ( static_cast < uint64_t > ( image.span ) + 0xFFF ) & ~0xFFFull );

}