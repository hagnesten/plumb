#include "inspect/macho/macho.h"
#include "inspect/entropy/entropy.h"
#include "inspect/der/der.h"

bool inspect::open_macho ( const byte_view& view, macho_image& out ) {

	uint32_t magic = u32 ( view, 0 );

	out.file = view;
	out.view = view;
	out.slice = 0;

	if ( magic == 0xBEBAFECA ) {

		uint32_t count = u32 ( view, 4, true );

		if ( !count || count > 32 )
			return false;

		uint64_t offset = u32 ( view, 16, true );
		uint64_t size = u32 ( view, 20, true );

		if ( !in_range ( view, offset, size ) )
			return false;

		out.fat = true;
		out.slices = static_cast < int32_t > ( count );
		out.slice = offset;
		out.view.data = view.data + offset;
		out.view.size = size;
		magic = u32 ( out.view, 0 );

	}

	if ( magic != 0xFEEDFACE && magic != 0xFEEDFACF )
		return false;

	out.wide = magic == 0xFEEDFACF;
	out.cpu = u32 ( out.view, 4 );
	out.file_type = u32 ( out.view, 12 );
	out.commands = u32 ( out.view, 16 );
	out.commands_size = u32 ( out.view, 20 );
	out.flags = u32 ( out.view, 24 );
	out.commands_at = out.wide ? 32 : 28;

	return true;

}

const wchar_t* inspect::macho_cpu_word ( uint32_t cpu ) {

	switch ( cpu ) {

		case 7: return L"x86";
		case 0x01000007: return L"x86-64";
		case 12: return L"ARM";
		case 0x0100000C: return L"ARM64";
		case 0x0200000C: return L"ARM64_32";
		case 18: return L"PowerPC";
		case 0x01000012: return L"PowerPC 64";
		default: return L"unknown";

	}

}

const wchar_t* inspect::macho_command_word ( uint32_t command ) {

	switch ( command ) {

		case 0x1: return L"LC_SEGMENT";
		case 0x2: return L"LC_SYMTAB";
		case 0x5: return L"LC_UNIXTHREAD";
		case 0xB: return L"LC_DYSYMTAB";
		case 0xC: return L"LC_LOAD_DYLIB";
		case 0xD: return L"LC_ID_DYLIB";
		case 0xE: return L"LC_LOAD_DYLINKER";
		case 0x19: return L"LC_SEGMENT_64";
		case 0x1B: return L"LC_UUID";
		case 0x1D: return L"LC_CODE_SIGNATURE";
		case 0x1E: return L"LC_SEGMENT_SPLIT_INFO";
		case 0x21: return L"LC_ENCRYPTION_INFO";
		case 0x22: return L"LC_DYLD_INFO";
		case 0x24: return L"LC_VERSION_MIN_MACOSX";
		case 0x25: return L"LC_VERSION_MIN_IPHONEOS";
		case 0x26: return L"LC_FUNCTION_STARTS";
		case 0x29: return L"LC_DATA_IN_CODE";
		case 0x2A: return L"LC_SOURCE_VERSION";
		case 0x2C: return L"LC_ENCRYPTION_INFO_64";
		case 0x32: return L"LC_BUILD_VERSION";
		case 0x80000018: return L"LC_LOAD_WEAK_DYLIB";
		case 0x8000001C: return L"LC_RPATH";
		case 0x8000001F: return L"LC_REEXPORT_DYLIB";
		case 0x80000022: return L"LC_DYLD_INFO_ONLY";
		case 0x80000028: return L"LC_MAIN";
		case 0x80000033: return L"LC_DYLD_EXPORTS_TRIE";
		case 0x80000034: return L"LC_DYLD_CHAINED_FIXUPS";
		default: return nullptr;

	}

}

void inspect::macho_version ( uint32_t value, base::writer& out ) {

	out.number ( value >> 16 ).add ( L'.' ).number ( ( value >> 8 ) & 0xFF ).add ( L'.' ).number ( value & 0xFF );

}

