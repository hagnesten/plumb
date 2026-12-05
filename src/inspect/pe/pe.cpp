#include "inspect/pe/pe.h"
#include "inspect/entropy/entropy.h"
#include "inspect/der/der.h"
#include "loader/pe_resources/pe_resources.h"

bool inspect::open_image ( const byte_view& view, pe_image& out ) {

	if ( u16 ( view, 0 ) != 0x5A4D )
		return false;

	uint32_t pe = u32 ( view, 0x3C );

	if ( !in_range ( view, pe, 24 ) || u32 ( view, pe ) != 0x00004550 )
		return false;

	out.view = view;
	out.pe = pe;
	out.machine = u16 ( view, pe + 4 );
	out.sections = u16 ( view, pe + 6 );
	out.optional_size = u16 ( view, pe + 20 );
	out.optional = pe + 24;
	out.sections_at = out.optional + out.optional_size;

	uint16_t magic = u16 ( view, out.optional );

	if ( magic != 0x10B && magic != 0x20B )
		return false;

	if ( !in_range ( view, out.optional, out.optional_size ) || !in_range ( view, out.sections_at, static_cast < uint64_t > ( out.sections ) * 40 ) )
		return false;

	out.plus = magic == 0x20B;
	out.image_base = out.plus ? u64 ( view, out.optional + 24 ) : u32 ( view, out.optional + 28 );
	out.directories_at = out.optional + ( out.plus ? 112 : 96 );
	out.directory_count = u32 ( view, out.optional + ( out.plus ? 108 : 92 ) );

	if ( out.directory_count > 16 )
		out.directory_count = 16;

	return true;

}

bool inspect::image_offset ( const pe_image& image, uint32_t rva, uint64_t& offset ) {

	for ( int32_t i = 0; i < image.sections; i++ ) {

		uint64_t at = image.sections_at + static_cast < uint64_t > ( i ) * 40;
		uint32_t size = u32 ( image.view, at + 8 );
		uint32_t address = u32 ( image.view, at + 12 );
		uint32_t raw = u32 ( image.view, at + 16 );
		uint32_t pointer = u32 ( image.view, at + 20 );
		uint32_t span = size > raw ? size : raw;

		if ( rva >= address && rva - address < span ) {

			if ( rva - address >= raw )
				return false;

			offset = static_cast < uint64_t > ( pointer & ~0x1FFu ) + ( rva - address );

			return offset < image.view.size;

		}

	}

	uint32_t headers = u32 ( image.view, image.optional + 60 );

	if ( rva < headers && rva < image.view.size ) {

		offset = rva;

		return true;

	}

	return false;

}

uint32_t inspect::directory_rva ( const pe_image& image, int32_t index, uint32_t* size ) {

	if ( index < 0 || static_cast < uint32_t > ( index ) >= image.directory_count ) {

		if ( size )
			*size = 0;

		return 0;

	}

	uint64_t at = image.directories_at + static_cast < uint64_t > ( index ) * 8;

	if ( size )
		*size = u32 ( image.view, at + 4 );

	return u32 ( image.view, at );

}

bool inspect::read_rich ( const pe_image& image, rich_header& out ) {

	const byte_view& view = image.view;
	uint32_t limit = image.pe < view.size ? image.pe : static_cast < uint32_t > ( view.size );
	uint32_t rich = 0;

	for ( uint32_t at = 0x80; at + 8 <= limit; at += 4 ) {

		if ( u32 ( view, at ) == 0x68636952 ) {

			rich = at;

			break;

		}

	}

	if ( !rich )
		return false;

	uint32_t key = u32 ( view, rich + 4 );
	uint32_t start = 0;

	for ( uint32_t at = rich; at >= 0x80; at -= 4 ) {

		if ( ( u32 ( view, at ) ^ key ) == 0x536E6144 ) {

			start = at;

			break;

		}

	}

	if ( !start )
		return false;

	out.offset = start;
	out.end = rich + 8;
	out.key = key;
	out.entries.clear ( );

	for ( uint32_t at = start + 16; at + 8 <= rich; at += 8 ) {

		uint32_t id = u32 ( view, at ) ^ key;
		uint32_t count = u32 ( view, at + 4 ) ^ key;
		rich_entry& entry = out.entries.emplace ( );

		entry.product = static_cast < uint16_t > ( id >> 16 );
		entry.build = static_cast < uint16_t > ( id & 0xFFFF );
		entry.count = count;

	}

	uint32_t sum = start;

	for ( uint32_t i = 0; i < start; i++ ) {

		if ( i >= 0x3C && i < 0x40 )
			continue;

		uint32_t b = u8 ( view, i );
		uint32_t shift = i & 31;

		sum += shift ? ( b << shift ) | ( b >> ( 32 - shift ) ) : b;

	}

	for ( const rich_entry& entry : out.entries ) {

		uint32_t id = ( static_cast < uint32_t > ( entry.product ) << 16 ) | entry.build;
		uint32_t shift = entry.count & 31;

		sum += shift ? ( id << shift ) | ( id >> ( 32 - shift ) ) : id;

	}

	out.computed = sum;

	return true;

}

