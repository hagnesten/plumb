#include "inspect/elf/elf.h"
#include "inspect/entropy/entropy.h"

bool inspect::open_elf ( const byte_view& view, elf_image& out ) {

	if ( u32 ( view, 0 ) != 0x464C457F )
		return false;

	uint8_t width = u8 ( view, 4 );
	uint8_t order = u8 ( view, 5 );

	if ( ( width != 1 && width != 2 ) || ( order != 1 && order != 2 ) )
		return false;

	out.view = view;
	out.wide = width == 2;
	out.big = order == 2;
	out.type = u16 ( view, 16, out.big );
	out.machine = u16 ( view, 18, out.big );

	if ( out.wide ) {

		out.entry = u64 ( view, 24, out.big );
		out.program_at = u64 ( view, 32, out.big );
		out.sections_at = u64 ( view, 40, out.big );
		out.program_size = u16 ( view, 54, out.big );
		out.programs = u16 ( view, 56, out.big );
		out.section_size = u16 ( view, 58, out.big );
		out.sections = u16 ( view, 60, out.big );
		out.names_index = u16 ( view, 62, out.big );

	} else {

		out.entry = u32 ( view, 24, out.big );
		out.program_at = u32 ( view, 28, out.big );
		out.sections_at = u32 ( view, 32, out.big );
		out.program_size = u16 ( view, 42, out.big );
		out.programs = u16 ( view, 44, out.big );
		out.section_size = u16 ( view, 46, out.big );
		out.sections = u16 ( view, 48, out.big );
		out.names_index = u16 ( view, 50, out.big );

	}

	if ( !in_range ( view, out.sections_at, static_cast < uint64_t > ( out.sections ) * out.section_size ) )
		out.sections = 0;

	if ( !in_range ( view, out.program_at, static_cast < uint64_t > ( out.programs ) * out.program_size ) )
		out.programs = 0;

	return true;

}

bool inspect::elf_section_at ( const elf_image& image, int32_t index, elf_section& out ) {

	if ( index < 0 || index >= image.sections )
		return false;

	const byte_view& v = image.view;
	uint64_t at = image.sections_at + static_cast < uint64_t > ( index ) * image.section_size;
	bool b = image.big;

	out.name = u32 ( v, at, b );
	out.type = u32 ( v, at + 4, b );

	if ( image.wide ) {

		out.flags = u64 ( v, at + 8, b );
		out.address = u64 ( v, at + 16, b );
		out.offset = u64 ( v, at + 24, b );
		out.size = u64 ( v, at + 32, b );
		out.link = u32 ( v, at + 40, b );
		out.info = u32 ( v, at + 44, b );
		out.entry_size = u64 ( v, at + 56, b );

	} else {

		out.flags = u32 ( v, at + 8, b );
		out.address = u32 ( v, at + 12, b );
		out.offset = u32 ( v, at + 16, b );
		out.size = u32 ( v, at + 20, b );
		out.link = u32 ( v, at + 24, b );
		out.info = u32 ( v, at + 28, b );
		out.entry_size = u32 ( v, at + 36, b );

	}

	return true;

}

void inspect::elf_section_name ( const elf_image& image, const elf_section& section, base::writer& out ) {

	elf_section names;

	if ( elf_section_at ( image, image.names_index, names ) && section.name < names.size )
		ascii_at ( image.view, names.offset + section.name, names.size - section.name, out );

}

int32_t inspect::elf_find_section ( const elf_image& image, const wchar_t* name, elf_section& out ) {

	for ( int32_t i = 0; i < image.sections; i++ ) {

		base::writer text;

		if ( !elf_section_at ( image, i, out ) )
			break;

		elf_section_name ( image, out, text );

		const wchar_t* a = text.text ( );
		int32_t k = 0;

		while ( a [ k ] && a [ k ] == name [ k ] )
			k++;

		if ( a [ k ] == name [ k ] )
			return i;

	}

	return -1;

}

const wchar_t* inspect::elf_machine_word ( uint16_t machine ) {

	switch ( machine ) {

		case 3: return L"x86";
		case 8: return L"MIPS";
		case 20: return L"PowerPC";
		case 21: return L"PowerPC 64";
		case 40: return L"ARM";
		case 42: return L"SuperH";
		case 50: return L"IA-64";
		case 62: return L"x86-64";
		case 183: return L"AArch64";
		case 243: return L"RISC-V";
		case 247: return L"BPF";
		case 258: return L"LoongArch";
		default: return L"unknown";

	}

}