void inspect::macho_headers ( const macho_image& image, info_report& out ) {

	const byte_view& v = image.view;
	uint64_t origin = image.slice;

	if ( image.fat ) {

		add_heading ( out, L"Universal binary" );

		for ( int32_t i = 0; i < image.slices; i++ ) {

			uint64_t at = 8 + static_cast < uint64_t > ( i ) * 20;
			base::writer value;
			base::writer meaning;

			value.hex ( u32 ( image.file, at + 8, true ), 8 ).add ( L"  " ).hex ( u32 ( image.file, at + 12, true ), 8 );
			meaning.add ( i == 0 ? L"shown below" : L"" );

			info_row& row = add_field ( out, macho_cpu_word ( u32 ( image.file, at, true ) ), value.text ( ), meaning.text ( ) );

			row.offset = at;
			row.size = 20;
			row.located = true;

		}

	}

	const wchar_t* const types [ ] = { L"", L"Object", L"Executable", L"Fixed VM library", L"Core", L"Preload", L"Dynamic library", L"Dynamic linker", L"Bundle", L"Library stub", L"Debug symbols", L"Kernel extension", L"Fileset" };

	auto field = [ & ] ( const wchar_t* name, uint64_t at, uint32_t size, const wchar_t* meaning ) {

		info_row& row = add_number ( out, name, size == 8 ? u64 ( v, at ) : u32 ( v, at ), static_cast < int32_t > ( size * 2 ), meaning );

		row.offset = origin + at;
		row.size = size;
		row.located = true;

	};

	add_heading ( out, image.wide ? L"Mach-O header (64-bit)" : L"Mach-O header (32-bit)" );
	field ( L"magic", 0, 4, L"" );
	field ( L"cputype", 4, 4, macho_cpu_word ( image.cpu ) );
	field ( L"cpusubtype", 8, 4, L"" );
	field ( L"filetype", 12, 4, image.file_type < 13 ? types [ image.file_type ] : L"" );
	field ( L"ncmds", 16, 4, L"" );
	field ( L"sizeofcmds", 20, 4, L"" );

	{

		const uint64_t bits [ ] = { 0x1, 0x4, 0x80, 0x8000, 0x10000, 0x20000, 0x200000, 0x800000, 0x2000000 };
		const wchar_t* const names [ ] = { L"NOUNDEFS", L"DYLDLINK", L"TWOLEVEL", L"WEAK_DEFINES", L"BINDS_TO_WEAK", L"ALLOW_STACK_EXECUTION", L"PIE", L"HAS_TLV_DESCRIPTORS", L"APP_EXTENSION_SAFE" };
		base::writer meaning;

		flag_names ( image.flags, bits, names, 9, meaning );
		field ( L"flags", 24, 4, meaning.text ( ) );

	}

	add_heading ( out, L"Load commands" );

	uint64_t at = image.commands_at;

	for ( uint32_t i = 0; i < image.commands && i < 4096; i++ ) {

		uint32_t command = u32 ( v, at );
		uint32_t size = u32 ( v, at + 4 );

		if ( size < 8 || !in_range ( v, at, size ) )
			break;

		const wchar_t* word = macho_command_word ( command );
		base::writer name;
		base::writer value;
		base::writer meaning;

		if ( word )
			name.add ( word );
		else
			name.add ( L"LC_" ).hex ( command, 0 );

		value.hex ( command, 8 );

		switch ( command ) {

			case 0x1:
			case 0x19:

				ascii_at ( v, at + 8, 16, meaning );
				meaning.add ( L"  " ).number ( u32 ( v, at + ( command == 0x19 ? 64 : 48 ) ) ).add ( L" sections" );
				break;

			case 0xC:
			case 0xD:
			case 0x80000018:
			case 0x8000001F:

				ascii_at ( v, at + u32 ( v, at + 8 ), size - u32 ( v, at + 8 ), meaning );
				meaning.add ( L"  version " );
				macho_version ( u32 ( v, at + 16 ), meaning );
				break;

			case 0xE:
			case 0x8000001C:

				ascii_at ( v, at + u32 ( v, at + 8 ), size - u32 ( v, at + 8 ), meaning );
				break;

			case 0x1B:

				for ( int32_t k = 0; k < 16; k++ ) {

					if ( k == 4 || k == 6 || k == 8 || k == 10 )
						meaning.add ( L'-' );

					meaning.hex ( u8 ( v, at + 8 + static_cast < uint64_t > ( k ) ), 2 );

				}

				break;

			case 0x80000028:

				meaning.add ( L"entry offset " ).hex ( u64 ( v, at + 8 ), 0 );
				break;

			case 0x32:

				{

					const wchar_t* const platforms [ ] = { L"", L"macOS", L"iOS", L"tvOS", L"watchOS", L"bridgeOS", L"Mac Catalyst", L"iOS simulator", L"tvOS simulator", L"watchOS simulator", L"DriverKit", L"visionOS", L"visionOS simulator" };
					uint32_t platform = u32 ( v, at + 8 );

					meaning.add ( platform < 13 ? platforms [ platform ] : L"platform" ).add ( L" min " );
					macho_version ( u32 ( v, at + 12 ), meaning );
					meaning.add ( L"  sdk " );
					macho_version ( u32 ( v, at + 16 ), meaning );

				}

				break;

			case 0x24:
			case 0x25:

				meaning.add ( L"min " );
				macho_version ( u32 ( v, at + 8 ), meaning );
				meaning.add ( L"  sdk " );
				macho_version ( u32 ( v, at + 12 ), meaning );
				break;

			case 0x21:
			case 0x2C:

				meaning.add ( u32 ( v, at + 16 ) ? L"encrypted, " : L"not encrypted, " ).add ( L"offset " ).hex ( u32 ( v, at + 8 ), 0 ).add ( L" +" ).hex ( u32 ( v, at + 12 ), 0 );
				break;

			case 0x2:

				meaning.number ( u32 ( v, at + 12 ) ).add ( L" symbols, strings " ).number ( u32 ( v, at + 20 ) ).add ( L" bytes" );
				break;

			case 0x1D:
			case 0x26:
			case 0x29:
			case 0x80000033:
			case 0x80000034:

				meaning.add ( L"data " ).hex ( u32 ( v, at + 8 ), 0 ).add ( L" +" ).hex ( u32 ( v, at + 12 ), 0 );
				break;

			case 0x2A:

				{

					uint64_t version = u64 ( v, at + 8 );

					meaning.number ( static_cast < int64_t > ( version >> 40 ) ).add ( L'.' ).number ( static_cast < int64_t > ( ( version >> 30 ) & 0x3FF ) ).add ( L'.' ).number ( static_cast < int64_t > ( ( version >> 20 ) & 0x3FF ) );

				}

				break;

			default:

				meaning.number ( size ).add ( L" bytes" );
				break;

		}

		info_row& row = add_field ( out, name.text ( ), value.text ( ), meaning.text ( ) );

		row.offset = origin + at;
		row.size = size;
		row.located = true;
		at += size;

	}

}