const wchar_t* inspect::rich_product ( uint16_t product ) {

	switch ( product ) {

		case 0x0000: return L"Unmarked objects";
		case 0x0001: return L"Imports";
		case 0x0002: return L"Linker 5.10";
		case 0x0004: return L"Linker 6.00";
		case 0x0006: return L"Resource compiler 5";
		case 0x000A: return L"C 12 (VC6)";
		case 0x000B: return L"C++ 12 (VC6)";
		case 0x0013: return L"Linker 6.12";
		case 0x005A: return L"Linker 7.10";
		case 0x005D: return L"C 13.10";
		case 0x005E: return L"C++ 13.10";
		case 0x0078: return L"Linker 8.00";
		case 0x006D: return L"C 14 (VS2005)";
		case 0x006E: return L"C++ 14 (VS2005)";
		case 0x0083: return L"C 15 (VS2008)";
		case 0x0084: return L"C++ 15 (VS2008)";
		case 0x0091: return L"Linker 9.00";
		case 0x0092: return L"Export 9";
		case 0x0093: return L"Implib 9";
		case 0x0094: return L"Resource converter 9";
		case 0x0095: return L"MASM 9";
		case 0x009A: return L"Resource converter 10";
		case 0x009B: return L"Export 10";
		case 0x009C: return L"Implib 10";
		case 0x009D: return L"Linker 10";
		case 0x009E: return L"MASM 10";
		case 0x00AA: return L"C 16 (VS2010)";
		case 0x00AB: return L"C++ 16 (VS2010)";
		case 0x00C7: return L"Resource converter 11";
		case 0x00C8: return L"Export 11";
		case 0x00C9: return L"Implib 11";
		case 0x00CA: return L"Linker 11";
		case 0x00CB: return L"MASM 11";
		case 0x00CC: return L"C 17 (VS2012)";
		case 0x00CD: return L"C++ 17 (VS2012)";
		case 0x00D9: return L"Resource converter 12";
		case 0x00DA: return L"Export 12";
		case 0x00DB: return L"Implib 12";
		case 0x00DC: return L"Linker 12";
		case 0x00DD: return L"MASM 12";
		case 0x00DE: return L"C 18 (VS2013)";
		case 0x00DF: return L"C++ 18 (VS2013)";
		case 0x00FD: return L"Alias objects 14";
		case 0x00FE: return L"PGO data converter 14";
		case 0x00FF: return L"Resource converter 14";
		case 0x0100: return L"Export 14";
		case 0x0101: return L"Implib 14";
		case 0x0102: return L"Linker 14";
		case 0x0103: return L"MASM 14";
		case 0x0104: return L"C 19";
		case 0x0105: return L"C++ 19";
		case 0x0106: return L"C 19 (CIL)";
		case 0x0107: return L"C++ 19 (CIL)";
		case 0x0108: return L"C 19 (LTCG)";
		case 0x0109: return L"C++ 19 (LTCG)";
		case 0x010A: return L"MSIL 19 (LTCG)";
		case 0x010B: return L"C 19 (PGO instrument)";
		case 0x010C: return L"C++ 19 (PGO instrument)";
		case 0x010D: return L"C 19 (PGO optimize)";
		case 0x010E: return L"C++ 19 (PGO optimize)";
		default: return nullptr;

	}

}

const wchar_t* inspect::rich_studio ( uint16_t product, uint16_t build ) {

	if ( product >= 0x00FD && product <= 0x0111 ) {

		if ( build >= 30133 )
			return L"Visual Studio 2022";

		if ( build >= 27508 )
			return L"Visual Studio 2019";

		if ( build >= 25017 )
			return L"Visual Studio 2017";

		return L"Visual Studio 2015";

	}

	if ( product >= 0x00D9 && product <= 0x00E0 )
		return L"Visual Studio 2013";

	if ( product >= 0x00C7 && product <= 0x00CE )
		return L"Visual Studio 2012";

	if ( product >= 0x0098 && product <= 0x00B0 )
		return L"Visual Studio 2010";

	if ( product >= 0x0083 && product <= 0x0097 )
		return L"Visual Studio 2008";

	if ( product >= 0x006D && product <= 0x0082 )
		return L"Visual Studio 2005";

	if ( product >= 0x005A && product <= 0x006C )
		return L"Visual Studio .NET 2003";

	return nullptr;

}

void inspect::section_name ( const pe_image& image, int32_t index, base::writer& out ) {

	ascii_at ( image.view, image.sections_at + static_cast < uint64_t > ( index ) * 40, 8, out );

}

const wchar_t* inspect::machine_word ( uint16_t machine ) {

	switch ( machine ) {

		case 0x014C: return L"x86";
		case 0x8664: return L"x86-64";
		case 0xAA64: return L"ARM64";
		case 0xA641: return L"ARM64EC";
		case 0x01C0: return L"ARM";
		case 0x01C4: return L"ARM Thumb-2";
		case 0x0200: return L"IA-64";
		case 0x5064: return L"RISC-V 64";
		case 0x5032: return L"RISC-V 32";
		case 0x0EBC: return L"EFI byte code";
		default: return L"unknown";

	}

}

