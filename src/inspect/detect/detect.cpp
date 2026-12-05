#include "inspect/detect/detect.h"
#include "inspect/pe/pe.h"
#include "inspect/elf/elf.h"
#include "inspect/macho/macho.h"
#include "inspect/der/der.h"
#include "inspect/entropy/entropy.h"
#include "base/bytes/bytes.h"

const inspect::text_mark inspect::text_marks [ text_mark_count ] = {

	{ "\x0F\x0A\x02\x7B", 4, 1, finding_kind::PACKER, L"UPX" },
	{ "\xB5\xE4\xF7\x84\x14\x2F\x36\x36\x29\x35\x3C\x2E\x13\x34\x29\x2E", 16, 0, finding_kind::INSTALLER, L"NSIS" },
	{ "\x13\x34\x34\x35\x7A\x09\x3F\x2E\x2F\x2A\x7A\x09\x3F\x2E\x2F\x2A\x7A\x1E\x3B\x2E\x3B\x7A\x72", 23, 0, finding_kind::INSTALLER, L"Inno Setup" },
	{ "\x17\x1F\x13\x56\x51\x50\x51\x54", 8, 2, finding_kind::PACKER, L"PyInstaller" },
	{ "\x05\x17\x1F\x13\x0A\x1B\x09\x09", 8, 0, finding_kind::PACKER, L"PyInstaller" },
	{ "\x1B\x0F\x69\x7B\x1F\x1B\x6A\x6C", 8, 0, finding_kind::LANGUAGE, L"AutoIt" },
	{ "\x1D\x35\x7A\x38\x2F\x33\x36\x3E\x7A\x13\x1E\x60\x7A\x78", 14, 0, finding_kind::LANGUAGE, L"Go" },
	{ "\x28\x2F\x34\x2E\x33\x37\x3F\x74\x3D\x35\x2A\x3B\x34\x33\x39", 15, 0, finding_kind::LANGUAGE, L"Go" },
	{ "\x75\x28\x2F\x29\x2E\x39\x75", 7, 0, finding_kind::LANGUAGE, L"Rust" },
	{ "\x28\x2F\x29\x2E\x05\x2A\x3B\x34\x33\x39", 10, 0, finding_kind::LANGUAGE, L"Rust" },
	{ "\x1D\x19\x19\x60\x7A\x72", 6, 0, finding_kind::COMPILER, L"GCC" },
	{ "\x39\x36\x3B\x34\x3D\x7A\x2C\x3F\x28\x29\x33\x35\x34\x7A", 14, 0, finding_kind::COMPILER, L"Clang" },
	{ "\x17\x33\x34\x3D\x2D\x77\x2D\x6C\x6E\x7A\x28\x2F\x34\x2E\x33\x37\x3F\x7A\x3C\x3B\x33\x36\x2F\x28\x3F", 25, 0, finding_kind::COMPILER, L"MinGW-w64" },
	{ "\x1F\x37\x38\x3B\x28\x39\x3B\x3E\x3F\x28\x35\x7A\x1E\x3F\x36\x2A\x32\x33", 18, 0, finding_kind::COMPILER, L"Delphi" },
	{ "\x09\x15\x1C\x0E\x0D\x1B\x08\x1F\x06\x18\x35\x28\x36\x3B\x34\x3E\x06\x1E\x3F\x36\x2A\x32\x33", 23, 0, finding_kind::COMPILER, L"Delphi" },
	{ "\x1C\x0A\x19\x7A\x69\x74", 6, 0, finding_kind::COMPILER, L"Free Pascal" },
	{ "\x14\x33\x37\x17\x3B\x33\x34", 7, 0, finding_kind::LANGUAGE, L"Nim" },
	{ "\x29\x2D\x33\x3C\x2E\x05\x28\x3F\x2E\x3B\x33\x34", 12, 0, finding_kind::LANGUAGE, L"Swift" },
	{ "\x05\x19\x35\x28\x1F\x22\x3F\x17\x3B\x33\x34", 11, 0, finding_kind::LANGUAGE, L".NET" },
	{ "\x0C\x17\x0A\x28\x35\x2E\x3F\x39\x2E\x7A\x38\x3F\x3D\x33\x34", 15, 0, finding_kind::PROTECTOR, L"VMProtect" },
	{ "\x0A\x1F\x19\x35\x37\x2A\x3B\x39\x2E\x68", 10, 0, finding_kind::PACKER, L"PECompact" },
	{ "\x3B\x0A\x16\x33\x38\x7A\x2C", 7, 0, finding_kind::PACKER, L"aPLib" },

};

