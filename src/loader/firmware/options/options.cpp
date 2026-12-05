#include "loader/firmware/options/options.h"
#include "base/strings/strings.h"

const loader::raw_machine_name loader::raw_machine_names [ ] = {
	{ L"x86", machine::X86, false, false, false, 0 },
	{ L"i386", machine::X86, false, false, false, 0 },
	{ L"x86-16", machine::X86, false, false, false, 16 },
	{ L"8086", machine::X86, false, false, false, 16 },
	{ L"x64", machine::X64, true, false, false, 0 },
	{ L"x86-64", machine::X64, true, false, false, 0 },
	{ L"amd64", machine::X64, true, false, false, 0 },
	{ L"arm", machine::ARM, false, false, false, 0 },
	{ L"arm32", machine::ARM, false, false, false, 0 },
	{ L"thumb", machine::ARM, false, false, true, 0 },
	{ L"cortex-m", machine::ARM, false, false, true, 0 },
	{ L"arm64", machine::ARM64, true, false, false, 0 },
	{ L"aarch64", machine::ARM64, true, false, false, 0 },
	{ L"riscv32", machine::RISCV, false, false, false, 0 },
	{ L"rv32", machine::RISCV, false, false, false, 0 },
	{ L"riscv64", machine::RISCV, true, false, false, 0 },
	{ L"rv64", machine::RISCV, true, false, false, 0 },
	{ L"riscv", machine::RISCV, true, false, false, 0 },
	{ L"mips", machine::MIPS, false, true, false, 0 },
	{ L"mipsel", machine::MIPS, false, false, false, 0 },
	{ L"mips64", machine::MIPS, true, true, false, 0 },
	{ L"mips64el", machine::MIPS, true, false, false, 0 },
	{ L"ppc", machine::PPC, false, true, false, 0 },
	{ L"powerpc", machine::PPC, false, true, false, 0 },
	{ L"ppc64", machine::PPC, true, true, false, 0 },
	{ L"ppc64le", machine::PPC, true, false, false, 0 },
	{ L"8051", machine::I8051, false, false, false, 0 },
	{ L"i8051", machine::I8051, false, false, false, 0 },
	{ L"mcs51", machine::I8051, false, false, false, 0 },
	{ L"avr", machine::AVR, false, false, false, 0 },
	{ L"6502", machine::M6502, false, false, false, 0 },
	{ L"m6502", machine::M6502, false, false, false, 0 },
	{ L"65c02", machine::M65C02, false, false, false, 0 },
	{ L"65816", machine::M65816, false, false, false, 0 },
	{ L"65c816", machine::M65816, false, false, false, 0 },
	{ L"z80", machine::Z80, false, false, false, 0 },
	{ L"sm83", machine::SM83, false, false, false, 0 },
	{ L"gb", machine::SM83, false, false, false, 0 },
	{ L"lr35902", machine::SM83, false, false, false, 0 },
	{ L"msp430", machine::MSP430, false, false, false, 0 },
	{ L"msp430x", machine::MSP430, false, false, false, 0 },
	{ L"ebpf", machine::EBPF, false, false, false, 0 },
	{ L"bpf", machine::EBPF, false, false, false, 0 },
	{ L"bpfel", machine::EBPF, false, false, false, 0 },
	{ L"bpfeb", machine::EBPF, false, true, false, 0 },
	{ L"ebpfeb", machine::EBPF, false, true, false, 0 },
	{ L"cbpf", machine::CBPF, false, false, false, 0 },
	{ L"m68k", machine::M68K, false, true, false, 3 },
	{ L"68000", machine::M68K, false, true, false, 1 },
	{ L"68010", machine::M68K, false, true, false, 2 },
	{ L"68020", machine::M68K, false, true, false, 3 },
	{ L"68030", machine::M68K, false, true, false, 4 },
	{ L"68040", machine::M68K, false, true, false, 5 },
	{ L"cf-isaa", machine::M68K, false, true, false, 6 },
	{ L"cf-isab", machine::M68K, false, true, false, 7 },
	{ L"coldfire", machine::M68K, false, true, false, 8 },
	{ L"cf-isac", machine::M68K, false, true, false, 8 },
	{ L"sh4", machine::SH, false, false, false, 4 },
	{ L"sh", machine::SH, false, false, false, 4 },
	{ L"sh4eb", machine::SH, false, true, false, 4 },
	{ L"sh2", machine::SH, false, true, false, 2 },
	{ L"sh2le", machine::SH, false, false, false, 2 },
	{ L"sparc", machine::SPARC, false, true, false, 0 },
	{ L"sparcv8", machine::SPARC, false, true, false, 0 },
	{ L"sparcv9", machine::SPARC, true, true, false, 0 },
	{ L"sparc64", machine::SPARC, true, true, false, 0 },
	{ L"xtensa", machine::XTENSA, false, false, false, 0 },
	{ L"esp32", machine::XTENSA, false, false, false, 0 },
	{ L"esp8266", machine::XTENSA, false, false, false, 0 },
	{ L"loongarch64", machine::LOONGARCH, true, false, false, 0 },
	{ L"la64", machine::LOONGARCH, true, false, false, 0 },
	{ L"nios2", machine::NIOS2, false, false, false, 0 },
	{ L"niosii", machine::NIOS2, false, false, false, 0 },
	{ L"pic16", machine::PIC, false, false, false, 0 },
	{ L"pic", machine::PIC, false, false, false, 0 },
	{ L"v850", machine::V850, false, false, false, 0 },
	{ L"rh850", machine::V850, false, false, false, 0 },
	{ L"m32r", machine::M32R, false, true, false, 0 },
	{ L"s390x", machine::S390X, true, true, false, 0 },
	{ L"systemz", machine::S390X, true, true, false, 0 },
	{ L"arc", machine::ARC, false, false, false, 0 },
	{ L"arcv2", machine::ARC, false, false, false, 0 },
	{ L"hexagon", machine::HEXAGON, false, false, false, 0 },
	{ L"qdsp6", machine::HEXAGON, false, false, false, 0 },
	{ L"tricore", machine::TRICORE, false, false, false, 0 },
	{ L"aurix", machine::TRICORE, false, false, false, 0 }
};