void inspect::pe_headers ( const pe_image& image, info_report& out ) {

	const byte_view& view = image.view;
	uint32_t fh = image.pe + 4;
	uint32_t oh = image.optional;
	bool plus = image.plus;

	add_heading ( out, L"DOS header" );
	add_raw ( out, view, L"e_magic", 0, 2, L"\"MZ\" signature" );
	add_raw ( out, view, L"e_cblp", 2, 2, L"Bytes on last page" );
	add_raw ( out, view, L"e_cp", 4, 2, L"Pages in file" );
	add_raw ( out, view, L"e_cparhdr", 8, 2, L"Header size in paragraphs" );
	add_raw ( out, view, L"e_ss", 14, 2, L"Initial SS" );
	add_raw ( out, view, L"e_sp", 16, 2, L"Initial SP" );
	add_raw ( out, view, L"e_ip", 20, 2, L"Initial IP" );
	add_raw ( out, view, L"e_lfarlc", 24, 2, L"Relocation table offset" );
	add_raw ( out, view, L"e_lfanew", 0x3C, 4, L"Offset of the PE header" );

	rich_header rich;

	if ( read_rich ( image, rich ) ) {

		base::writer meaning;

		meaning.add ( rich.key == rich.computed ? L"checksum matches" : L"checksum mismatch, header was edited" );
		add_heading ( out, L"Rich header" );
		add_raw ( out, view, L"Key", rich.end - 4, 4, meaning.text ( ) );

		for ( const rich_entry& entry : rich.entries ) {

			base::writer name;
			base::writer value;
			base::writer text;
			const wchar_t* product = rich_product ( entry.product );
			const wchar_t* studio = rich_studio ( entry.product, entry.build );

			if ( product )
				name.add ( product );
			else
				name.add ( L"Product " ).hex ( entry.product, 4 );

			value.add ( L"build " ).number ( entry.build );
			text.number ( entry.count ).add ( entry.count == 1 ? L" object" : L" objects" );

			if ( studio && entry.product )
				text.add ( L", " ).add ( studio );

			add_field ( out, name.text ( ), value.text ( ), text.text ( ) );

		}

	}

	add_heading ( out, L"File header" );
	add_raw ( out, view, L"Signature", image.pe, 4, L"\"PE\\0\\0\"" );
	add_raw ( out, view, L"Machine", fh, 2, machine_word ( image.machine ) );
	add_raw ( out, view, L"NumberOfSections", fh + 2, 2, L"" );

	{

		base::writer meaning;

		unix_time ( u32 ( view, fh + 4 ), meaning );
		add_raw ( out, view, L"TimeDateStamp", fh + 4, 4, meaning.text ( ) );

	}

	add_raw ( out, view, L"PointerToSymbolTable", fh + 8, 4, L"" );
	add_raw ( out, view, L"NumberOfSymbols", fh + 12, 4, L"" );
	add_raw ( out, view, L"SizeOfOptionalHeader", fh + 16, 2, L"" );

	{

		const uint64_t bits [ ] = { 0x1, 0x2, 0x4, 0x8, 0x20, 0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x4000 };
		const wchar_t* const names [ ] = { L"RELOCS_STRIPPED", L"EXECUTABLE", L"LINE_NUMS_STRIPPED", L"LOCAL_SYMS_STRIPPED", L"LARGE_ADDRESS_AWARE", L"32BIT_MACHINE", L"DEBUG_STRIPPED", L"REMOVABLE_RUN_FROM_SWAP", L"NET_RUN_FROM_SWAP", L"SYSTEM", L"DLL", L"UP_SYSTEM_ONLY" };
		base::writer meaning;

		flag_names ( u16 ( view, fh + 18 ), bits, names, 12, meaning );
		add_raw ( out, view, L"Characteristics", fh + 18, 2, meaning.text ( ) );

	}

	add_heading ( out, plus ? L"Optional header (PE32+)" : L"Optional header (PE32)" );
	add_raw ( out, view, L"Magic", oh, 2, plus ? L"PE32+, 64-bit" : L"PE32, 32-bit" );
	add_raw ( out, view, L"MajorLinkerVersion", oh + 2, 1, L"" );
	add_raw ( out, view, L"MinorLinkerVersion", oh + 3, 1, L"" );
	add_raw ( out, view, L"SizeOfCode", oh + 4, 4, L"" );
	add_raw ( out, view, L"SizeOfInitializedData", oh + 8, 4, L"" );
	add_raw ( out, view, L"SizeOfUninitializedData", oh + 12, 4, L"" );
	add_raw ( out, view, L"AddressOfEntryPoint", oh + 16, 4, L"RVA of the first instruction" );
	add_raw ( out, view, L"BaseOfCode", oh + 20, 4, L"" );

	if ( !plus )
		add_raw ( out, view, L"BaseOfData", oh + 24, 4, L"" );

	add_raw ( out, view, L"ImageBase", plus ? oh + 24 : oh + 28, plus ? 8 : 4, L"Preferred load address" );
	add_raw ( out, view, L"SectionAlignment", oh + 32, 4, L"" );
	add_raw ( out, view, L"FileAlignment", oh + 36, 4, L"" );
	add_raw ( out, view, L"MajorOperatingSystemVersion", oh + 40, 2, L"" );
	add_raw ( out, view, L"MinorOperatingSystemVersion", oh + 42, 2, L"" );
	add_raw ( out, view, L"MajorImageVersion", oh + 44, 2, L"" );
	add_raw ( out, view, L"MinorImageVersion", oh + 46, 2, L"" );
	add_raw ( out, view, L"MajorSubsystemVersion", oh + 48, 2, L"" );
	add_raw ( out, view, L"MinorSubsystemVersion", oh + 50, 2, L"" );
	add_raw ( out, view, L"SizeOfImage", oh + 56, 4, L"" );
	add_raw ( out, view, L"SizeOfHeaders", oh + 60, 4, L"" );
	add_raw ( out, view, L"CheckSum", oh + 64, 4, u32 ( view, oh + 64 ) ? L"" : L"not set" );

	{

		const wchar_t* const names [ ] = { L"Unknown", L"Native", L"Windows GUI", L"Windows console", L"", L"OS/2 console", L"", L"POSIX console", L"Native Win9x", L"Windows CE GUI", L"EFI application", L"EFI boot driver", L"EFI runtime driver", L"EFI ROM", L"Xbox", L"", L"Boot application" };
		uint16_t subsystem = u16 ( view, oh + 68 );

		add_raw ( out, view, L"Subsystem", oh + 68, 2, subsystem < 17 ? names [ subsystem ] : L"" );

	}

	{

		const uint64_t bits [ ] = { 0x20, 0x40, 0x80, 0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x4000, 0x8000 };
		const wchar_t* const names [ ] = { L"HIGH_ENTROPY_VA", L"DYNAMIC_BASE", L"FORCE_INTEGRITY", L"NX_COMPAT", L"NO_ISOLATION", L"NO_SEH", L"NO_BIND", L"APPCONTAINER", L"WDM_DRIVER", L"GUARD_CF", L"TERMINAL_SERVER_AWARE" };
		base::writer meaning;

		flag_names ( u16 ( view, oh + 70 ), bits, names, 11, meaning );
		add_raw ( out, view, L"DllCharacteristics", oh + 70, 2, meaning.text ( ) );

	}

	add_raw ( out, view, L"SizeOfStackReserve", oh + 72, plus ? 8 : 4, L"" );
	add_raw ( out, view, L"SizeOfStackCommit", plus ? oh + 80 : oh + 76, plus ? 8 : 4, L"" );
	add_raw ( out, view, L"SizeOfHeapReserve", plus ? oh + 88 : oh + 80, plus ? 8 : 4, L"" );
	add_raw ( out, view, L"SizeOfHeapCommit", plus ? oh + 96 : oh + 84, plus ? 8 : 4, L"" );
	add_raw ( out, view, L"NumberOfRvaAndSizes", plus ? oh + 108 : oh + 92, 4, L"" );

	add_heading ( out, L"Data directories" );

	const wchar_t* const directories [ ] = { L"Export", L"Import", L"Resource", L"Exception", L"Security", L"Base relocation", L"Debug", L"Architecture", L"Global pointer", L"TLS", L"Load config", L"Bound import", L"IAT", L"Delay import", L"CLR runtime", L"Reserved" };

	for ( uint32_t i = 0; i < image.directory_count; i++ ) {

		uint32_t size = 0;
		uint32_t rva = directory_rva ( image, static_cast < int32_t > ( i ), &size );
		base::writer value;
		base::writer meaning;

		value.hex ( rva, 8 ).add ( L"  " ).hex ( size, 8 );

		if ( !rva )
			meaning.add ( L"empty" );
		else
			meaning.number ( size ).add ( i == 4 ? L" bytes at file offset" : L" bytes" );

		info_row& row = add_field ( out, directories [ i ], value.text ( ), meaning.text ( ) );

		row.offset = image.directories_at + i * 8;
		row.size = 8;
		row.located = true;

	}

	uint32_t tls_size = 0;
	uint32_t tls = directory_rva ( image, 9, &tls_size );
	uint64_t tls_at = 0;

	if ( tls && image_offset ( image, tls, tls_at ) ) {

		uint32_t width = plus ? 8 : 4;

		add_heading ( out, L"TLS directory" );
		add_raw ( out, view, L"StartAddressOfRawData", tls_at, width, L"" );
		add_raw ( out, view, L"EndAddressOfRawData", tls_at + width, width, L"" );
		add_raw ( out, view, L"AddressOfIndex", tls_at + width * 2, width, L"" );
		add_raw ( out, view, L"AddressOfCallBacks", tls_at + width * 3, width, L"" );
		add_raw ( out, view, L"SizeOfZeroFill", tls_at + width * 4, 4, L"" );
		add_raw ( out, view, L"Characteristics", tls_at + width * 4 + 4, 4, L"" );

		uint64_t callbacks = plus ? u64 ( view, tls_at + width * 3 ) : u32 ( view, tls_at + width * 3 );
		uint64_t list_at = 0;

		if ( callbacks > image.image_base && image_offset ( image, static_cast < uint32_t > ( callbacks - image.image_base ), list_at ) ) {

			for ( int32_t i = 0; i < 64; i++ ) {

				uint64_t target = plus ? u64 ( view, list_at + static_cast < uint64_t > ( i ) * width ) : u32 ( view, list_at + static_cast < uint64_t > ( i ) * width );

				if ( !target )
					break;

				base::writer name;
				base::writer meaning;

				name.add ( L"Callback " ).number ( i );
				meaning.add ( L"RVA " ).hex ( target - image.image_base, 8 ).add ( L", runs before the entry point" );
				add_raw ( out, view, name.text ( ), list_at + static_cast < uint64_t > ( i ) * width, width, meaning.text ( ) );

			}

		}

	}

	uint32_t config_size = 0;
	uint32_t config = directory_rva ( image, 10, &config_size );
	uint64_t config_at = 0;

	if ( config && image_offset ( image, config, config_at ) ) {

		uint32_t size = u32 ( view, config_at );

		add_heading ( out, L"Load config" );
		add_raw ( out, view, L"Size", config_at, 4, L"" );

		if ( plus ) {

			if ( size >= 0x60 )
				add_raw ( out, view, L"SecurityCookie", config_at + 0x58, 8, L"/GS stack cookie" );

			if ( size >= 0x70 ) {

				add_raw ( out, view, L"SEHandlerTable", config_at + 0x60, 8, L"" );
				add_raw ( out, view, L"SEHandlerCount", config_at + 0x68, 8, L"" );

			}

			if ( size >= 0x94 ) {

				add_raw ( out, view, L"GuardCFCheckFunctionPointer", config_at + 0x70, 8, L"" );
				add_raw ( out, view, L"GuardCFFunctionTable", config_at + 0x80, 8, L"" );
				add_raw ( out, view, L"GuardCFFunctionCount", config_at + 0x88, 8, L"Control flow guard targets" );
				add_raw ( out, view, L"GuardFlags", config_at + 0x90, 4, u32 ( view, config_at + 0x90 ) & 0x100 ? L"CF instrumented" : L"" );

			}

		} else {

			if ( size >= 0x40 )
				add_raw ( out, view, L"SecurityCookie", config_at + 0x3C, 4, L"/GS stack cookie" );

			if ( size >= 0x48 ) {

				add_raw ( out, view, L"SEHandlerTable", config_at + 0x40, 4, L"SafeSEH handlers" );
				add_raw ( out, view, L"SEHandlerCount", config_at + 0x44, 4, L"" );

			}

			if ( size >= 0x5C ) {

				add_raw ( out, view, L"GuardCFCheckFunctionPointer", config_at + 0x48, 4, L"" );
				add_raw ( out, view, L"GuardCFFunctionTable", config_at + 0x50, 4, L"" );
				add_raw ( out, view, L"GuardCFFunctionCount", config_at + 0x54, 4, L"Control flow guard targets" );
				add_raw ( out, view, L"GuardFlags", config_at + 0x58, 4, u32 ( view, config_at + 0x58 ) & 0x100 ? L"CF instrumented" : L"" );

			}

		}

	}

}