void inspect::elf_headers ( const elf_image& image, info_report& out ) {

	const byte_view& v = image.view;
	bool b = image.big;
	uint32_t word = image.wide ? 8 : 4;
	const wchar_t* const types [ ] = { L"None", L"Relocatable object", L"Executable", L"Shared object or PIE", L"Core dump" };
	const wchar_t* const abis [ ] = { L"System V", L"HP-UX", L"NetBSD", L"Linux", L"GNU Hurd", L"", L"Solaris", L"AIX", L"IRIX", L"FreeBSD", L"Tru64", L"Modesto", L"OpenBSD" };
	uint8_t abi = u8 ( v, 7 );

	add_heading ( out, L"Identification" );
	add_raw ( out, v, L"EI_MAG", 0, 4, L"\\x7FELF" );
	add_raw ( out, v, L"EI_CLASS", 4, 1, image.wide ? L"64-bit" : L"32-bit" );
	add_raw ( out, v, L"EI_DATA", 5, 1, b ? L"big endian" : L"little endian" );
	add_raw ( out, v, L"EI_VERSION", 6, 1, L"" );
	add_raw ( out, v, L"EI_OSABI", 7, 1, abi < 13 ? abis [ abi ] : L"" );
	add_raw ( out, v, L"EI_ABIVERSION", 8, 1, L"" );

	add_heading ( out, L"ELF header" );

	{

		info_row& row = add_number ( out, L"e_type", image.type, 4, image.type < 5 ? types [ image.type ] : L"" );

		row.offset = 16;
		row.size = 2;
		row.located = true;

	}

	{

		info_row& row = add_number ( out, L"e_machine", image.machine, 4, elf_machine_word ( image.machine ) );

		row.offset = 18;
		row.size = 2;
		row.located = true;

	}

	auto field = [ & ] ( const wchar_t* name, uint64_t at, uint32_t size, const wchar_t* meaning ) {

		uint64_t value = size == 2 ? u16 ( v, at, b ) : ( size == 4 ? u32 ( v, at, b ) : u64 ( v, at, b ) );
		info_row& row = add_number ( out, name, value, static_cast < int32_t > ( size * 2 ), meaning );

		row.offset = at;
		row.size = size;
		row.located = true;

	};

	field ( L"e_version", 20, 4, L"" );
	field ( L"e_entry", 24, word, L"Entry point address" );
	field ( L"e_phoff", 24 + word, word, L"Program header table offset" );
	field ( L"e_shoff", 24 + word * 2, word, L"Section header table offset" );
	field ( L"e_flags", 24 + word * 3, 4, L"" );
	field ( L"e_ehsize", 28 + word * 3, 2, L"" );
	field ( L"e_phentsize", 30 + word * 3, 2, L"" );
	field ( L"e_phnum", 32 + word * 3, 2, L"" );
	field ( L"e_shentsize", 34 + word * 3, 2, L"" );
	field ( L"e_shnum", 36 + word * 3, 2, L"" );
	field ( L"e_shstrndx", 38 + word * 3, 2, L"" );

	elf_section dynamic;

	if ( elf_find_section ( image, L".dynamic", dynamic ) >= 0 ) {

		elf_section strings;
		bool have_strings = elf_section_at ( image, static_cast < int32_t > ( dynamic.link ), strings );
		uint64_t step = image.wide ? 16 : 8;

		add_heading ( out, L"Dynamic section" );

		for ( uint64_t at = dynamic.offset; at + step <= dynamic.offset + dynamic.size && in_range ( v, at, step ); at += step ) {

			uint64_t tag = image.wide ? u64 ( v, at, b ) : u32 ( v, at, b );
			uint64_t value = image.wide ? u64 ( v, at + 8, b ) : u32 ( v, at + 4, b );

			if ( !tag )
				break;

			const wchar_t* name = nullptr;
			bool text = false;

			switch ( tag ) {

				case 1: name = L"NEEDED"; text = true; break;
				case 5: name = L"STRTAB"; break;
				case 6: name = L"SYMTAB"; break;
				case 12: name = L"INIT"; break;
				case 13: name = L"FINI"; break;
				case 14: name = L"SONAME"; text = true; break;
				case 15: name = L"RPATH"; text = true; break;
				case 16: name = L"SYMBOLIC"; break;
				case 20: name = L"PLTREL"; break;
				case 23: name = L"JMPREL"; break;
				case 24: name = L"BIND_NOW"; break;
				case 25: name = L"INIT_ARRAY"; break;
				case 26: name = L"FINI_ARRAY"; break;
				case 27: name = L"INIT_ARRAYSZ"; break;
				case 28: name = L"FINI_ARRAYSZ"; break;
				case 29: name = L"RUNPATH"; text = true; break;
				case 30: name = L"FLAGS"; break;
				case 0x6FFFFEF5: name = L"GNU_HASH"; break;
				case 0x6FFFFFFB: name = L"FLAGS_1"; break;
				case 0x6FFFFFFE: name = L"VERNEED"; break;
				case 0x6FFFFFF0: name = L"VERSYM"; break;
				default: break;

			}

			if ( !name )
				continue;

			base::writer meaning;

			if ( text && have_strings && value < strings.size )
				ascii_at ( v, strings.offset + value, strings.size - value, meaning );
			else if ( tag == 30 ) {

				const uint64_t bits [ ] = { 1, 2, 4, 8, 16 };
				const wchar_t* const names [ ] = { L"ORIGIN", L"SYMBOLIC", L"TEXTREL", L"BIND_NOW", L"STATIC_TLS" };

				flag_names ( value, bits, names, 5, meaning );

			} else if ( tag == 0x6FFFFFFB ) {

				const uint64_t bits [ ] = { 1, 8, 0x8000000 };
				const wchar_t* const names [ ] = { L"NOW", L"NODELETE", L"PIE" };

				flag_names ( value, bits, names, 3, meaning );

			}

			info_row& row = add_number ( out, name, value, image.wide ? 16 : 8, meaning.text ( ) );

			row.offset = at;
			row.size = static_cast < uint32_t > ( step );
			row.located = true;

		}

	}

}