void inspect::macho_sections ( const macho_image& image, info_report& out ) {

	const byte_view& v = image.view;
	uint64_t at = image.commands_at;

	for ( uint32_t i = 0; i < image.commands && i < 4096; i++ ) {

		uint32_t command = u32 ( v, at );
		uint32_t size = u32 ( v, at + 4 );

		if ( size < 8 || !in_range ( v, at, size ) )
			break;

		if ( command == 0x1 || command == 0x19 ) {

			bool wide = command == 0x19;
			base::writer segment;
			base::writer value;
			base::writer meaning;
			uint64_t address = wide ? u64 ( v, at + 24 ) : u32 ( v, at + 24 );
			uint64_t file_offset = wide ? u64 ( v, at + 40 ) : u32 ( v, at + 32 );
			uint64_t file_size = wide ? u64 ( v, at + 48 ) : u32 ( v, at + 36 );
			uint32_t protection = u32 ( v, at + ( wide ? 60 : 44 ) );
			uint32_t count = u32 ( v, at + ( wide ? 64 : 48 ) );

			ascii_at ( v, at + 8, 16, segment );
			add_heading ( out, segment.text ( ) );
			value.hex ( address, wide ? 16 : 8 );
			meaning.add ( protection & 1 ? L"R" : L"-" ).add ( protection & 2 ? L"W" : L"-" ).add ( protection & 4 ? L"X" : L"-" );
			meaning.add ( L"  file " ).hex ( file_offset, 0 ).add ( L" +" ).hex ( file_size, 0 );

			info_row& row = add_field ( out, L"segment", value.text ( ), meaning.text ( ) );

			row.offset = image.slice + at;
			row.size = size;
			row.located = true;

			uint64_t section_at = at + ( wide ? 72 : 56 );
			uint64_t step = wide ? 80 : 68;

			for ( uint32_t k = 0; k < count && section_at + step <= at + size; k++, section_at += step ) {

				base::writer name;
				base::writer number;
				base::writer text;
				uint64_t section_address = wide ? u64 ( v, section_at + 32 ) : u32 ( v, section_at + 32 );
				uint64_t section_size = wide ? u64 ( v, section_at + 40 ) : u32 ( v, section_at + 36 );
				uint32_t offset = u32 ( v, section_at + ( wide ? 48 : 40 ) );
				uint32_t flags = u32 ( v, section_at + ( wide ? 64 : 56 ) );

				ascii_at ( v, section_at, 16, name );
				number.hex ( section_address, wide ? 16 : 8 );
				text.add ( L"file " ).hex ( offset, 0 ).add ( L" +" ).hex ( section_size, 0 );

				if ( ( flags & 0xFF ) != 1 && offset && in_range ( v, offset, section_size ) && section_size )
					text.add ( L"  entropy " ).fixed ( shannon ( v.data + offset, section_size ), 2 );

				if ( flags & 0x80000000u )
					text.add ( L"  instructions" );

				info_row& section_row = add_field ( out, name.text ( ), number.text ( ), text.text ( ) );

				section_row.offset = image.slice + section_at;
				section_row.size = static_cast < uint32_t > ( step );
				section_row.located = true;

			}

		}

		at += size;

	}

}