void inspect::pe_sections ( const pe_image& image, info_report& out ) {

	const byte_view& view = image.view;
	const uint64_t bits [ ] = { 0x20, 0x40, 0x80, 0x02000000, 0x04000000, 0x08000000, 0x10000000, 0x20000000, 0x40000000, 0x80000000u };
	const wchar_t* const names [ ] = { L"CODE", L"INITIALIZED", L"UNINITIALIZED", L"DISCARDABLE", L"NOT_CACHED", L"NOT_PAGED", L"SHARED", L"EXECUTE", L"READ", L"WRITE" };

	add_heading ( out, L"Sections" );

	for ( int32_t i = 0; i < image.sections; i++ ) {

		uint64_t at = image.sections_at + static_cast < uint64_t > ( i ) * 40;
		uint32_t virtual_size = u32 ( view, at + 8 );
		uint32_t address = u32 ( view, at + 12 );
		uint32_t raw = u32 ( view, at + 16 );
		uint32_t pointer = u32 ( view, at + 20 );
		uint32_t flags = u32 ( view, at + 36 );
		base::writer name;
		base::writer value;
		base::writer meaning;

		section_name ( image, i, name );
		value.hex ( address, 8 ).add ( L"  " ).hex ( virtual_size, 8 );
		meaning.add ( L"raw " ).hex ( pointer, 8 ).add ( L" +" ).hex ( raw, 0 );

		if ( raw && in_range ( view, pointer, raw ) ) {

			double entropy = shannon ( view.data + pointer, raw );

			meaning.add ( L"  entropy " ).fixed ( entropy, 2 );

			if ( entropy >= 7.2 )
				meaning.add ( L" packed?" );

		}

		meaning.add ( L"  " );
		flag_names ( flags, bits, names, 10, meaning );

		if ( ( flags & 0xA0000000u ) == 0xA0000000u )
			meaning.add ( L"  writable code" );

		info_row& row = add_field ( out, name.text ( ), value.text ( ), meaning.text ( ) );

		row.offset = at;
		row.size = 40;
		row.located = true;

	}

	uint64_t last = 0;

	for ( int32_t i = 0; i < image.sections; i++ ) {

		uint64_t at = image.sections_at + static_cast < uint64_t > ( i ) * 40;
		uint64_t end = static_cast < uint64_t > ( u32 ( view, at + 20 ) ) + u32 ( view, at + 16 );

		if ( end > last )
			last = end;

	}

	uint32_t security_size = 0;
	uint32_t security = directory_rva ( image, 4, &security_size );

	if ( security && security == last )
		last += security_size;

	if ( last && last < view.size ) {

		base::writer value;
		base::writer meaning;

		value.hex ( last, 8 ).add ( L"  " ).hex ( view.size - last, 8 );
		meaning.add ( L"data after the last section, entropy " ).fixed ( shannon ( view.data + last, view.size - last ), 2 );
		add_heading ( out, L"Overlay" );

		info_row& row = add_field ( out, L"overlay", value.text ( ), meaning.text ( ) );

		row.offset = last;
		row.located = true;

	}

}