const inspect::section_mark inspect::section_marks [ section_mark_count ] = {

	{ "UPX0", finding_kind::PACKER, L"UPX" },
	{ "UPX1", finding_kind::PACKER, L"UPX" },
	{ ".aspack", finding_kind::PACKER, L"ASPack" },
	{ ".adata", finding_kind::PACKER, L"ASPack" },
	{ ".MPRESS1", finding_kind::PACKER, L"MPRESS" },
	{ ".MPRESS2", finding_kind::PACKER, L"MPRESS" },
	{ ".themida", finding_kind::PROTECTOR, L"Themida" },
	{ ".winlice", finding_kind::PROTECTOR, L"WinLicense" },
	{ ".vmp0", finding_kind::PROTECTOR, L"VMProtect" },
	{ ".vmp1", finding_kind::PROTECTOR, L"VMProtect" },
	{ ".enigma1", finding_kind::PROTECTOR, L"Enigma Protector" },
	{ ".petite", finding_kind::PACKER, L"Petite" },
	{ ".nsp0", finding_kind::PACKER, L"NsPack" },
	{ ".ndata", finding_kind::INSTALLER, L"NSIS" },
	{ "CODE", finding_kind::COMPILER, L"Delphi" },
	{ ".yP", finding_kind::PROTECTOR, L"Y0da Protector" },
	{ "PELOCKnt", finding_kind::PROTECTOR, L"PELock" },
	{ ".gopclntab", finding_kind::LANGUAGE, L"Go" },

};

const wchar_t* inspect::finding_word ( finding_kind kind ) {

	switch ( kind ) {

		case finding_kind::FORMAT: return L"Format";
		case finding_kind::COMPILER: return L"Compiler";
		case finding_kind::LINKER: return L"Linker";
		case finding_kind::LANGUAGE: return L"Language";
		case finding_kind::PACKER: return L"Packer";
		case finding_kind::PROTECTOR: return L"Protector";
		case finding_kind::INSTALLER: return L"Installer";
		case finding_kind::HEURISTIC: return L"Heuristic";
		default: return L"";

	}

}

int32_t inspect::decode_mark ( int32_t index, uint8_t* out, int32_t room ) {

	const text_mark& mark = text_marks [ index ];
	int32_t length = mark.length < room ? mark.length : room;

	for ( int32_t i = 0; i < length; i++ )
		out [ i ] = static_cast < uint8_t > ( mark.bytes [ i ] ) ^ mark_key;

	return length;

}

bool inspect::mark_in ( int32_t index, const uint8_t* data, uint64_t size ) {

	uint8_t needle [ 64 ];
	int32_t length = decode_mark ( index, needle, 64 );

	return base::find_bytes ( data, size, needle, static_cast < uint64_t > ( length ) ) >= 0;

}

void inspect::add_finding ( base::list < finding >& out, finding_kind kind, const wchar_t* name, const wchar_t* evidence ) {

	if ( has_finding ( out, name ) )
		return;

	finding& entry = out.emplace ( );

	entry.kind = kind;
	entry.name.set ( name );
	entry.evidence.set ( evidence );

}

bool inspect::has_finding ( const base::list < finding >& out, const wchar_t* name ) {

	for ( const finding& entry : out ) {

		const wchar_t* a = entry.name.get ( );
		int32_t i = 0;

		while ( a [ i ] && a [ i ] == name [ i ] )
			i++;

		if ( a [ i ] == name [ i ] )
			return true;

	}

	return false;

}