void inspect::macho_imports ( const macho_image& image, info_report& out ) {

	const byte_view& v = image.view;
	uint64_t at = image.commands_at;
	int32_t count = 0;

	for ( uint32_t i = 0; i < image.commands && i < 4096; i++ ) {

		uint32_t command = u32 ( v, at );
		uint32_t size = u32 ( v, at + 4 );

		if ( size < 8 || !in_range ( v, at, size ) )
			break;

		if ( command == 0xC || command == 0x80000018 || command == 0x8000001F ) {

			base::writer name;
			base::writer value;
			base::writer meaning;
			uint32_t name_at = u32 ( v, at + 8 );

			if ( !count )
				add_heading ( out, L"Linked libraries" );

			ascii_at ( v, at + name_at, size > name_at ? size - name_at : 0, name );
			macho_version ( u32 ( v, at + 16 ), value );
			meaning.add ( command == 0x80000018 ? L"weak" : ( command == 0x8000001F ? L"re-exported" : L"required" ) ).add ( L", compatible " );
			macho_version ( u32 ( v, at + 20 ), meaning );

			info_row& row = add_field ( out, name.text ( ), value.text ( ), meaning.text ( ) );

			row.offset = image.slice + at;
			row.size = size;
			row.located = true;
			count++;

		}

		at += size;

	}

	if ( !count )
		add_text ( out, L"No linked libraries." );

}