void inspect::pe_imports ( const pe_image& image, info_report& out ) {

	const byte_view& view = image.view;
	uint32_t width = image.plus ? 8 : 4;
	uint32_t rva = directory_rva ( image, 1 );
	uint64_t at = 0;
	int32_t modules = 0;
	int32_t functions = 0;

	auto thunks = [ & ] ( uint32_t names_rva, uint32_t table_rva, bool virtual_addresses ) {

		uint64_t names_at = 0;

		if ( virtual_addresses ) {

			names_rva = static_cast < uint32_t > ( names_rva - image.image_base );
			table_rva = static_cast < uint32_t > ( table_rva - image.image_base );

		}

		if ( !image_offset ( image, names_rva ? names_rva : table_rva, names_at ) )
			return;

		for ( uint32_t i = 0; i < 65536; i++ ) {

			uint64_t entry_at = names_at + static_cast < uint64_t > ( i ) * width;
			uint64_t entry = image.plus ? u64 ( view, entry_at ) : u32 ( view, entry_at );

			if ( !entry || !in_range ( view, entry_at, width ) )
				break;

			bool ordinal = image.plus ? ( entry >> 63 ) != 0 : ( entry >> 31 ) != 0;
			base::writer name;
			base::writer value;
			base::writer meaning;

			value.hex ( table_rva + i * width, 8 );

			if ( ordinal ) {

				name.add ( L"ordinal " ).number ( static_cast < int64_t > ( entry & 0xFFFF ) );
				meaning.add ( L"by ordinal" );

			} else {

				uint64_t hint_at = 0;
				uint32_t hint_rva = static_cast < uint32_t > ( entry & 0x7FFFFFFF );

				if ( virtual_addresses )
					hint_rva = static_cast < uint32_t > ( entry - image.image_base );

				if ( image_offset ( image, hint_rva, hint_at ) ) {

					ascii_at ( view, hint_at + 2, 256, name );
					meaning.add ( L"hint " ).number ( u16 ( view, hint_at ) );

				}

			}

			info_row& row = add_field ( out, name.text ( ), value.text ( ), meaning.text ( ) );

			row.offset = entry_at;
			row.size = width;
			row.located = true;
			functions++;

		}

	};

	if ( rva && image_offset ( image, rva, at ) ) {

		for ( int32_t index = 0; index < 4096; index++, at += 20 ) {

			uint32_t lookup = u32 ( view, at );
			uint32_t name_rva = u32 ( view, at + 12 );
			uint32_t first = u32 ( view, at + 16 );
			uint64_t name_at = 0;

			if ( !in_range ( view, at, 20 ) || ( !lookup && !name_rva && !first ) )
				break;

			base::writer title;

			if ( image_offset ( image, name_rva, name_at ) )
				ascii_at ( view, name_at, 256, title );
			else
				title.add ( L"?" );

			if ( u32 ( view, at + 4 ) )
				title.add ( L"  (bound)" );

			add_heading ( out, title.text ( ) );
			modules++;
			thunks ( lookup, first, false );

		}

	}

	uint32_t delay = directory_rva ( image, 13 );

	if ( delay && image_offset ( image, delay, at ) ) {

		for ( int32_t index = 0; index < 4096; index++, at += 32 ) {

			uint32_t attributes = u32 ( view, at );
			uint32_t name_rva = u32 ( view, at + 4 );
			uint32_t table = u32 ( view, at + 12 );
			uint32_t names = u32 ( view, at + 16 );
			bool old = ( attributes & 1 ) == 0;
			uint64_t name_at = 0;

			if ( !in_range ( view, at, 32 ) || !name_rva )
				break;

			base::writer title;

			if ( image_offset ( image, old ? static_cast < uint32_t > ( name_rva - image.image_base ) : name_rva, name_at ) )
				ascii_at ( view, name_at, 256, title );

			title.add ( L"  (delay loaded)" );
			add_heading ( out, title.text ( ) );
			modules++;
			thunks ( names, table, old );

		}

	}

	if ( !modules )
		add_text ( out, L"No imports." );
	else {

		base::writer summary;

		summary.number ( functions ).add ( L" functions from " ).number ( modules ).add ( modules == 1 ? L" module" : L" modules" );
		add_text ( out, summary.text ( ) );

	}

}