void inspect::elf_sections ( const elf_image& image, info_report& out ) {

	const byte_view& v = image.view;
	bool b = image.big;

	if ( image.programs ) {

		add_heading ( out, L"Program headers" );

		for ( int32_t i = 0; i < image.programs; i++ ) {

			uint64_t at = image.program_at + static_cast < uint64_t > ( i ) * image.program_size;
			uint32_t type = u32 ( v, at, b );
			uint32_t flags = image.wide ? u32 ( v, at + 4, b ) : u32 ( v, at + 24, b );
			uint64_t offset = image.wide ? u64 ( v, at + 8, b ) : u32 ( v, at + 4, b );
			uint64_t address = image.wide ? u64 ( v, at + 16, b ) : u32 ( v, at + 8, b );
			uint64_t file_size = image.wide ? u64 ( v, at + 32, b ) : u32 ( v, at + 16, b );
			uint64_t memory_size = image.wide ? u64 ( v, at + 40, b ) : u32 ( v, at + 20, b );
			const wchar_t* name = L"OTHER";

			switch ( type ) {

				case 0: name = L"NULL"; break;
				case 1: name = L"LOAD"; break;
				case 2: name = L"DYNAMIC"; break;
				case 3: name = L"INTERP"; break;
				case 4: name = L"NOTE"; break;
				case 6: name = L"PHDR"; break;
				case 7: name = L"TLS"; break;
				case 0x6474E550: name = L"GNU_EH_FRAME"; break;
				case 0x6474E551: name = L"GNU_STACK"; break;
				case 0x6474E552: name = L"GNU_RELRO"; break;
				case 0x6474E553: name = L"GNU_PROPERTY"; break;
				default: break;

			}

			base::writer value;
			base::writer meaning;

			value.hex ( address, image.wide ? 16 : 8 );
			meaning.add ( flags & 4 ? L"R" : L"-" ).add ( flags & 2 ? L"W" : L"-" ).add ( flags & 1 ? L"X" : L"-" );
			meaning.add ( L"  file " ).hex ( offset, 0 ).add ( L" +" ).hex ( file_size, 0 ).add ( L"  memory +" ).hex ( memory_size, 0 );

			if ( type == 3 ) {

				meaning.add ( L"  " );
				ascii_at ( v, offset, file_size, meaning );

			}

			if ( type == 0x6474E551 && ( flags & 1 ) )
				meaning.add ( L"  executable stack" );

			info_row& row = add_field ( out, name, value.text ( ), meaning.text ( ) );

			row.offset = at;
			row.size = image.program_size;
			row.located = true;

		}

	}

	if ( !image.sections ) {

		add_text ( out, L"No section headers." );

		return;

	}

	add_heading ( out, L"Section headers" );

	for ( int32_t i = 1; i < image.sections; i++ ) {

		elf_section section;

		if ( !elf_section_at ( image, i, section ) )
			break;

		base::writer name;
		base::writer value;
		base::writer meaning;
		const wchar_t* const types [ ] = { L"NULL", L"PROGBITS", L"SYMTAB", L"STRTAB", L"RELA", L"HASH", L"DYNAMIC", L"NOTE", L"NOBITS", L"REL", L"SHLIB", L"DYNSYM", L"", L"", L"INIT_ARRAY", L"FINI_ARRAY" };

		elf_section_name ( image, section, name );

		if ( !name.size ( ) )
			name.add ( L"(unnamed)" );

		value.hex ( section.address, image.wide ? 16 : 8 );
		meaning.add ( section.type < 16 ? types [ section.type ] : L"OS" ).add ( L"  " );
		meaning.add ( section.flags & 2 ? L"A" : L"" ).add ( section.flags & 1 ? L"W" : L"" ).add ( section.flags & 4 ? L"X" : L"" );
		meaning.add ( L"  file " ).hex ( section.offset, 0 ).add ( L" +" ).hex ( section.size, 0 );

		if ( section.type != 8 && section.size && in_range ( v, section.offset, section.size ) )
			meaning.add ( L"  entropy " ).fixed ( shannon ( v.data + section.offset, section.size ), 2 );

		info_row& row = add_field ( out, name.text ( ), value.text ( ), meaning.text ( ) );

		row.offset = image.sections_at + static_cast < uint64_t > ( i ) * image.section_size;
		row.size = image.section_size;
		row.located = true;

	}

}