void inspect::macho_signature ( const macho_image& image, info_report& out ) {

	const byte_view& v = image.view;
	uint64_t at = image.commands_at;
	uint32_t data = 0;
	uint32_t length = 0;

	for ( uint32_t i = 0; i < image.commands && i < 4096; i++ ) {

		uint32_t command = u32 ( v, at );
		uint32_t size = u32 ( v, at + 4 );

		if ( size < 8 || !in_range ( v, at, size ) )
			break;

		if ( command == 0x1D ) {

			data = u32 ( v, at + 8 );
			length = u32 ( v, at + 12 );

		}

		at += size;

	}

	if ( !data || !in_range ( v, data, length ) || u32 ( v, data, true ) != 0xFADE0CC0 ) {

		add_text ( out, L"The file has no code signature." );

		return;

	}

	uint32_t count = u32 ( v, data + 8, true );

	add_heading ( out, L"Code signature" );

	for ( uint32_t i = 0; i < count && i < 64; i++ ) {

		uint32_t type = u32 ( v, data + 12 + static_cast < uint64_t > ( i ) * 8, true );
		uint64_t blob = data + static_cast < uint64_t > ( u32 ( v, data + 16 + static_cast < uint64_t > ( i ) * 8, true ) );
		uint32_t magic = u32 ( v, blob, true );
		uint32_t blob_size = u32 ( v, blob + 4, true );

		if ( magic == 0xFADE0C02 ) {

			base::writer identifier;
			base::writer team;
			base::writer hash;
			uint32_t version = u32 ( v, blob + 8, true );
			uint8_t hash_type = u8 ( v, blob + 37 );

			ascii_at ( v, blob + u32 ( v, blob + 20, true ), 256, identifier );
			hash.add ( hash_type == 1 ? L"SHA-1" : ( hash_type == 2 ? L"SHA-256" : L"other" ) ).add ( L", " ).number ( u32 ( v, blob + 28, true ) ).add ( L" pages of " ).number ( 1ll << u8 ( v, blob + 39 ) ).add ( L" bytes" );
			add_field ( out, L"Identifier", identifier.text ( ), type == 0 ? L"code directory" : L"alternate code directory" );
			add_field ( out, L"Hashes", hash.text ( ), L"" );

			{

				const uint64_t bits [ ] = { 0x2, 0x4, 0x200, 0x800, 0x2000, 0x10000 };
				const wchar_t* const names [ ] = { L"ADHOC", L"FORCE_HARD", L"KILL", L"RESTRICT", L"LIBRARY_VALIDATION", L"RUNTIME" };
				base::writer flags;

				flag_names ( u32 ( v, blob + 12, true ), bits, names, 6, flags );

				info_row& row = add_number ( out, L"Flags", u32 ( v, blob + 12, true ), 8, flags.text ( ) );

				row.offset = image.slice + blob + 12;
				row.size = 4;
				row.located = true;

			}

			if ( version >= 0x20200 && u32 ( v, blob + 48, true ) ) {

				ascii_at ( v, blob + u32 ( v, blob + 48, true ), 64, team );
				add_field ( out, L"Team", team.text ( ), L"developer team identifier" );

			}

		} else if ( magic == 0xFADE0C01 ) {

			add_field ( out, L"Requirements", L"", L"designated requirement blob" );

		} else if ( magic == 0xFADE7171 ) {

			add_field ( out, L"Entitlements", L"", L"XML property list" );

		} else if ( magic == 0xFADE0B01 ) {

			signature_info signature;

			if ( blob_size > 8 && read_signature ( v, blob + 8, blob_size - 8, signature ) ) {

				for ( const certificate_info& certificate : signature.certificates ) {

					base::writer meaning;

					meaning.add ( certificate.valid_from.get ( ) ).add ( L"  to  " ).add ( certificate.valid_to.get ( ) );
					add_field ( out, L"Subject", certificate.subject.get ( ), meaning.text ( ) );
					add_field ( out, L"Issuer", certificate.issuer.get ( ), certificate.algorithm.get ( ) );

				}

			} else
				add_field ( out, L"CMS signature", L"", blob_size <= 8 ? L"empty, ad-hoc signed" : L"could not be read" );

		}

	}

}