const int32_t loader::raw_machine_count = static_cast < int32_t > ( sizeof ( raw_machine_names ) / sizeof ( raw_machine_names [ 0 ] ) );

const loader::raw_machine_name* loader::raw_machine_named ( const wchar_t* name ) {

	for ( int32_t i = 0; name && i < raw_machine_count; i++ ) {

		if ( !base::compare_folded ( raw_machine_names [ i ].name, name ) )
			return &raw_machine_names [ i ];

	}

	return nullptr;

}

bool loader::raw_apply_machine ( const wchar_t* name, raw_options& out ) {

	const raw_machine_name* found = raw_machine_named ( name );

	if ( !found )
		return false;

	out.arch = found->arch;
	out.wide = found->wide;
	out.thumb = found->thumb;
	out.bits = found->bits;
	out.has_arch = true;

	if ( !out.has_order )
		out.big = found->big;

	return true;

}

bool loader::raw_options_parse ( const wchar_t* text, raw_options& out, base::writer& problem ) {

	out = raw_options ( );

	const wchar_t* machine_word = nullptr;
	wchar_t machine_text [ 32 ] = { };
	bool order_big = false;
	bool order_set = false;
	int32_t numbers = 0;

	while ( text && *text ) {

		while ( *text == L' ' || *text == L',' || *text == L'\t' )
			text++;

		if ( !*text )
			break;

		wchar_t token [ 64 ];
		int32_t length = 0;

		while ( *text && *text != L' ' && *text != L',' && *text != L'\t' ) {

			if ( length < 63 )
				token [ length++ ] = *text;

			text++;

		}

		token [ length ] = 0;

		const wchar_t* value = token;
		int32_t slot = -1;

		if ( base::starts_with ( token, length, L"base=" ) ) {

			value = token + 5;
			slot = 0;

		} else if ( base::starts_with ( token, length, L"entry=" ) ) {

			value = token + 6;
			slot = 1;

		}

		if ( !base::compare_folded ( token, L"le" ) || !base::compare_folded ( token, L"little" ) ) {

			order_set = true;
			order_big = false;

			continue;

		}

		if ( !base::compare_folded ( token, L"be" ) || !base::compare_folded ( token, L"big" ) ) {

			order_set = true;
			order_big = true;

			continue;

		}

		bool numeric = slot >= 0 || ( !raw_machine_named ( token ) && ( ( value [ 0 ] >= L'0' && value [ 0 ] <= L'9' ) || value [ 0 ] == L'#' ) );

		if ( numeric ) {

			uint64_t number = 0;

			if ( !base::parse_hex ( value, number ) ) {

				problem.add ( L"\"" ).add ( token ).add ( L"\" isn't a hex address." );

				return false;

			}

			if ( slot < 0 )
				slot = numbers++;

			if ( slot == 0 ) {

				out.base = number;
				out.has_base = true;

			} else if ( slot == 1 ) {

				out.entry = number;
				out.has_entry = true;

			} else {

				problem.add ( L"Only a base and an entry address are read. \"" ).add ( token ).add ( L"\" is one too many." );

				return false;

			}

			continue;

		}

		if ( machine_word ) {

			problem.add ( L"Name one processor. Got \"" ).add ( machine_word ).add ( L"\" and \"" ).add ( token ).add ( L"\"." );

			return false;

		}

		base::copy_text ( token, machine_text, 32 );
		machine_word = machine_text;

	}

	if ( machine_word && !raw_apply_machine ( machine_word, out ) ) {

		problem.add ( L"Unknown processor \"" ).add ( machine_word ).add ( L"\". Known: " );
		raw_machine_list ( problem );
		problem.add ( L"." );

		return false;

	}

	if ( order_set ) {

		out.has_order = true;
		out.big = order_big;

	}

	if ( !machine_word && !out.has_base && !out.has_entry && !order_set ) {

		problem.add ( L"Type a processor and a base, like  arm64 0x80000  or  thumb 0x08000000 le." );

		return false;

	}

	return true;

}