void inspect::pe_exports ( const pe_image& image, info_report& out ) {

	const byte_view& view = image.view;
	uint32_t size = 0;
	uint32_t rva = directory_rva ( image, 0, &size );
	uint64_t at = 0;

	if ( !rva || !image_offset ( image, rva, at ) ) {

		add_text ( out, L"No exports." );

		return;

	}

	base::writer title;
	uint64_t name_at = 0;

	if ( image_offset ( image, u32 ( view, at + 12 ), name_at ) )
		ascii_at ( view, name_at, 256, title );

	add_heading ( out, L"Export directory" );
	add_field ( out, L"Name", title.text ( ), L"" );
	add_raw ( out, view, L"Base", at + 16, 4, L"First ordinal" );
	add_raw ( out, view, L"NumberOfFunctions", at + 20, 4, L"" );
	add_raw ( out, view, L"NumberOfNames", at + 24, 4, L"" );

	uint32_t base_ordinal = u32 ( view, at + 16 );
	uint32_t count = u32 ( view, at + 20 );
	uint32_t named = u32 ( view, at + 24 );
	uint64_t functions_at = 0;
	uint64_t names_at = 0;
	uint64_t ordinals_at = 0;

	if ( !image_offset ( image, u32 ( view, at + 28 ), functions_at ) )
		return;

	bool have_names = named && image_offset ( image, u32 ( view, at + 32 ), names_at ) && image_offset ( image, u32 ( view, at + 36 ), ordinals_at );

	add_heading ( out, L"Functions" );

	for ( uint32_t i = 0; i < count && i < 65536; i++ ) {

		uint32_t target = u32 ( view, functions_at + static_cast < uint64_t > ( i ) * 4 );

		if ( !target )
			continue;

		base::writer name;
		base::writer value;
		base::writer meaning;

		if ( have_names ) {

			for ( uint32_t n = 0; n < named; n++ ) {

				if ( u16 ( view, ordinals_at + static_cast < uint64_t > ( n ) * 2 ) != i )
					continue;

				uint64_t text_at = 0;

				if ( image_offset ( image, u32 ( view, names_at + static_cast < uint64_t > ( n ) * 4 ), text_at ) )
					ascii_at ( view, text_at, 256, name );

				break;

			}

		}

		if ( !name.size ( ) )
			name.add ( L"(no name)" );

		value.hex ( target, 8 );
		meaning.add ( L"ordinal " ).number ( base_ordinal + i );

		if ( target >= rva && target < rva + size ) {

			uint64_t forward_at = 0;

			meaning.add ( L", forwards to " );

			if ( image_offset ( image, target, forward_at ) )
				ascii_at ( view, forward_at, 256, meaning );

		}

		info_row& row = add_field ( out, name.text ( ), value.text ( ), meaning.text ( ) );

		row.offset = functions_at + static_cast < uint64_t > ( i ) * 4;
		row.size = 4;
		row.located = true;

	}

}