void inspect::elf_imports ( const elf_image& image, info_report& out ) {

	const byte_view& v = image.view;
	elf_section dynamic;
	int32_t libraries = 0;

	if ( elf_find_section ( image, L".dynamic", dynamic ) >= 0 ) {

		elf_section strings;
		bool have = elf_section_at ( image, static_cast < int32_t > ( dynamic.link ), strings );
		uint64_t step = image.wide ? 16 : 8;

		add_heading ( out, L"Needed libraries" );

		for ( uint64_t at = dynamic.offset; have && at + step <= dynamic.offset + dynamic.size && in_range ( v, at, step ); at += step ) {

			uint64_t tag = image.wide ? u64 ( v, at, image.big ) : u32 ( v, at, image.big );
			uint64_t value = image.wide ? u64 ( v, at + 8, image.big ) : u32 ( v, at + 4, image.big );

			if ( !tag )
				break;

			if ( tag != 1 || value >= strings.size )
				continue;

			base::writer name;

			ascii_at ( v, strings.offset + value, strings.size - value, name );
			add_field ( out, name.text ( ), L"", L"DT_NEEDED" );
			libraries++;

		}

	}

	elf_section symbols;
	int32_t functions = 0;

	if ( elf_find_section ( image, L".dynsym", symbols ) >= 0 ) {

		elf_section strings;
		bool have = elf_section_at ( image, static_cast < int32_t > ( symbols.link ), strings );
		uint64_t step = image.wide ? 24 : 16;

		add_heading ( out, L"Imported symbols" );

		for ( uint64_t at = symbols.offset + step; have && at + step <= symbols.offset + symbols.size && in_range ( v, at, step ); at += step ) {

			uint32_t name_at = u32 ( v, at, image.big );
			uint8_t info = image.wide ? u8 ( v, at + 4 ) : u8 ( v, at + 12 );
			uint16_t index = image.wide ? u16 ( v, at + 6, image.big ) : u16 ( v, at + 14, image.big );

			if ( index != 0 || name_at >= strings.size )
				continue;

			base::writer name;

			ascii_at ( v, strings.offset + name_at, strings.size - name_at, name );

			if ( !name.size ( ) )
				continue;

			const wchar_t* kind = ( info & 15 ) == 2 ? L"function" : ( ( info & 15 ) == 1 ? L"object" : L"symbol" );
			const wchar_t* binding = ( info >> 4 ) == 2 ? L", weak" : L"";
			base::writer meaning;

			meaning.add ( kind ).add ( binding );

			info_row& row = add_field ( out, name.text ( ), L"", meaning.text ( ) );

			row.offset = at;
			row.size = static_cast < uint32_t > ( step );
			row.located = true;
			functions++;

		}

	}

	if ( !libraries && !functions )
		add_text ( out, L"No dynamic imports. The file is static or stripped of its dynamic section." );

}