void inspect::detect ( const byte_view& view, base::list < finding >& out ) {

	out.clear ( );

	pe_image pe;
	elf_image elf;
	macho_image macho;
	uint64_t scan = view.size < 0x4000000 ? view.size : 0x4000000;

	if ( open_image ( view, pe ) ) {

		base::writer format;
		uint16_t characteristics = u16 ( view, pe.pe + 22 );
		uint16_t subsystem = u16 ( view, pe.optional + 68 );

		format.add ( pe.plus ? L"PE32+ " : L"PE32 " ).add ( machine_word ( pe.machine ) ).add ( characteristics & 0x2000 ? L" DLL" : L" executable" );
		format.add ( subsystem == 2 ? L", GUI" : ( subsystem == 3 ? L", console" : ( subsystem == 1 ? L", native" : ( subsystem >= 10 && subsystem <= 13 ? L", EFI" : L"" ) ) ) );
		add_finding ( out, finding_kind::FORMAT, format.text ( ), L"file and optional headers" );

		for ( int32_t i = 0; i < pe.sections; i++ ) {

			base::writer name;

			section_name ( pe, i, name );

			for ( const section_mark& mark : section_marks ) {

				const wchar_t* a = name.text ( );
				int32_t k = 0;

				while ( a [ k ] && mark.name [ k ] && a [ k ] == static_cast < wchar_t > ( mark.name [ k ] ) )
					k++;

				if ( a [ k ] || mark.name [ k ] )
					continue;

				base::writer evidence;

				evidence.add ( L"section " ).add ( name.text ( ) );
				add_finding ( out, mark.kind, mark.label, evidence.text ( ) );

			}

		}

		uint32_t clr_size = 0;

		if ( directory_rva ( pe, 14, &clr_size ) ) {

			uint64_t at = 0;
			base::writer name;

			name.add ( L".NET" );

			if ( image_offset ( pe, directory_rva ( pe, 14 ), at ) )
				name.add ( L" (CLR " ).number ( u16 ( view, at + 4 ) ).add ( L'.' ).number ( u16 ( view, at + 6 ) ).add ( L')' );

			add_finding ( out, finding_kind::LANGUAGE, name.text ( ), L"CLR runtime header" );

		}

		rich_header rich;
		uint8_t linker_major = u8 ( view, pe.optional + 2 );
		uint8_t linker_minor = u8 ( view, pe.optional + 3 );

		if ( read_rich ( pe, rich ) ) {

			const uint16_t c_products [ ] = { 0x000A, 0x005D, 0x006D, 0x0083, 0x00AA, 0x00CC, 0x00DE, 0x0104, 0x0106, 0x0108, 0x010B, 0x010D };
			const uint16_t cpp_products [ ] = { 0x000B, 0x005E, 0x006E, 0x0084, 0x00AB, 0x00CD, 0x00DF, 0x0105, 0x0107, 0x0109, 0x010C, 0x010E };
			uint16_t best = 0;
			uint16_t best_product = 0;
			bool cpp = false;

			for ( const rich_entry& entry : rich.entries ) {

				bool compiler = false;

				for ( int32_t k = 0; k < 12; k++ ) {

					if ( entry.product == cpp_products [ k ] )
						cpp = compiler = true;

					if ( entry.product == c_products [ k ] )
						compiler = true;

				}

				if ( compiler && ( entry.product > best_product || ( entry.product == best_product && entry.build > best ) ) ) {

					best = entry.build;
					best_product = entry.product;

				}

			}

			base::writer name;
			base::writer evidence;
			const wchar_t* studio = rich_studio ( best_product, best );

			name.add ( cpp ? L"Microsoft Visual C++" : L"Microsoft Visual C" );

			if ( studio )
				name.add ( L" (" ).add ( studio ).add ( L")" );

			evidence.add ( L"Rich header, compiler build " ).number ( best ).add ( L", linker " ).number ( linker_major ).add ( L'.' ).number ( linker_minor );
			add_finding ( out, finding_kind::COMPILER, name.text ( ), evidence.text ( ) );

			if ( rich.key != rich.computed )
				add_finding ( out, finding_kind::HEURISTIC, L"Rich header edited", L"checksum does not match the DOS stub" );

		} else if ( linker_major == 14 && !has_finding ( out, L"GCC" ) ) {

			base::writer evidence;

			evidence.add ( L"linker version 14." ).number ( linker_minor ).add ( L" without a Rich header" );
			add_finding ( out, finding_kind::LINKER, L"LLVM lld", evidence.text ( ) );

		} else if ( linker_major == 2 && linker_minor >= 20 ) {

			add_finding ( out, finding_kind::LINKER, L"GNU ld", L"linker version 2.x" );

		}

		uint32_t entry = u32 ( view, pe.optional + 16 );
		bool found = false;

		for ( int32_t i = 0; i < pe.sections && entry; i++ ) {

			uint64_t at = pe.sections_at + static_cast < uint64_t > ( i ) * 40;
			uint32_t address = u32 ( view, at + 12 );
			uint32_t span = u32 ( view, at + 8 ) > u32 ( view, at + 16 ) ? u32 ( view, at + 8 ) : u32 ( view, at + 16 );
			uint32_t flags = u32 ( view, at + 36 );

			if ( entry < address || entry - address >= span )
				continue;

			found = true;

			if ( flags & 0x80000000u ) {

				base::writer evidence;

				evidence.add ( L"entry point is in writable section " );
				section_name ( pe, i, evidence );
				add_finding ( out, finding_kind::HEURISTIC, L"Self-modifying entry", evidence.text ( ) );

			} else if ( i == pe.sections - 1 && pe.sections > 1 && !( flags & 0x20 ) ) {

				add_finding ( out, finding_kind::HEURISTIC, L"Entry in last section", L"common for appended loader stubs" );

			}

		}

		if ( entry && !found )
			add_finding ( out, finding_kind::HEURISTIC, L"Entry outside sections", L"entry point is not inside any section" );

		info_report imports;
		int32_t functions = 0;

		pe_imports ( pe, imports );

		for ( const info_row& row : imports.rows )
			functions += row.kind == row_kind::FIELD ? 1 : 0;

		if ( functions > 0 && functions < 8 && !directory_rva ( pe, 14 ) )
			add_finding ( out, finding_kind::HEURISTIC, L"Tiny import table", L"fewer than 8 imports, APIs are likely resolved at run time" );

		uint32_t security_size = 0;
		uint32_t security = directory_rva ( pe, 4, &security_size );
		signature_info signature;

		if ( security && in_range ( view, security, security_size ) && read_signature ( view, security + 8, security_size - 8, signature ) && signature.certificates.count ( ) ) {

			const certificate_info* signer = &signature.certificates [ 0 ];

			for ( const certificate_info& candidate : signature.certificates ) {

				bool issues = false;

				for ( const certificate_info& other : signature.certificates ) {

					const wchar_t* a = other.issuer.get ( );
					const wchar_t* b = candidate.subject.get ( );
					int32_t k = 0;

					while ( a [ k ] && a [ k ] == b [ k ] )
						k++;

					if ( a [ k ] == b [ k ] && &other != &candidate )
						issues = true;

				}

				if ( !issues ) {

					signer = &candidate;

					break;

				}

			}

			base::writer evidence;

			evidence.add ( signer->subject.get ( ) );
			add_finding ( out, finding_kind::FORMAT, L"Authenticode signed", evidence.text ( ) );

		}

	} else if ( open_elf ( view, elf ) ) {

		base::writer format;
		const wchar_t* const types [ ] = { L"object", L"relocatable object", L"executable", L"shared object", L"core dump" };
		bool interpreter = false;
		bool dynamic = false;

		for ( int32_t i = 0; i < elf.programs; i++ ) {

			uint32_t type = u32 ( view, elf.program_at + static_cast < uint64_t > ( i ) * elf.program_size, elf.big );

			interpreter = interpreter || type == 3;
			dynamic = dynamic || type == 2;

		}

		format.add ( elf.wide ? L"ELF64 " : L"ELF32 " ).add ( elf_machine_word ( elf.machine ) ).add ( L" " ).add ( elf.type < 5 ? types [ elf.type ] : L"file" );

		if ( elf.type == 3 && interpreter )
			format.add ( L" (PIE)" );

		add_finding ( out, finding_kind::FORMAT, format.text ( ), L"ELF header" );

		elf_section section;

		if ( elf.type == 2 || elf.type == 3 ) {

			if ( !dynamic )
				add_finding ( out, finding_kind::HEURISTIC, L"Statically linked", L"no dynamic segment" );

			if ( elf.sections && elf_find_section ( elf, L".symtab", section ) < 0 )
				add_finding ( out, finding_kind::HEURISTIC, L"Stripped", L"no .symtab section" );

		}

		if ( elf_find_section ( elf, L".note.go.buildid", section ) >= 0 || elf_find_section ( elf, L".gopclntab", section ) >= 0 )
			add_finding ( out, finding_kind::LANGUAGE, L"Go", L"Go sections" );

		if ( elf_find_section ( elf, L".comment", section ) >= 0 && in_range ( view, section.offset, section.size ) ) {

			if ( mark_in ( 10, view.data + section.offset, section.size ) )
				add_finding ( out, finding_kind::COMPILER, L"GCC", L".comment" );

			if ( mark_in ( 11, view.data + section.offset, section.size ) )
				add_finding ( out, finding_kind::COMPILER, L"Clang", L".comment" );

			if ( base::find_text ( view.data + section.offset, section.size, "rustc version" ) >= 0 )
				add_finding ( out, finding_kind::LANGUAGE, L"Rust", L".comment" );

		}

		if ( !elf.sections )
			add_finding ( out, finding_kind::HEURISTIC, L"No section headers", L"section table removed, common after packing" );

	} else if ( open_macho ( view, macho ) ) {

		base::writer format;

		format.add ( L"Mach-O " ).add ( macho.wide ? L"64-bit " : L"32-bit " ).add ( macho_cpu_word ( macho.cpu ) );

		if ( macho.fat )
			format.add ( L", universal with " ).number ( macho.slices ).add ( L" slices" );

		add_finding ( out, finding_kind::FORMAT, format.text ( ), L"Mach-O header" );

		if ( base::find_text ( view.data, scan, "__swift5_types" ) >= 0 )
			add_finding ( out, finding_kind::LANGUAGE, L"Swift", L"__swift5 sections" );

		if ( base::find_text ( view.data, scan, "__objc_classlist" ) >= 0 )
			add_finding ( out, finding_kind::LANGUAGE, L"Objective-C", L"__objc sections" );

	} else
		add_finding ( out, finding_kind::FORMAT, L"Unknown format", L"no PE, ELF or Mach-O header" );

	for ( const text_mark& mark : text_marks ) {

		if ( has_finding ( out, mark.name ) )
			continue;

		uint8_t needle [ 64 ] = { };

		for ( int32_t i = 0; i < mark.length && i < 64; i++ )
			needle [ i ] = static_cast < uint8_t > ( mark.bytes [ i ] ) ^ mark_key;

		uint64_t from = mark.window == 2 && view.size > 0x10000 ? view.size - 0x10000 : 0;
		uint64_t to = mark.window == 1 ? ( view.size < 0x1000 ? view.size : 0x1000 ) : ( mark.window == 2 ? view.size : scan );
		int64_t at = base::find_bytes ( view.data, to, needle, static_cast < uint64_t > ( mark.length ), from );

		if ( at < 0 )
			continue;

		base::writer evidence;

		evidence.add ( L"\"" );

		for ( int32_t i = 0; i < mark.length; i++ )
			evidence.add ( needle [ i ] >= 32 && needle [ i ] < 127 ? static_cast < wchar_t > ( needle [ i ] ) : L'.' );

		evidence.add ( L"\" at " ).hex ( static_cast < uint64_t > ( at ), 0 );
		add_finding ( out, mark.kind, mark.name, evidence.text ( ) );

	}

	if ( view.size >= 4096 ) {

		double entropy = shannon ( view.data, view.size );

		if ( entropy >= 7.2 ) {

			base::writer evidence;

			evidence.add ( L"whole-file entropy " ).fixed ( entropy, 2 ).add ( L" of 8" );
			add_finding ( out, finding_kind::HEURISTIC, L"Compressed or encrypted", evidence.text ( ) );

		}

	}

}

void inspect::detect_report ( const byte_view& view, info_report& out ) {

	base::list < finding > found;

	detect ( view, found );

	finding_kind order [ ] = { finding_kind::FORMAT, finding_kind::COMPILER, finding_kind::LINKER, finding_kind::LANGUAGE, finding_kind::PACKER, finding_kind::PROTECTOR, finding_kind::INSTALLER, finding_kind::HEURISTIC };

	for ( finding_kind kind : order ) {

		bool first = true;

		for ( const finding& entry : found ) {

			if ( entry.kind != kind )
				continue;

			if ( first )
				add_heading ( out, finding_word ( kind ) );

			add_field ( out, entry.name.get ( ), L"", entry.evidence.get ( ) );
			first = false;

		}

	}

}