void inspect::pe_relocations ( const pe_image& image, info_report& out ) {

	const byte_view& view = image.view;
	uint32_t size = 0;
	uint32_t rva = directory_rva ( image, 5, &size );
	uint64_t at = 0;

	if ( !rva || !image_offset ( image, rva, at ) ) {

		add_text ( out, L"No base relocations. The image can only load at its preferred base." );

		return;

	}

	const wchar_t* const types [ ] = { L"ABSOLUTE", L"HIGH", L"LOW", L"HIGHLOW", L"HIGHADJ", L"ARM_MOV32", L"RESERVED", L"THUMB_MOV32", L"RISCV_LOW12S", L"MIPS_JMPADDR16", L"DIR64" };
	uint64_t end = at + size;
	int32_t blocks = 0;
	int32_t total = 0;
	uint32_t totals [ 16 ] = { };

	add_heading ( out, L"Relocation blocks" );

	while ( at + 8 <= end && in_range ( view, at, 8 ) ) {

		uint32_t page = u32 ( view, at );
		uint32_t block = u32 ( view, at + 4 );

		if ( block < 8 || at + block > end )
			break;

		uint32_t counts [ 16 ] = { };
		uint32_t entries = ( block - 8 ) / 2;

		for ( uint32_t i = 0; i < entries; i++ ) {

			uint16_t entry = u16 ( view, at + 8 + static_cast < uint64_t > ( i ) * 2 );

			counts [ entry >> 12 ]++;
			totals [ entry >> 12 ]++;

		}

		base::writer name;
		base::writer value;
		base::writer meaning;
		int32_t owner = -1;

		for ( int32_t s = 0; s < image.sections; s++ ) {

			uint64_t section_at = image.sections_at + static_cast < uint64_t > ( s ) * 40;
			uint32_t address = u32 ( view, section_at + 12 );
			uint32_t span = u32 ( view, section_at + 8 );

			if ( page >= address && page < address + ( span ? span : u32 ( view, section_at + 16 ) ) )
				owner = s;

		}

		name.add ( L"Page " ).hex ( page, 8 );
		value.number ( entries ).add ( L" entries" );

		if ( owner >= 0 ) {

			meaning.add ( L"in " );
			section_name ( image, owner, meaning );
			meaning.add ( L"  " );

		}

		for ( int32_t t = 0; t < 16; t++ ) {

			if ( !counts [ t ] )
				continue;

			meaning.add ( t < 11 ? types [ t ] : L"TYPE" ).add ( L" " ).number ( counts [ t ] ).add ( L"  " );

		}

		if ( blocks < 4000 ) {

			info_row& row = add_field ( out, name.text ( ), value.text ( ), meaning.text ( ) );

			row.offset = at;
			row.size = 8;
			row.located = true;

		}

		blocks++;
		total += static_cast < int32_t > ( entries );
		at += block;

	}

	base::writer summary;

	summary.number ( total ).add ( L" relocations in " ).number ( blocks ).add ( L" blocks:" );

	for ( int32_t t = 0; t < 16; t++ ) {

		if ( totals [ t ] )
			summary.add ( L"  " ).add ( t < 11 ? types [ t ] : L"TYPE" ).add ( L" " ).number ( totals [ t ] );

	}

	add_text ( out, summary.text ( ) );

}

void inspect::pe_debug ( const pe_image& image, info_report& out ) {

	const byte_view& view = image.view;
	uint32_t size = 0;
	uint32_t rva = directory_rva ( image, 6, &size );
	uint64_t at = 0;

	if ( !rva || !image_offset ( image, rva, at ) ) {

		add_text ( out, L"No debug directory." );

		return;

	}

	for ( uint32_t index = 0; index < size / 28 && index < 64; index++ ) {

		uint64_t entry = at + static_cast < uint64_t > ( index ) * 28;
		uint32_t type = u32 ( view, entry + 12 );
		uint32_t data_size = u32 ( view, entry + 16 );
		uint32_t pointer = u32 ( view, entry + 24 );
		const wchar_t* const kinds [ ] = { L"Unknown", L"COFF", L"CodeView", L"FPO", L"Misc", L"Exception", L"Fixup", L"OMAP to source", L"OMAP from source", L"Borland", L"Reserved", L"CLSID", L"VC feature", L"POGO", L"ILTCG", L"MPX", L"Repro", L"", L"", L"", L"Extended DLL characteristics" };
		const wchar_t* kind = type < 21 ? kinds [ type ] : L"Unknown";

		add_heading ( out, kind );
		add_raw ( out, view, L"Type", entry + 12, 4, kind );

		{

			base::writer meaning;
			uint32_t stamp = u32 ( view, entry + 4 );

			if ( type == 16 || !stamp )
				meaning.add ( stamp ? L"hash, not a time (reproducible build)" : L"" );
			else
				unix_time ( stamp, meaning );

			add_raw ( out, view, L"TimeDateStamp", entry + 4, 4, meaning.text ( ) );

		}

		add_raw ( out, view, L"SizeOfData", entry + 16, 4, L"" );
		add_raw ( out, view, L"AddressOfRawData", entry + 20, 4, L"" );
		add_raw ( out, view, L"PointerToRawData", entry + 24, 4, L"" );

		if ( !in_range ( view, pointer, data_size ) )
			continue;

		if ( type == 2 && u32 ( view, pointer ) == 0x53445352 ) {

			base::writer guid;
			base::writer path;

			guid.hex ( u32 ( view, pointer + 4 ), 8 ).add ( L'-' ).hex ( u16 ( view, pointer + 8 ), 4 ).add ( L'-' ).hex ( u16 ( view, pointer + 10 ), 4 ).add ( L'-' );

			for ( int32_t i = 0; i < 8; i++ ) {

				if ( i == 2 )
					guid.add ( L'-' );

				guid.hex ( u8 ( view, pointer + 12 + static_cast < uint64_t > ( i ) ), 2 );

			}

			ascii_at ( view, pointer + 24, data_size > 24 ? data_size - 24 : 0, path );

			info_row& g = add_field ( out, L"GUID", guid.text ( ), L"matches the PDB" );

			g.offset = pointer + 4;
			g.size = 16;
			g.located = true;
			add_raw ( out, view, L"Age", pointer + 20, 4, L"" );
			add_field ( out, L"PDB", path.text ( ), L"" );

		} else if ( type == 2 && u32 ( view, pointer ) == 0x3031424E ) {

			base::writer path;

			ascii_at ( view, pointer + 16, data_size > 16 ? data_size - 16 : 0, path );
			add_field ( out, L"PDB", path.text ( ), L"NB10 format" );

		} else if ( type == 13 ) {

			base::writer signature;

			ascii_at ( view, pointer, 4, signature );
			add_field ( out, L"Signature", signature.text ( ), L"" );

			uint64_t cursor = pointer + 4;
			uint64_t stop = static_cast < uint64_t > ( pointer ) + data_size;
			int32_t shown = 0;

			while ( cursor + 9 <= stop && shown < 256 ) {

				uint32_t start = u32 ( view, cursor );
				uint32_t length = u32 ( view, cursor + 4 );
				base::writer name;
				base::writer value;
				uint64_t name_at = cursor + 8;
				uint64_t name_end = name_at;

				while ( name_end < stop && view.data [ name_end ] )
					name_end++;

				ascii_at ( view, name_at, name_end - name_at, name );
				value.hex ( start, 8 ).add ( L"  " ).hex ( length, 8 );
				add_field ( out, name.text ( ), value.text ( ), L"" );
				cursor = ( name_end + 4 ) & ~3ull;
				shown++;

			}

		} else if ( type == 16 && data_size >= 4 ) {

			base::writer hash;
			uint32_t length = u32 ( view, pointer );

			for ( uint32_t i = 0; i < length && i < 32 && 4 + i < data_size; i++ )
				hash.hex ( u8 ( view, pointer + 4 + i ), 2 );

			add_field ( out, L"Hash", hash.text ( ), L"build input hash" );

		} else if ( type == 20 ) {

			const uint64_t bits [ ] = { 0x1, 0x40 };
			const wchar_t* const names [ ] = { L"CET_COMPAT", L"FORWARD_CFI_COMPAT" };
			base::writer meaning;

			flag_names ( u32 ( view, pointer ), bits, names, 2, meaning );
			add_raw ( out, view, L"Flags", pointer, 4, meaning.text ( ) );

		} else if ( type == 12 && data_size >= 20 ) {

			const wchar_t* const names [ ] = { L"Pre-VC++ 11.00", L"C/C++", L"/GS", L"/sdl", L"guardN" };

			for ( int32_t i = 0; i < 5; i++ )
				add_raw ( out, view, names [ i ], pointer + static_cast < uint64_t > ( i ) * 4, 4, L"object count" );

		}

	}

}