void inspect::elf_exports ( const elf_image& image, info_report& out ) {

	const byte_view& v = image.view;
	elf_section symbols;
	int32_t shown = 0;

	if ( elf_find_section ( image, L".dynsym", symbols ) < 0 && elf_find_section ( image, L".symtab", symbols ) < 0 ) {

		add_text ( out, L"No symbol table." );

		return;

	}

	elf_section strings;
	bool have = elf_section_at ( image, static_cast < int32_t > ( symbols.link ), strings );
	uint64_t step = image.wide ? 24 : 16;

	add_heading ( out, L"Exported symbols" );

	for ( uint64_t at = symbols.offset + step; have && at + step <= symbols.offset + symbols.size && in_range ( v, at, step ) && shown < 20000; at += step ) {

		uint32_t name_at = u32 ( v, at, image.big );
		uint8_t info = image.wide ? u8 ( v, at + 4 ) : u8 ( v, at + 12 );
		uint16_t index = image.wide ? u16 ( v, at + 6, image.big ) : u16 ( v, at + 14, image.big );
		uint64_t value = image.wide ? u64 ( v, at + 8, image.big ) : u32 ( v, at + 4, image.big );
		uint64_t size = image.wide ? u64 ( v, at + 16, image.big ) : u32 ( v, at + 8, image.big );

		if ( index == 0 || ( info >> 4 ) == 0 || name_at >= strings.size )
			continue;

		base::writer name;
		base::writer number;
		base::writer meaning;

		ascii_at ( v, strings.offset + name_at, strings.size - name_at, name );

		if ( !name.size ( ) )
			continue;

		number.hex ( value, image.wide ? 16 : 8 );
		meaning.add ( ( info & 15 ) == 2 ? L"function" : ( ( info & 15 ) == 1 ? L"object" : L"symbol" ) ).add ( L", " ).number ( static_cast < int64_t > ( size ) ).add ( L" bytes" );

		if ( ( info >> 4 ) == 2 )
			meaning.add ( L", weak" );

		info_row& row = add_field ( out, name.text ( ), number.text ( ), meaning.text ( ) );

		row.offset = at;
		row.size = static_cast < uint32_t > ( step );
		row.located = true;
		shown++;

	}

	if ( !shown )
		add_text ( out, L"No exported symbols." );

}

void inspect::elf_relocations ( const elf_image& image, info_report& out ) {

	bool any = false;

	for ( int32_t i = 1; i < image.sections; i++ ) {

		elf_section section;

		if ( !elf_section_at ( image, i, section ) )
			break;

		if ( section.type != 4 && section.type != 9 )
			continue;

		uint64_t step = section.entry_size ? section.entry_size : ( image.wide ? ( section.type == 4 ? 24 : 16 ) : ( section.type == 4 ? 12 : 8 ) );
		uint64_t count = section.size / step;
		uint32_t kinds [ 64 ] = { };
		uint32_t other = 0;

		for ( uint64_t k = 0; k < count && k < 1000000; k++ ) {

			uint64_t at = section.offset + k * step;
			uint64_t info = image.wide ? u64 ( image.view, at + 8, image.big ) : u32 ( image.view, at + 4, image.big );
			uint32_t type = image.wide ? static_cast < uint32_t > ( info & 0xFFFFFFFF ) : static_cast < uint32_t > ( info & 0xFF );

			if ( type < 64 )
				kinds [ type ]++;
			else
				other++;

		}

		base::writer name;
		base::writer value;
		base::writer meaning;

		elf_section_name ( image, section, name );
		value.number ( static_cast < int64_t > ( count ) ).add ( L" entries" );

		for ( int32_t t = 0; t < 64; t++ ) {

			if ( kinds [ t ] )
				meaning.add ( L"type " ).number ( t ).add ( L": " ).number ( kinds [ t ] ).add ( L"  " );

		}

		if ( other )
			meaning.add ( L"other: " ).number ( other );

		if ( !any )
			add_heading ( out, L"Relocation sections" );

		info_row& row = add_field ( out, name.text ( ), value.text ( ), meaning.text ( ) );

		row.offset = section.offset;
		row.located = true;
		any = true;

	}

	if ( !any )
		add_text ( out, L"No relocation sections." );

}

