#include "inspect/detect/detect.h"
#include "inspect/pe/pe.h"
#include "inspect/elf/elf.h"
#include "inspect/macho/macho.h"
#include "inspect/der/der.h"
#include "inspect/entropy/entropy.h"
#include "base/bytes/bytes.h"

const inspect::text_mark inspect::text_marks [ text_mark_count ] = {

	{ "UPX!", finding_kind::PACKER, L"UPX" },
	{ "NullsoftInst", finding_kind::INSTALLER, L"NSIS" },
	{ "Inno Setup Setup Data", finding_kind::INSTALLER, L"Inno Setup" },
	{ "MEI\x0C\x0B\x0A\x0B\x0E", finding_kind::PACKER, L"PyInstaller" },
	{ "_MEIPASS", finding_kind::PACKER, L"PyInstaller" },
	{ "AU3!EA06", finding_kind::LANGUAGE, L"AutoIt" },
	{ "Go build ID: \"", finding_kind::LANGUAGE, L"Go" },
	{ "runtime.gopanic", finding_kind::LANGUAGE, L"Go" },
	{ "/rustc/", finding_kind::LANGUAGE, L"Rust" },
	{ "rust_panic", finding_kind::LANGUAGE, L"Rust" },
	{ "GCC: (", finding_kind::COMPILER, L"GCC" },
	{ "clang version ", finding_kind::COMPILER, L"Clang" },
	{ "Mingw-w64 runtime failure", finding_kind::COMPILER, L"MinGW-w64" },
	{ "Embarcadero Delphi", finding_kind::COMPILER, L"Delphi" },
	{ "SOFTWARE\\Borland\\Delphi", finding_kind::COMPILER, L"Delphi" },
	{ "FPC 3.", finding_kind::COMPILER, L"Free Pascal" },
	{ "NimMain", finding_kind::LANGUAGE, L"Nim" },
	{ "swift_retain", finding_kind::LANGUAGE, L"Swift" },
	{ "_CorExeMain", finding_kind::LANGUAGE, L".NET" },
	{ "VMProtect begin", finding_kind::PROTECTOR, L"VMProtect" },
	{ "PECompact2", finding_kind::PACKER, L"PECompact" },
	{ "aPLib v", finding_kind::PACKER, L"aPLib" },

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

			uint16_t best = 0;
			bool cpp = false;

			for ( const rich_entry& entry : rich.entries ) {

				bool compiler = ( entry.product >= 0x0104 && entry.product <= 0x010E ) || entry.product == 0x00DE || entry.product == 0x00DF || entry.product == 0x00CC || entry.product == 0x00CD || entry.product == 0x00AA || entry.product == 0x00AB || entry.product == 0x0083 || entry.product == 0x0084;

				if ( compiler && entry.build > best )
					best = entry.build;

				if ( compiler && ( entry.product & 1 ) == ( entry.product >= 0x0104 ? 1 : 0 ) )
					cpp = true;

			}

			base::writer name;
			base::writer evidence;
			const wchar_t* studio = rich_studio ( best );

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

			if ( base::find_text ( view.data + section.offset, section.size, "GCC: (" ) >= 0 )
				add_finding ( out, finding_kind::COMPILER, L"GCC", L".comment" );

			if ( base::find_text ( view.data + section.offset, section.size, "clang version" ) >= 0 )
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

		int64_t at = base::find_text ( view.data, scan, mark.text );

		if ( at < 0 )
			continue;

		base::writer evidence;

		evidence.add ( L"\"" );

		for ( int32_t i = 0; mark.text [ i ]; i++ )
			evidence.add ( mark.text [ i ] >= 32 && mark.text [ i ] < 127 ? static_cast < wchar_t > ( mark.text [ i ] ) : L'.' );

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