void loader::raw_machine_list ( base::writer& out ) {

	for ( int32_t i = 0; i < raw_machine_count; i++ )
		out.add ( i ? L", " : L"" ).add ( raw_machine_names [ i ].name );

}

const wchar_t* loader::raw_machine_label ( const raw_options& options ) {

	for ( int32_t i = 0; i < raw_machine_count; i++ ) {

		const raw_machine_name& item = raw_machine_names [ i ];

		if ( item.arch == options.arch && item.wide == options.wide && item.thumb == options.thumb && item.bits == options.bits && ( item.arch != machine::MIPS || item.big == options.big ) && ( item.arch != machine::PPC || !item.wide || item.big == options.big ) && ( item.arch != machine::SH || item.big == options.big ) && ( item.arch != machine::EBPF || item.big == options.big ) )
			return item.name;

	}

	return L"data";

}

bool loader::raw_arguments ( binary& file, const wchar_t* arch, const wchar_t* place, base::writer& problem ) {

	if ( !arch && !place )
		return false;

	base::writer text;
	raw_options options;

	text.add ( arch ? arch : L"" ).add ( L" " ).add ( place ? place : L"" );

	if ( !raw_options_parse ( text.text ( ), options, problem ) )
		return false;

	if ( place || file.freestanding ( ) )
		return file.reload_raw ( options );

	if ( !options.has_arch || file.arch != machine::UNKNOWN )
		return false;

	file.arch = options.arch;

	return true;

}

void loader::raw_options_text ( const raw_options& options, base::writer& out ) {

	out.add ( options.has_arch ? raw_machine_label ( options ) : L"data" ).add ( L" at 0x" ).hex ( options.base ).add ( options.big ? L", big-endian" : L", little-endian" );

	if ( options.has_entry )
		out.add ( L", entry 0x" ).hex ( options.entry );

}