void inspect::elf_notes ( const elf_image& image, info_report& out ) {

	const byte_view& v = image.view;
	bool any = false;

	for ( int32_t i = 0; i < image.programs; i++ ) {

		uint64_t at = image.program_at + static_cast < uint64_t > ( i ) * image.program_size;

		if ( u32 ( v, at, image.big ) != 4 )
			continue;

		uint64_t offset = image.wide ? u64 ( v, at + 8, image.big ) : u32 ( v, at + 4, image.big );
		uint64_t size = image.wide ? u64 ( v, at + 32, image.big ) : u32 ( v, at + 16, image.big );
		uint64_t cursor = offset;

		while ( cursor + 12 <= offset + size && in_range ( v, cursor, 12 ) ) {

			uint32_t name_size = u32 ( v, cursor, image.big );
			uint32_t desc_size = u32 ( v, cursor + 4, image.big );
			uint32_t type = u32 ( v, cursor + 8, image.big );
			uint64_t name_at = cursor + 12;
			uint64_t desc_at = name_at + ( ( name_size + 3 ) & ~3u );
			base::writer owner;
			base::writer value;
			const wchar_t* kind = L"note";

			ascii_at ( v, name_at, name_size, owner );

			bool gnu = owner.size ( ) == 3 && owner.text ( ) [ 0 ] == L'G';

			if ( gnu && type == 3 ) {

				kind = L"Build ID";

				for ( uint32_t k = 0; k < desc_size && k < 64; k++ )
					value.hex ( u8 ( v, desc_at + k ), 2 );

			} else if ( gnu && type == 1 && desc_size >= 16 ) {

				const wchar_t* const systems [ ] = { L"Linux", L"GNU Hurd", L"Solaris", L"FreeBSD" };
				uint32_t os = u32 ( v, desc_at, image.big );

				kind = L"ABI tag";
				value.add ( os < 4 ? systems [ os ] : L"?" ).add ( L" " ).number ( u32 ( v, desc_at + 4, image.big ) ).add ( L"." ).number ( u32 ( v, desc_at + 8, image.big ) ).add ( L"." ).number ( u32 ( v, desc_at + 12, image.big ) );

			} else if ( gnu && type == 5 ) {

				kind = L"GNU property";

				uint32_t property = u32 ( v, desc_at, image.big );
				uint32_t flags = u32 ( v, desc_at + 8, image.big );

				if ( property == 0xC0000002 ) {

					const uint64_t bits [ ] = { 1, 2 };
					const wchar_t* const names [ ] = { L"IBT", L"SHSTK" };

					value.add ( L"x86 features: " );
					flag_names ( flags, bits, names, 2, value );

				} else if ( property == 0xC0000000 ) {

					const uint64_t bits [ ] = { 1, 2 };
					const wchar_t* const names [ ] = { L"BTI", L"PAC" };

					value.add ( L"AArch64 features: " );
					flag_names ( flags, bits, names, 2, value );

				} else
					value.add ( L"type " ).hex ( property, 8 );

			} else
				value.add ( L"type " ).number ( type ).add ( L", " ).number ( desc_size ).add ( L" bytes" );

			if ( !any )
				add_heading ( out, L"Notes" );

			info_row& row = add_field ( out, kind, value.text ( ), owner.text ( ) );

			row.offset = cursor;
			row.located = true;
			any = true;
			cursor = desc_at + ( ( desc_size + 3 ) & ~3u );

		}

	}

	elf_section link;

	if ( elf_find_section ( image, L".gnu_debuglink", link ) >= 0 ) {

		base::writer name;

		ascii_at ( v, link.offset, link.size, name );
		add_heading ( out, L"Separate debug file" );
		add_field ( out, L".gnu_debuglink", name.text ( ), L"debug info lives in this file" );
		any = true;

	}

	elf_section comment;

	if ( elf_find_section ( image, L".comment", comment ) >= 0 ) {

		add_heading ( out, L"Compiler comment" );

		uint64_t at = comment.offset;

		while ( at < comment.offset + comment.size && in_range ( v, at, 1 ) ) {

			base::writer text;

			ascii_at ( v, at, comment.offset + comment.size - at, text );

			if ( text.size ( ) )
				add_field ( out, L".comment", text.text ( ), L"" );

			at += static_cast < uint64_t > ( text.size ( ) ) + 1;

		}

		any = true;

	}

	elf_section debug;

	if ( elf_find_section ( image, L".debug_info", debug ) >= 0 ) {

		base::writer value;

		value.number ( static_cast < int64_t > ( debug.size ) ).add ( L" bytes" );
		add_heading ( out, L"DWARF" );
		add_field ( out, L".debug_info", value.text ( ), L"full debug information present" );
		any = true;

	}

	if ( !any )
		add_text ( out, L"No notes or debug information." );

}