void inspect::pe_certificates ( const pe_image& image, info_report& out ) {

	const byte_view& view = image.view;
	uint32_t size = 0;
	uint32_t offset = directory_rva ( image, 4, &size );

	if ( !offset || !in_range ( view, offset, size ) ) {

		add_text ( out, L"The file is not signed." );

		return;

	}

	uint64_t at = offset;
	uint64_t end = static_cast < uint64_t > ( offset ) + size;
	int32_t index = 0;

	while ( at + 8 <= end ) {

		uint32_t length = u32 ( view, at );
		uint16_t revision = u16 ( view, at + 4 );
		uint16_t type = u16 ( view, at + 6 );

		if ( length < 8 || at + length > end )
			break;

		base::writer title;

		title.add ( L"Certificate entry " ).number ( index++ );
		add_heading ( out, title.text ( ) );
		add_raw ( out, view, L"dwLength", at, 4, L"" );
		add_raw ( out, view, L"wRevision", at + 4, 2, revision == 0x200 ? L"WIN_CERT_REVISION_2_0" : L"" );
		add_raw ( out, view, L"wCertificateType", at + 6, 2, type == 2 ? L"PKCS#7 signed data (Authenticode)" : ( type == 1 ? L"X.509" : L"" ) );

		signature_info signature;

		if ( type == 2 && read_signature ( view, at + 8, length - 8, signature ) ) {

			add_field ( out, L"Digest", signature.digest.get ( ), L"Authenticode hash algorithm" );

			for ( const certificate_info& certificate : signature.certificates ) {

				base::writer meaning;

				meaning.add ( certificate.valid_from.get ( ) ).add ( L"  to  " ).add ( certificate.valid_to.get ( ) );
				add_field ( out, L"Subject", certificate.subject.get ( ), meaning.text ( ) );
				add_field ( out, L"Issuer", certificate.issuer.get ( ), certificate.algorithm.get ( ) );
				add_field ( out, L"Serial", certificate.serial.get ( ), L"" );

			}

		}

		at += ( length + 7 ) & ~7u;

	}

}

void inspect::pe_resource_rows ( const pe_image& image, info_report& out ) {

	loader::pe_view pe;
	base::list < loader::resource_entry > entries;

	if ( !loader::open_pe ( image.view.data, image.view.size, pe ) || !loader::list_resources ( pe, entries ) ) {

		add_text ( out, L"No resources." );

		return;

	}

	uint32_t last = 0xFFFFFFFFu;

	for ( const loader::resource_entry& entry : entries ) {

		if ( entry.type != last || entry.type == 0 ) {

			const wchar_t* title = entry.type_name.get ( );

			if ( !title [ 0 ] )
				title = entry.type < 25 ? loader::resource_type_names [ entry.type ] : nullptr;

			if ( !title || !title [ 0 ] )
				title = L"Custom";

			add_heading ( out, title );
			last = entry.type;

		}

		base::text label;
		base::writer value;
		base::writer meaning;

		loader::resource_label ( entry, label );
		value.hex ( entry.rva, 8 ).add ( L"  " ).hex ( entry.size, 8 );
		meaning.add ( L"language " ).hex ( entry.language, 4 );

		info_row& row = add_field ( out, label.get ( ), value.text ( ), meaning.text ( ) );

		row.offset = entry.offset;
		row.size = entry.size;
		row.located = entry.mapped;

	}

}
