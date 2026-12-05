#include "loader/elf/elf.h"
#include "loader/core/notes/notes.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"
#include "loader/power/power.h"
#include "loader/kernel/kallsyms/kallsyms.h"
#include "loader/kernel/modules/modules.h"
#include "loader/android/oat/oat.h"

uint8_t loader::elf_reader::u8 ( uint64_t at ) const {

	return at < size ? data [ at ] : 0;

}

uint16_t loader::elf_reader::u16 ( uint64_t at ) const {

	if ( at + 2 > size )
		return 0;

	return big ? static_cast < uint16_t > ( ( data [ at ] << 8 ) | data [ at + 1 ] ) : static_cast < uint16_t > ( data [ at ] | ( data [ at + 1 ] << 8 ) );

}

uint32_t loader::elf_reader::u32 ( uint64_t at ) const {

	if ( at + 4 > size )
		return 0;

	uint32_t value = 0;

	for ( int32_t i = 0; i < 4; i++ )
		value |= static_cast < uint32_t > ( data [ at + static_cast < uint64_t > ( i ) ] ) << ( big ? ( 3 - i ) * 8 : i * 8 );

	return value;

}

uint64_t loader::elf_reader::u64 ( uint64_t at ) const {

	uint64_t low = u32 ( at );
	uint64_t high = u32 ( at + 4 );

	return big ? ( low << 32 ) | high : ( high << 32 ) | low;

}

uint64_t loader::elf_reader::word ( uint64_t at ) const {

	return wide ? u64 ( at ) : u32 ( at );

}

loader::machine loader::elf_machine_of ( uint16_t code ) {

	switch ( code ) {

		case 3:
			return machine::X86;

		case 62:
			return machine::X64;

		case 40:
			return machine::ARM;

		case 183:
			return machine::ARM64;

		case 243:
			return machine::RISCV;

		case 8:
		case 10:
			return machine::MIPS;

		case 20:
		case 21:
			return machine::PPC;

		case 83:
			return machine::AVR;

		case 105:
			return machine::MSP430;

		case 165:
			return machine::I8051;

		case 220:
			return machine::Z80;

		case 247:
			return machine::EBPF;

		case 6502:
			return machine::M6502;

		case 4:
			return machine::M68K;

		case 42:
			return machine::SH;

		case 2:
		case 18:
		case 43:
			return machine::SPARC;

		case 94:
			return machine::XTENSA;

		case 258:
			return machine::LOONGARCH;

		case 113:
			return machine::NIOS2;

		case 87:
		case 0x9080:
			return machine::V850;

		case 88:
		case 0x9041:
			return machine::M32R;

		case 22:
			return machine::S390X;

		case 93:
		case 195:
			return machine::ARC;

		case 164:
			return machine::HEXAGON;

		case 44:
			return machine::TRICORE;

		default:
			return machine::UNKNOWN;

	}

}

bool loader::elf_zero_based ( uint16_t code ) {

	return code == 83 || code == 105 || code == 165 || code == 220 || code == 6502;

}

const wchar_t* loader::elf_machine_name ( uint16_t code ) {

	switch ( code ) {

		case 2: return L"SPARC";
		case 3: return L"x86";
		case 4: return L"Motorola 68000";
		case 8: return L"MIPS";
		case 18: return L"SPARC32+";
		case 20: return L"PowerPC";
		case 21: return L"PowerPC64";
		case 22: return L"IBM S/390";
		case 40: return L"ARM";
		case 42: return L"SuperH";
		case 43: return L"SPARC V9";
		case 44: return L"TriCore";
		case 45: return L"ARC";
		case 87: return L"V850";
		case 88: return L"M32R";
		case 93: return L"ARCompact";
		case 113: return L"Nios II";
		case 195: return L"ARCv2";
		case 50: return L"IA-64";
		case 62: return L"x86-64";
		case 83: return L"AVR";
		case 94: return L"Xtensa";
		case 105: return L"MSP430";
		case 164: return L"Hexagon";
		case 165: return L"Intel 8051";
		case 183: return L"ARM64";
		case 220: return L"Zilog Z80";
		case 243: return L"RISC-V";
		case 247: return L"eBPF";
		case 258: return L"LoongArch";
		case 6502: return L"MOS 6502";
		default: return L"Unknown";

	}

}

bool loader::elf_jump_slot ( uint16_t code, uint32_t type ) {

	switch ( code ) {

		case 3:
		case 62:
			return type == 7;

		case 40:
			return type == 22;

		case 183:
			return type == 1026;

		case 243:
			return type == 5;

		case 8:
		case 10:
			return type == 127;

		case 20:
		case 21:
			return type == 21;

		case 2:
		case 18:
		case 43:
		case 4:
			return type == 21;

		case 42:
			return type == 164;

		case 94:
			return type == 4;

		case 258:
			return type == 5;

		default:
			return false;

	}

}

bool loader::elf_irelative ( uint16_t code, uint32_t type ) {

	switch ( code ) {

		case 3:
			return type == 42;

		case 62:
			return type == 37;

		case 40:
			return type == 160;

		case 183:
			return type == 1032;

		case 243:
			return type == 58;

		case 8:
		case 10:
			return type == 128;

		case 20:
			return type == 248;

		case 21:
			return type == 248;

		default:
			return false;

	}

}

bool loader::elf_data_slot ( uint16_t code, uint32_t type ) {

	switch ( code ) {

		case 3:
			return type == 6 || type == 1;

		case 62:
			return type == 6 || type == 1;

		case 40:
			return type == 21 || type == 2;

		case 183:
			return type == 1025 || type == 257;

		case 243:
			return type == 2;

		case 8:
		case 10:
			return type == 51;

		case 20:
		case 21:
			return type == 20;

		case 2:
		case 18:
		case 43:
		case 4:
			return type == 20;

		case 42:
			return type == 163;

		case 94:
			return type == 3;

		case 258:
			return type == 2;

		default:
			return false;

	}

}

bool loader::binary::parse_elf ( ) {

	if ( size < 52 || data [ 0 ] != 0x7F || data [ 1 ] != 'E' || data [ 2 ] != 'L' || data [ 3 ] != 'F' )
		return false;

	if ( ( data [ 4 ] != 1 && data [ 4 ] != 2 ) || ( data [ 5 ] != 1 && data [ 5 ] != 2 ) )
		return false;

	elf_reader r;

	r.data = data;
	r.size = size;
	r.wide = data [ 4 ] == 2;
	r.big = data [ 5 ] == 2;

	if ( r.wide && size < 64 )
		return false;

	elf_big = r.big;
	elf_type = r.u16 ( 16 );
	elf_machine = r.u16 ( 18 );
	type = r.wide ? format::ELF64 : format::ELF32;
	arch = elf_machine_of ( elf_machine );
	entry = r.word ( 24 );
	machine_flags = r.u32 ( r.wide ? 48 : 36 );

	if ( elf_machine == 40 && ( entry & 1 ) ) {

		entry &= ~1ull;
		thumb_entry = true;

		mapping& start = mappings.emplace ( );

		start.address = entry;
		start.kind = 't';

	}

	uint64_t program_offset = r.wide ? r.u64 ( 32 ) : r.u32 ( 28 );
	uint64_t section_offset = r.wide ? r.u64 ( 40 ) : r.u32 ( 32 );
	uint16_t header_bytes = r.u16 ( r.wide ? 52 : 40 );
	uint16_t program_entry = r.u16 ( r.wide ? 54 : 42 );
	uint16_t program_count = r.u16 ( r.wide ? 56 : 44 );
	uint16_t section_entry = r.u16 ( r.wide ? 58 : 46 );
	uint16_t section_count = r.u16 ( r.wide ? 60 : 48 );
	uint16_t names_index = r.u16 ( r.wide ? 62 : 50 );

	if ( program_count && ( program_offset >= size || program_offset + static_cast < uint64_t > ( program_entry ) * program_count > size ) )
		program_count = 0;

	if ( section_count && ( section_offset >= size || section_offset + static_cast < uint64_t > ( section_entry ) * section_count > size ) )
		section_count = 0;

	uint64_t lowest = ~0ull;
	uint64_t header_address = ~0ull;
	uint64_t dynamic_offset = 0;
	uint64_t dynamic_size = 0;
	bool interpreted = false;

	for ( uint16_t i = 0; i < program_count; i++ ) {

		uint64_t at = program_offset + static_cast < uint64_t > ( i ) * program_entry;
		uint32_t kind_code = r.u32 ( at );
		uint64_t offset = r.wide ? r.u64 ( at + 8 ) : r.u32 ( at + 4 );
		uint64_t vaddr = r.wide ? r.u64 ( at + 16 ) : r.u32 ( at + 8 );
		uint64_t filesz = r.wide ? r.u64 ( at + 32 ) : r.u32 ( at + 16 );

		if ( kind_code == 1 ) {

			lowest = base::min ( lowest, vaddr );

			if ( offset == 0 && filesz )
				header_address = vaddr;

		} else if ( kind_code == 2 ) {

			dynamic_offset = offset;
			dynamic_size = filesz;

		} else if ( kind_code == 3 )
			interpreted = true;

	}

	base = lowest == ~0ull ? 0 : lowest;

	if ( elf_type == 1 )
		base = relocatable_base;

	section& head = sections.emplace ( );

	head.name [ 0 ] = L'E';
	head.name [ 1 ] = L'L';
	head.name [ 2 ] = L'F';
	head.address = header_address == ~0ull ? base : header_address;
	head.size = header_address == ~0ull && elf_type == 2 && program_count ? 0 : header_bytes + static_cast < uint64_t > ( program_entry ) * program_count;
	head.raw = header_address == ~0ull ? 0 : base::min ( head.size, size );
	head.offset = 0;
	head.type = kind::HEADER;
	head.read = true;
	header_size = static_cast < uint32_t > ( head.size );

	base::list < elf_section_header > shdrs;

	for ( uint16_t i = 0; i < section_count; i++ ) {

		uint64_t at = section_offset + static_cast < uint64_t > ( i ) * section_entry;
		elf_section_header& h = shdrs.emplace ( );

		h.name = r.u32 ( at );
		h.type = r.u32 ( at + 4 );
		h.flags = r.wide ? r.u64 ( at + 8 ) : r.u32 ( at + 8 );
		h.address = r.wide ? r.u64 ( at + 16 ) : r.u32 ( at + 12 );
		h.offset = r.wide ? r.u64 ( at + 24 ) : r.u32 ( at + 16 );
		h.size = r.wide ? r.u64 ( at + 32 ) : r.u32 ( at + 20 );
		h.link = r.u32 ( at + ( r.wide ? 40 : 24 ) );
		h.info = r.u32 ( at + ( r.wide ? 44 : 28 ) );
		h.alignment = r.wide ? r.u64 ( at + 48 ) : r.u32 ( at + 32 );
		h.entry_size = r.wide ? r.u64 ( at + 56 ) : r.u32 ( at + 36 );

	}

	uint64_t relocatable_end = 0;

	if ( elf_type == 1 ) {

		uint64_t cursor = relocatable_first;

		for ( elf_section_header& h : shdrs ) {

			if ( !( h.flags & 2 ) || h.type == 0 || !h.size )
				continue;

			cursor = relocatable_place ( cursor, h.alignment );
			h.address = cursor;
			cursor += h.size;

		}

		relocatable_end = ( cursor + 15 ) & ~15ull;

	}

	uint64_t names_offset = names_index < shdrs.count ( ) ? shdrs [ names_index ].offset : 0;
	uint64_t names_size = names_index < shdrs.count ( ) ? shdrs [ names_index ].size : 0;

	auto copy_name = [ & ] ( uint64_t table, uint64_t limit, uint32_t index, wchar_t* out, int32_t room ) {

		int32_t n = 0;

		if ( table && index < limit ) {

			for ( uint64_t at = table + index; at < size && at < table + limit && n < room - 1; at++ ) {

				uint8_t c = data [ at ];

				if ( !c )
					break;

				out [ n++ ] = static_cast < wchar_t > ( c );

			}

		}

		out [ n ] = 0;

		return n;

	};

	bool any_alloc = false;

	for ( int32_t i = 0; i < shdrs.count ( ); i++ ) {

		const elf_section_header& h = shdrs [ static_cast < size_t > ( i ) ];

		if ( !( h.flags & 2 ) || ( !h.address && !elf_zero_based ( elf_machine ) ) || h.type == 0 )
			continue;

		any_alloc = true;

		section& item = sections.emplace ( );

		copy_name ( names_offset, names_size, h.name, item.name, 32 );
		item.address = h.address;
		item.size = h.size;
		item.offset = h.offset;
		item.raw = h.type == 8 ? 0 : base::min ( h.size, h.offset < size ? size - h.offset : 0 );
		item.flags = static_cast < uint32_t > ( h.flags );
		item.read = true;
		item.write = ( h.flags & 1 ) != 0;
		item.execute = ( h.flags & 4 ) != 0;
		item.type = item.execute ? kind::CODE : ( h.type == 8 ? kind::EMPTY : ( item.write ? kind::DATA : kind::CONSTANT ) );

	}

	if ( !any_alloc ) {

		int32_t loads = 0;

		for ( uint16_t i = 0; i < program_count; i++ ) {

			uint64_t at = program_offset + static_cast < uint64_t > ( i ) * program_entry;

			if ( r.u32 ( at ) != 1 )
				continue;

			uint32_t flags = r.u32 ( at + ( r.wide ? 4 : 24 ) );
			section& item = sections.emplace ( );
			base::writer label;

			label.add ( L"LOAD" ).number ( loads++ );

			for ( int32_t k = 0; label.text ( ) [ k ] && k < 31; k++ )
				item.name [ k ] = label.text ( ) [ k ];

			item.offset = r.wide ? r.u64 ( at + 8 ) : r.u32 ( at + 4 );
			item.address = r.wide ? r.u64 ( at + 16 ) : r.u32 ( at + 8 );
			item.raw = r.wide ? r.u64 ( at + 32 ) : r.u32 ( at + 16 );
			item.size = r.wide ? r.u64 ( at + 40 ) : r.u32 ( at + 20 );
			item.read = ( flags & 4 ) != 0;
			item.write = ( flags & 2 ) != 0;
			item.execute = ( flags & 1 ) != 0;
			item.type = item.execute ? kind::CODE : ( item.write ? kind::DATA : kind::CONSTANT );

			if ( item.offset >= size )
				item.raw = 0;
			else
				item.raw = base::min ( item.raw, size - item.offset );

		}

	}

	base::list < base::text > needed;
	uint64_t dynamic_strings = 0;
	uint64_t dynamic_strings_size = 0;
	uint64_t global_table = 0;
	uint64_t local_entries = 0;
	uint64_t first_global = 0;
	uint64_t symbol_total = 0;
	bool mips = elf_machine == 8 || elf_machine == 10;

	auto offset_at = [ & ] ( uint64_t address, uint64_t& result ) {

		return offset_of ( address, result );

	};

	if ( dynamic_size ) {

		uint64_t step = r.wide ? 16 : 8;
		uint64_t strtab = 0;

		for ( uint64_t at = dynamic_offset; at + step <= dynamic_offset + dynamic_size && at + step <= size; at += step ) {

			uint64_t tag = r.word ( at );
			uint64_t value = r.word ( at + ( r.wide ? 8 : 4 ) );

			if ( tag == 0 )
				break;

			if ( tag == 5 )
				strtab = value;
			else if ( tag == 10 )
				dynamic_strings_size = value;
			else if ( mips && tag == 3 )
				global_table = value;
			else if ( mips && tag == 0x7000000Aull )
				local_entries = value;
			else if ( mips && tag == 0x70000013ull )
				first_global = value;
			else if ( mips && tag == 0x70000011ull )
				symbol_total = value;

		}

		if ( strtab && offset_at ( strtab, dynamic_strings ) ) {

			for ( uint64_t at = dynamic_offset; at + step <= dynamic_offset + dynamic_size && at + step <= size; at += step ) {

				uint64_t tag = r.word ( at );
				uint64_t value = r.word ( at + ( r.wide ? 8 : 4 ) );

				if ( tag == 0 )
					break;

				if ( tag != 1 )
					continue;

				wchar_t text [ 128 ];

				copy_name ( dynamic_strings, dynamic_strings_size ? dynamic_strings_size : size - dynamic_strings, static_cast < uint32_t > ( value ), text, 128 );
				needed.push ( base::text ( text ) );

			}

		}

	}

	int32_t versym_section = -1;
	int32_t verneed_section = -1;

	for ( int32_t i = 0; i < shdrs.count ( ); i++ ) {

		if ( shdrs [ static_cast < size_t > ( i ) ].type == 0x6FFFFFFFu )
			versym_section = i;
		else if ( shdrs [ static_cast < size_t > ( i ) ].type == 0x6FFFFFFEu )
			verneed_section = i;

	}

	base::list < uint16_t > version_file;
	base::list < base::text > version_names;

	if ( verneed_section >= 0 ) {

		const elf_section_header& h = shdrs [ static_cast < size_t > ( verneed_section ) ];
		uint64_t strings = h.link < shdrs.count ( ) ? shdrs [ h.link ].offset : 0;
		uint64_t strings_size = h.link < shdrs.count ( ) ? shdrs [ h.link ].size : 0;
		uint64_t at = h.offset;

		for ( uint32_t n = 0; n < 256 && at + 16 <= size && at < h.offset + h.size; n++ ) {

			uint16_t count = r.u16 ( at + 2 );
			uint32_t file_name = r.u32 ( at + 4 );
			uint32_t aux = r.u32 ( at + 8 );
			uint32_t next = r.u32 ( at + 12 );
			wchar_t file_text [ 128 ];

			copy_name ( strings, strings_size, file_name, file_text, 128 );

			int32_t file_index = version_names.count ( );

			version_names.push ( base::text ( file_text ) );

			uint64_t entry_at = at + aux;

			for ( uint16_t k = 0; k < count && entry_at + 16 <= size; k++ ) {

				uint16_t other = r.u16 ( entry_at + 6 );

				while ( version_file.count ( ) <= other )
					version_file.push ( 0xFFFF );

				version_file [ other ] = static_cast < uint16_t > ( file_index );

				uint32_t step = r.u32 ( entry_at + 12 );

				if ( !step )
					break;

				entry_at += step;

			}

			if ( !next )
				break;

			at += next;

		}

	}

	auto read_symbol = [ & ] ( const elf_section_header& table, uint64_t index, elf_symbol& out ) {

		uint64_t step = table.entry_size ? table.entry_size : ( r.wide ? 24 : 16 );
		uint64_t at = table.offset + index * step;

		if ( at + step > size || index * step >= table.size )
			return false;

		out.name = r.u32 ( at );

		if ( r.wide ) {

			out.info = r.u8 ( at + 4 );
			out.index = r.u16 ( at + 6 );
			out.value = r.u64 ( at + 8 );
			out.size = r.u64 ( at + 16 );

		} else {

			out.value = r.u32 ( at + 4 );
			out.size = r.u32 ( at + 8 );
			out.info = r.u8 ( at + 12 );
			out.index = r.u16 ( at + 14 );

		}

		return true;

	};

	base::list < base::text > extern_names;
	base::list < uint64_t > extern_slots;

	if ( elf_type == 1 && !r.big ) {

		uint8_t* bytes = const_cast < uint8_t* > ( data );

		auto extern_slot = [ & ] ( const wchar_t* name ) {

			for ( int32_t i = 0; i < extern_names.count ( ); i++ ) {

				if ( base::same_text ( extern_names [ static_cast < size_t > ( i ) ].get ( ), name ) )
					return extern_slots [ static_cast < size_t > ( i ) ];

			}

			uint64_t slot = relocatable_end + static_cast < uint64_t > ( extern_names.count ( ) ) * 8;

			extern_names.push ( base::text ( name ) );
			extern_slots.push ( slot );

			return slot;

		};

		auto put32 = [ & ] ( uint64_t at, uint64_t value ) {

			if ( at + 4 <= size )
				for ( int32_t i = 0; i < 4; i++ )
					bytes [ at + static_cast < uint64_t > ( i ) ] = static_cast < uint8_t > ( value >> ( i * 8 ) );

		};

		auto put64 = [ & ] ( uint64_t at, uint64_t value ) {

			if ( at + 8 <= size )
				for ( int32_t i = 0; i < 8; i++ )
					bytes [ at + static_cast < uint64_t > ( i ) ] = static_cast < uint8_t > ( value >> ( i * 8 ) );

		};

		base::list < uint64_t > riscv_high_places;
		base::list < uint64_t > riscv_high_values;

		for ( const elf_section_header& relocations : shdrs ) {

			if ( ( relocations.type != 4 && relocations.type != 9 ) || relocations.info >= static_cast < uint32_t > ( shdrs.count ( ) ) || relocations.link >= static_cast < uint32_t > ( shdrs.count ( ) ) )
				continue;

			const elf_section_header& target = shdrs [ relocations.info ];
			const elf_section_header& symbols = shdrs [ relocations.link ];

			if ( !( target.flags & 2 ) || !target.address || target.type == 8 )
				continue;

			uint64_t strings = symbols.link < static_cast < uint32_t > ( shdrs.count ( ) ) ? shdrs [ symbols.link ].offset : 0;
			uint64_t strings_size = symbols.link < static_cast < uint32_t > ( shdrs.count ( ) ) ? shdrs [ symbols.link ].size : 0;
			bool with_addend = relocations.type == 4;
			uint64_t step = relocations.entry_size ? relocations.entry_size : ( r.wide ? ( with_addend ? 24 : 16 ) : ( with_addend ? 12 : 8 ) );

			for ( uint64_t at = relocations.offset; at + step <= relocations.offset + relocations.size && at + step <= size; at += step ) {

				uint64_t where = r.word ( at );
				uint64_t info = r.word ( at + ( r.wide ? 8 : 4 ) );
				uint64_t symbol_index = r.wide ? info >> 32 : info >> 8;
				uint32_t relocation = static_cast < uint32_t > ( r.wide ? info & 0xFFFFFFFFull : info & 0xFF );

				if ( where >= target.size )
					continue;

				uint64_t file_at = target.offset + where;
				uint64_t place = target.address + where;
				int64_t addend = 0;

				if ( with_addend )
					addend = r.wide ? static_cast < int64_t > ( r.u64 ( at + 16 ) ) : static_cast < int32_t > ( r.u32 ( at + 8 ) );
				else if ( file_at + 4 <= size )
					addend = static_cast < int32_t > ( r.u32 ( file_at ) );

				uint64_t value = 0;

				if ( symbol_index ) {

					elf_symbol sym;

					if ( !read_symbol ( symbols, symbol_index, sym ) )
						continue;

					if ( sym.index == 0 ) {

						wchar_t text [ 256 ];

						if ( !copy_name ( strings, strings_size, sym.name, text, 256 ) )
							continue;

						value = extern_slot ( text );

					} else if ( sym.index < shdrs.count ( ) )
						value = shdrs [ sym.index ].address + sym.value;
					else if ( sym.index == 0xFFF1 )
						value = sym.value;

				}

				uint64_t absolute = value + static_cast < uint64_t > ( addend );
				uint64_t relative = absolute - place;

				if ( elf_machine == 62 ) {

					if ( relocation == 1 )
						put64 ( file_at, absolute );
					else if ( relocation == 2 || relocation == 4 || relocation == 9 || relocation == 41 || relocation == 42 )
						put32 ( file_at, relative );
					else if ( relocation == 10 || relocation == 11 )
						put32 ( file_at, absolute );
					else if ( relocation == 24 )
						put64 ( file_at, relative );

				} else if ( elf_machine == 3 ) {

					if ( relocation == 1 )
						put32 ( file_at, absolute );
					else if ( relocation == 2 || relocation == 4 )
						put32 ( file_at, relative );

				} else if ( elf_machine == 40 && file_at + 4 <= size ) {

					uint32_t word = r.u32 ( file_at );
					uint32_t first = word & 0xFFFF;
					uint32_t second = word >> 16;

					if ( relocation == 2 )
						put32 ( file_at, value + static_cast < uint64_t > ( with_addend ? addend : static_cast < int32_t > ( word ) ) );
					else if ( relocation == 3 )
						put32 ( file_at, value + static_cast < uint64_t > ( with_addend ? addend : static_cast < int32_t > ( word ) ) - place );
					else if ( relocation == 28 || relocation == 29 ) {

						int64_t inline_addend = with_addend ? addend : static_cast < int64_t > ( static_cast < int32_t > ( ( word & 0xFFFFFF ) << 8 ) >> 6 );
						uint64_t offset = value + static_cast < uint64_t > ( inline_addend ) - place;

						put32 ( file_at, ( word & 0xFF000000u ) | static_cast < uint32_t > ( ( offset >> 2 ) & 0xFFFFFF ) );

					} else if ( relocation == 10 || relocation == 30 ) {

						uint32_t s = ( first >> 10 ) & 1;
						uint32_t j1 = ( second >> 13 ) & 1;
						uint32_t j2 = ( second >> 11 ) & 1;
						uint32_t i1 = ~( j1 ^ s ) & 1;
						uint32_t i2 = ~( j2 ^ s ) & 1;
						uint32_t raw = ( s << 24 ) | ( i1 << 23 ) | ( i2 << 22 ) | ( ( first & 0x3FF ) << 12 ) | ( ( second & 0x7FF ) << 1 );
						int64_t inline_addend = with_addend ? addend : static_cast < int64_t > ( static_cast < int32_t > ( raw << 7 ) >> 7 );
						uint64_t target = value & ~1ull;
						uint64_t offset = target + static_cast < uint64_t > ( inline_addend ) - place;
						uint32_t bits = static_cast < uint32_t > ( offset ) & 0x1FFFFFE;
						uint32_t ns = ( bits >> 24 ) & 1;
						uint32_t ni1 = ( bits >> 23 ) & 1;
						uint32_t ni2 = ( bits >> 22 ) & 1;
						uint32_t nj1 = ~( ni1 ^ ns ) & 1;
						uint32_t nj2 = ~( ni2 ^ ns ) & 1;
						uint32_t new_first = ( first & 0xF800 ) | ( ns << 10 ) | ( ( bits >> 12 ) & 0x3FF );
						uint32_t new_second = ( second & 0xD000 ) | ( nj1 << 13 ) | ( nj2 << 11 ) | ( ( bits >> 1 ) & 0x7FF );

						put32 ( file_at, new_first | ( new_second << 16 ) );

					} else if ( relocation == 43 || relocation == 44 ) {

						int64_t inline_addend = with_addend ? addend : static_cast < int64_t > ( static_cast < int16_t > ( ( ( word >> 4 ) & 0xF000 ) | ( word & 0xFFF ) ) );
						uint64_t full = value + static_cast < uint64_t > ( inline_addend );
						uint32_t half = static_cast < uint32_t > ( relocation == 44 ? full >> 16 : full ) & 0xFFFF;

						put32 ( file_at, ( word & 0xFFF0F000u ) | ( ( half & 0xF000 ) << 4 ) | ( half & 0xFFF ) );

					} else if ( relocation == 47 || relocation == 48 ) {

						uint32_t current = ( ( first & 0xF ) << 12 ) | ( ( ( first >> 10 ) & 1 ) << 11 ) | ( ( ( second >> 12 ) & 7 ) << 8 ) | ( second & 0xFF );
						int64_t inline_addend = with_addend ? addend : static_cast < int64_t > ( static_cast < int16_t > ( current ) );
						uint64_t full = value + static_cast < uint64_t > ( inline_addend );
						uint32_t half = static_cast < uint32_t > ( relocation == 48 ? full >> 16 : full ) & 0xFFFF;
						uint32_t new_first = ( first & 0xFBF0 ) | ( ( half >> 12 ) & 0xF ) | ( ( ( half >> 11 ) & 1 ) << 10 );
						uint32_t new_second = ( second & 0x8F00 ) | ( ( ( half >> 8 ) & 7 ) << 12 ) | ( half & 0xFF );

						put32 ( file_at, new_first | ( new_second << 16 ) );

					}

				} else if ( elf_machine == 243 && file_at + 2 <= size ) {

					uint32_t word = file_at + 4 <= size ? r.u32 ( file_at ) : r.u16 ( file_at );
					uint64_t offset = relative;

					auto put16 = [ & ] ( uint64_t at, uint32_t value ) {

						if ( at + 2 <= size ) {

							bytes [ at ] = static_cast < uint8_t > ( value );
							bytes [ at + 1 ] = static_cast < uint8_t > ( value >> 8 );

						}

					};

					auto u_type = [ & ] ( uint32_t code, uint64_t value ) {

						return ( code & 0xFFF ) | static_cast < uint32_t > ( ( ( value + 0x800 ) >> 12 ) << 12 );

					};

					auto i_type = [ & ] ( uint32_t code, uint64_t value ) {

						return ( code & 0xFFFFF ) | static_cast < uint32_t > ( ( value & 0xFFF ) << 20 );

					};

					auto s_type = [ & ] ( uint32_t code, uint64_t value ) {

						return ( code & 0x01FFF07F ) | static_cast < uint32_t > ( ( ( value >> 5 ) & 0x7F ) << 25 ) | static_cast < uint32_t > ( ( value & 0x1F ) << 7 );

					};

					if ( relocation == 1 )
						put32 ( file_at, absolute );
					else if ( relocation == 2 )
						put64 ( file_at, absolute );
					else if ( relocation == 16 ) {

						uint32_t b = ( word & 0x01FFF07F ) | static_cast < uint32_t > ( ( ( offset >> 12 ) & 1 ) << 31 ) | static_cast < uint32_t > ( ( ( offset >> 5 ) & 0x3F ) << 25 ) | static_cast < uint32_t > ( ( ( offset >> 1 ) & 0xF ) << 8 ) | static_cast < uint32_t > ( ( ( offset >> 11 ) & 1 ) << 7 );

						put32 ( file_at, b );

					} else if ( relocation == 17 ) {

						uint32_t j = ( word & 0xFFF ) | static_cast < uint32_t > ( ( ( offset >> 20 ) & 1 ) << 31 ) | static_cast < uint32_t > ( ( ( offset >> 1 ) & 0x3FF ) << 21 ) | static_cast < uint32_t > ( ( ( offset >> 11 ) & 1 ) << 20 ) | static_cast < uint32_t > ( ( ( offset >> 12 ) & 0xFF ) << 12 );

						put32 ( file_at, j );

					} else if ( ( relocation == 18 || relocation == 19 ) && file_at + 8 <= size ) {

						put32 ( file_at, u_type ( word, offset ) );
						put32 ( file_at + 4, i_type ( r.u32 ( file_at + 4 ), offset ) );

					} else if ( relocation == 23 || relocation == 20 || relocation == 21 ) {

						put32 ( file_at, u_type ( word, offset ) );
						riscv_high_places.push ( place );
						riscv_high_values.push ( offset );

					} else if ( relocation == 24 || relocation == 25 ) {

						uint64_t low = 0;

						for ( int32_t q = 0; q < riscv_high_places.count ( ); q++ ) {

							if ( riscv_high_places [ static_cast < size_t > ( q ) ] == value )
								low = riscv_high_values [ static_cast < size_t > ( q ) ];

						}

						put32 ( file_at, relocation == 24 ? i_type ( word, low ) : s_type ( word, low ) );

					} else if ( relocation == 26 )
						put32 ( file_at, u_type ( word, absolute ) );
					else if ( relocation == 27 )
						put32 ( file_at, i_type ( word, absolute ) );
					else if ( relocation == 28 )
						put32 ( file_at, s_type ( word, absolute ) );
					else if ( relocation == 44 ) {

						uint32_t c = ( word & 0xE383 ) | static_cast < uint32_t > ( ( ( offset >> 8 ) & 1 ) << 12 ) | static_cast < uint32_t > ( ( ( offset >> 3 ) & 3 ) << 10 ) | static_cast < uint32_t > ( ( ( offset >> 6 ) & 3 ) << 5 ) | static_cast < uint32_t > ( ( ( offset >> 1 ) & 3 ) << 3 ) | static_cast < uint32_t > ( ( ( offset >> 5 ) & 1 ) << 2 );

						put16 ( file_at, c );

					} else if ( relocation == 45 ) {

						uint32_t c = ( word & 0xE003 ) | static_cast < uint32_t > ( ( ( offset >> 11 ) & 1 ) << 12 ) | static_cast < uint32_t > ( ( ( offset >> 4 ) & 1 ) << 11 ) | static_cast < uint32_t > ( ( ( offset >> 8 ) & 3 ) << 9 ) | static_cast < uint32_t > ( ( ( offset >> 10 ) & 1 ) << 8 ) | static_cast < uint32_t > ( ( ( offset >> 6 ) & 1 ) << 7 ) | static_cast < uint32_t > ( ( ( offset >> 7 ) & 1 ) << 6 ) | static_cast < uint32_t > ( ( ( offset >> 1 ) & 7 ) << 3 ) | static_cast < uint32_t > ( ( ( offset >> 5 ) & 1 ) << 2 );

						put16 ( file_at, c );

					}

				} else if ( elf_machine == 247 && file_at + 8 <= size ) {

					int64_t imm = static_cast < int32_t > ( r.u32 ( file_at + 4 ) );
					uint8_t opcode = bytes [ file_at ];

					if ( relocation == 10 && opcode == 0x85 ) {

						uint64_t target = value + static_cast < uint64_t > ( ( imm + 1 ) * 8 );

						put32 ( file_at + 4, static_cast < uint64_t > ( static_cast < int64_t > ( target - place - 8 ) / 8 ) );
						bytes [ file_at + 1 ] = static_cast < uint8_t > ( ( bytes [ file_at + 1 ] & 0x0F ) | 0x10 );

					} else if ( relocation == 1 && opcode == 0x18 && file_at + 16 <= size ) {

						uint64_t full = value + static_cast < uint64_t > ( with_addend ? addend : imm );

						put32 ( file_at + 4, full );
						put32 ( file_at + 12, full >> 32 );

					} else if ( relocation == 2 )
						put64 ( file_at, value + static_cast < uint64_t > ( with_addend ? addend : static_cast < int64_t > ( r.u64 ( file_at ) ) ) );
					else if ( relocation == 3 )
						put32 ( file_at, value + static_cast < uint64_t > ( with_addend ? addend : static_cast < int32_t > ( r.u32 ( file_at ) ) ) );

				} else if ( elf_machine == 247 && relocation == 3 && file_at + 4 <= size )
					put32 ( file_at, value + static_cast < uint64_t > ( with_addend ? addend : static_cast < int32_t > ( r.u32 ( file_at ) ) ) );
				else if ( elf_machine == 183 && file_at + 4 <= size ) {

					uint32_t word = r.u32 ( file_at );
					uint64_t low = absolute & 0xFFF;

					if ( relocation == 257 )
						put64 ( file_at, absolute );
					else if ( relocation == 258 )
						put32 ( file_at, absolute );
					else if ( relocation == 261 )
						put32 ( file_at, relative );
					else if ( relocation == 282 || relocation == 283 )
						put32 ( file_at, ( word & 0xFC000000u ) | static_cast < uint32_t > ( ( relative >> 2 ) & 0x3FFFFFF ) );
					else if ( relocation == 275 ) {

						uint64_t pages = ( ( absolute & ~0xFFFull ) - ( place & ~0xFFFull ) ) >> 12;

						put32 ( file_at, ( word & 0x9F00001Fu ) | static_cast < uint32_t > ( ( pages & 3 ) << 29 ) | static_cast < uint32_t > ( ( ( pages >> 2 ) & 0x7FFFF ) << 5 ) );

					} else if ( relocation == 277 || relocation == 278 || relocation == 284 || relocation == 285 || relocation == 286 || relocation == 299 ) {

						int32_t shift = relocation == 284 ? 1 : ( relocation == 285 ? 2 : ( relocation == 286 ? 3 : ( relocation == 299 ? 4 : 0 ) ) );

						put32 ( file_at, ( word & 0xFFC003FFu ) | static_cast < uint32_t > ( ( ( low >> shift ) & 0xFFF ) << 10 ) );

					}

				}

			}

		}

		if ( !extern_names.empty ( ) ) {

			section& item = sections.emplace ( );
			const wchar_t* label = L"extern";

			for ( int32_t k = 0; label [ k ]; k++ )
				item.name [ k ] = label [ k ];

			item.address = relocatable_end;
			item.size = static_cast < uint64_t > ( extern_names.count ( ) ) * 8;
			item.raw = 0;
			item.read = true;
			item.type = kind::EMPTY;

		}

	}

	base::list < base::list < import > > by_module;
	base::list < base::text > module_names;

	auto module_index = [ & ] ( const wchar_t* text ) {

		for ( int32_t i = 0; i < module_names.count ( ); i++ ) {

			if ( base::same_text ( module_names [ static_cast < size_t > ( i ) ].get ( ), text ) )
				return i;

		}

		module_names.push ( base::text ( text ) );
		by_module.emplace ( );

		return module_names.count ( ) - 1;

	};

	for ( const base::text& item : needed )
		module_index ( item.get ( ) );

	for ( int32_t i = 0; i < extern_names.count ( ); i++ ) {

		int32_t owner = module_index ( L"(external)" );
		import& made = by_module [ static_cast < size_t > ( owner ) ].emplace ( );

		made.name.set ( extern_names [ static_cast < size_t > ( i ) ].get ( ) );
		made.slot = extern_slots [ static_cast < size_t > ( i ) ];

	}

	for ( int32_t i = 0; i < shdrs.count ( ); i++ ) {

		const elf_section_header& relocations = shdrs [ static_cast < size_t > ( i ) ];

		if ( relocations.type != 4 && relocations.type != 9 )
			continue;

		if ( relocations.link >= shdrs.count ( ) || shdrs [ relocations.link ].type != 11 )
			continue;

		const elf_section_header& symbols = shdrs [ relocations.link ];
		uint64_t strings = symbols.link < shdrs.count ( ) ? shdrs [ symbols.link ].offset : 0;
		uint64_t strings_size = symbols.link < shdrs.count ( ) ? shdrs [ symbols.link ].size : 0;
		bool with_addend = relocations.type == 4;
		uint64_t step = relocations.entry_size ? relocations.entry_size : ( r.wide ? ( with_addend ? 24 : 16 ) : ( with_addend ? 12 : 8 ) );

		for ( uint64_t at = relocations.offset; at + step <= relocations.offset + relocations.size && at + step <= size; at += step ) {

			uint64_t where = r.word ( at );
			uint64_t info = r.word ( at + ( r.wide ? 8 : 4 ) );
			uint64_t symbol_index = r.wide ? info >> 32 : info >> 8;
			uint32_t relocation = static_cast < uint32_t > ( r.wide ? info & 0xFFFFFFFFull : info & 0xFF );

			if ( !symbol_index || ( !elf_jump_slot ( elf_machine, relocation ) && !elf_data_slot ( elf_machine, relocation ) ) )
				continue;

			elf_symbol sym;

			if ( !read_symbol ( symbols, symbol_index, sym ) || ( sym.index != 0 && !elf_jump_slot ( elf_machine, relocation ) ) )
				continue;

			wchar_t text [ 256 ];

			if ( !copy_name ( strings, strings_size, sym.name, text, 256 ) )
				continue;

			int32_t owner = sym.index != 0 ? module_index ( L"(this file)" ) : -1;

			if ( owner < 0 && versym_section >= 0 ) {

				const elf_section_header& versions = shdrs [ static_cast < size_t > ( versym_section ) ];
				uint16_t version = static_cast < uint16_t > ( r.u16 ( versions.offset + symbol_index * 2 ) & 0x7FFF );

				if ( version < version_file.count ( ) && version_file [ version ] != 0xFFFF && version_file [ version ] < version_names.count ( ) )
					owner = module_index ( version_names [ version_file [ version ] ].get ( ) );

			}

			if ( owner < 0 )
				owner = module_names.empty ( ) ? module_index ( L"(external)" ) : 0;

			bool seen = false;

			for ( const import& existing : by_module [ static_cast < size_t > ( owner ) ] )
				seen = seen || existing.slot == where;

			if ( seen )
				continue;

			import& made = by_module [ static_cast < size_t > ( owner ) ].emplace ( );

			made.name.set ( text );
			made.slot = where;

		}

	}

	int32_t dynamic_symbols = -1;

	for ( int32_t i = 0; i < shdrs.count ( ) && mips; i++ ) {

		if ( shdrs [ static_cast < size_t > ( i ) ].type == 11 )
			dynamic_symbols = i;

	}

	if ( mips && global_table && dynamic_symbols >= 0 && first_global && symbol_total > first_global ) {

		const elf_section_header& symbols = shdrs [ static_cast < size_t > ( dynamic_symbols ) ];
		uint64_t strings = symbols.link < shdrs.count ( ) ? shdrs [ symbols.link ].offset : 0;
		uint64_t strings_size = symbols.link < shdrs.count ( ) ? shdrs [ symbols.link ].size : 0;
		uint64_t width = r.wide ? 8 : 4;

		for ( uint64_t k = first_global; k < symbol_total && k < first_global + 0x100000; k++ ) {

			elf_symbol sym;
			wchar_t text [ 256 ];

			if ( !read_symbol ( symbols, k, sym ) )
				break;

			if ( sym.index != 0 || !copy_name ( strings, strings_size, sym.name, text, 256 ) )
				continue;

			uint64_t where = global_table + ( local_entries + k - first_global ) * width;
			int32_t owner = -1;

			if ( versym_section >= 0 ) {

				const elf_section_header& versions = shdrs [ static_cast < size_t > ( versym_section ) ];
				uint16_t version = static_cast < uint16_t > ( r.u16 ( versions.offset + k * 2 ) & 0x7FFF );

				if ( version < version_file.count ( ) && version_file [ version ] != 0xFFFF && version_file [ version ] < version_names.count ( ) )
					owner = module_index ( version_names [ version_file [ version ] ].get ( ) );

			}

			if ( owner < 0 )
				owner = module_names.empty ( ) ? module_index ( L"(external)" ) : 0;

			bool seen = false;

			for ( const base::list < import >& group : by_module ) {

				for ( const import& existing : group )
					seen = seen || existing.slot == where;

			}

			if ( seen )
				continue;

			import& made = by_module [ static_cast < size_t > ( owner ) ].emplace ( );

			made.name.set ( text );
			made.slot = where;

		}

	}

	for ( int32_t m = 0; m < module_names.count ( ); m++ ) {

		module& owner = modules.emplace ( );

		owner.name.set ( module_names [ static_cast < size_t > ( m ) ].get ( ) );
		owner.first = imports.count ( );

		for ( import& item : by_module [ static_cast < size_t > ( m ) ] ) {

			item.owner = m;
			imports.push ( base::move ( item ) );

		}

		owner.count = imports.count ( ) - owner.first;

	}

	uint64_t got_plt = 0;

	for ( const section& item : sections ) {

		if ( base::same_text ( item.name, L".got.plt" ) || ( !got_plt && base::same_text ( item.name, L".got" ) ) )
			got_plt = item.address;

	}

	for ( const section& item : sections ) {

		bool lazy = base::same_text ( item.name, L".plt" );
		bool secure = base::same_text ( item.name, L".plt.sec" );
		bool eager = base::same_text ( item.name, L".plt.got" );

		if ( ( !lazy && !secure && !eager ) || !item.raw || ( elf_machine != 3 && elf_machine != 62 ) )
			continue;

		uint64_t step = eager ? 8 : 16;

		for ( uint64_t at = lazy ? step : 0; at + 6 <= item.raw; at += step ) {

			uint64_t p = item.offset + at;

			if ( p + 6 > size )
				break;

			if ( p + 10 <= size && data [ p ] == 0xF3 && data [ p + 1 ] == 0x0F && data [ p + 2 ] == 0x1E && ( data [ p + 3 ] == 0xFA || data [ p + 3 ] == 0xFB ) )
				p += 4;

			if ( data [ p ] == 0xF2 )
				p++;

			if ( p + 6 > size || data [ p ] != 0xFF || ( data [ p + 1 ] != 0x25 && data [ p + 1 ] != 0xA3 ) )
				continue;

			uint32_t displacement = r.u32 ( p + 2 );
			uint64_t next = item.address + ( p - item.offset ) + 6;
			uint64_t slot = data [ p + 1 ] == 0xA3 ? got_plt + static_cast < uint64_t > ( static_cast < int64_t > ( static_cast < int32_t > ( displacement ) ) ) : ( r.wide ? next + static_cast < uint64_t > ( static_cast < int64_t > ( static_cast < int32_t > ( displacement ) ) ) : displacement );

			if ( !r.wide )
				slot &= 0xFFFFFFFFull;

			for ( const import& owned : imports ) {

				if ( owned.slot != slot )
					continue;

				bool duplicate = false;

				for ( const symbol& existing : functions )
					duplicate = duplicate || existing.address == item.address + at;

				if ( !duplicate ) {

					symbol& stub = functions.emplace ( );

					stub.name.set ( owned.name.get ( ) );
					stub.address = item.address + at;
					stub.type = symbol_kind::DEBUG;

				}

				break;

			}

		}

	}

	if ( elf_machine == 20 || elf_machine == 21 )
		power_relocate ( *this, elf_machine == 21 );

	uint64_t descriptors = 0;
	uint64_t descriptors_end = 0;
	uint64_t descriptors_offset = 0;

	for ( const section& item : sections ) {

		if ( elf_machine == 21 && item.raw && base::same_text ( item.name, L".opd" ) ) {

			descriptors = item.address;
			descriptors_end = item.address + item.raw;
			descriptors_offset = item.offset;

		}

	}

	auto descriptor = [ & ] ( uint64_t address, uint64_t& code, uint64_t& toc ) {

		if ( !descriptors || address < descriptors || address + 16 > descriptors_end )
			return false;

		uint64_t at = descriptors_offset + ( address - descriptors );
		uint64_t target = r.u64 ( at );

		if ( !target )
			return false;

		code = target;
		toc = r.u64 ( at + 8 );

		return true;

	};

	uint64_t entry_toc = 0;

	if ( descriptor ( entry, entry, entry_toc ) )
		global_pointer = entry_toc;

	bool named_entry = false;

	for ( int32_t i = 0; i < shdrs.count ( ); i++ ) {

		const elf_section_header& table = shdrs [ static_cast < size_t > ( i ) ];

		if ( table.type != 2 && table.type != 11 )
			continue;

		uint64_t strings = table.link < shdrs.count ( ) ? shdrs [ table.link ].offset : 0;
		uint64_t strings_size = table.link < shdrs.count ( ) ? shdrs [ table.link ].size : 0;
		uint64_t step = table.entry_size ? table.entry_size : ( r.wide ? 24 : 16 );
		uint64_t total = step ? table.size / step : 0;
		bool dynamic = table.type == 11;
		bool pointer_named = mips || elf_machine == 243 || elf_machine == 20 || elf_machine == 21;

		for ( uint64_t k = 1; k < total; k++ ) {

			elf_symbol sym;

			if ( !read_symbol ( table, k, sym ) )
				continue;

			if ( pointer_named && sym.index && sym.value && elf_type != 1 ) {

				wchar_t probe [ 24 ];

				if ( copy_name ( strings, strings_size, sym.name, probe, 24 ) && ( base::same_text ( probe, L"_gp" ) || base::same_text ( probe, L"__global_pointer$" ) || base::same_text ( probe, L".TOC." ) || base::same_text ( probe, L"_SDA_BASE_" ) ) )
					global_pointer = sym.value;
				else if ( elf_machine == 20 && base::same_text ( probe, L"_SDA2_BASE_" ) )
					small_data2 = sym.value;

			}

			if ( !sym.index || sym.index >= 0xFF00 )
				continue;

			if ( elf_type == 1 ) {

				if ( sym.index >= shdrs.count ( ) || !shdrs [ sym.index ].address || !( shdrs [ sym.index ].flags & 2 ) )
					continue;

				sym.value += shdrs [ sym.index ].address;

			} else if ( !sym.value )
				continue;

			uint8_t symbol_type = sym.info & 15;
			uint8_t binding = sym.info >> 4;

			if ( elf_machine == 40 && symbol_type == 0 && !dynamic ) {

				wchar_t mark [ 8 ];

				if ( copy_name ( strings, strings_size, sym.name, mark, 8 ) && mark [ 0 ] == L'$' && ( mark [ 1 ] == L'a' || mark [ 1 ] == L't' || mark [ 1 ] == L'd' ) && ( !mark [ 2 ] || mark [ 2 ] == L'.' ) ) {

					mapping& item = mappings.emplace ( );

					item.address = sym.value;
					item.kind = static_cast < uint8_t > ( mark [ 1 ] );

				}

				continue;

			}

			if ( symbol_type != 0 && symbol_type != 1 && symbol_type != 2 && symbol_type != 10 )
				continue;

			wchar_t text [ 256 ];

			if ( !copy_name ( strings, strings_size, sym.name, text, 256 ) )
				continue;

			if ( symbol_type == 0 ) {

				bool global_code = ( binding == 1 || binding == 2 ) && sym.index < shdrs.count ( ) && ( shdrs [ sym.index ].flags & 4 ) && text [ 0 ] != L'$' && text [ 0 ] != L'.';

				if ( global_code )
					symbol_type = 2;
				else if ( elf_type != 1 || !base::starts_with ( text, base::text_length ( text ), L"__ksymtab_" ) )
					continue;

			}

			uint64_t address = sym.value;
			uint64_t descriptor_toc = 0;

			if ( symbol_type == 2 )
				descriptor ( sym.value, address, descriptor_toc );

			if ( elf_machine == 40 && symbol_type == 2 ) {

				address &= ~1ull;

				mapping& item = mappings.emplace ( );

				item.address = address;
				item.kind = ( sym.value & 1 ) ? 't' : 'a';

			}

			if ( symbol_type == 2 || symbol_type == 10 ) {

				bool duplicate = false;

				for ( const symbol& existing : functions )
					duplicate = duplicate || existing.address == address;

				if ( duplicate )
					continue;

				symbol& item = functions.emplace ( );

				item.name.set ( text );
				item.address = address;
				item.type = address == entry ? symbol_kind::ENTRY : ( dynamic ? symbol_kind::EXPORT : symbol_kind::DEBUG );
				named_entry = named_entry || address == entry;

			} else {

				symbol& item = labels.emplace ( );

				item.name.set ( text );
				item.address = address;
				item.type = symbol_kind::DEBUG;

			}

			if ( dynamic && ( binding == 1 || binding == 2 ) ) {

				exported& item = exports.emplace ( );

				item.name.set ( text );
				item.address = address;

			}

		}

	}

	base::list < import > resolved;

	for ( int32_t i = 0; i < shdrs.count ( ); i++ ) {

		const elf_section_header& relocations = shdrs [ static_cast < size_t > ( i ) ];

		if ( relocations.type != 4 )
			continue;

		uint64_t step = relocations.entry_size ? relocations.entry_size : ( r.wide ? 24 : 12 );

		for ( uint64_t at = relocations.offset; at + step <= relocations.offset + relocations.size && at + step <= size; at += step ) {

			uint64_t info = r.word ( at + ( r.wide ? 8 : 4 ) );
			uint32_t relocation = static_cast < uint32_t > ( r.wide ? info & 0xFFFFFFFFull : info & 0xFF );

			if ( !elf_irelative ( elf_machine, relocation ) )
				continue;

			uint64_t where = r.word ( at );
			uint64_t resolver = r.word ( at + ( r.wide ? 16 : 8 ) );
			const symbol* named = nullptr;

			for ( const symbol& item : functions ) {

				if ( item.address == resolver )
					named = &item;

			}

			if ( !named || !named->name.get ( ) )
				continue;

			bool seen = false;

			for ( const import& existing : imports )
				seen = seen || existing.slot == where;

			if ( seen )
				continue;

			import& made = resolved.emplace ( );

			made.name.set ( named->name.get ( ) );
			made.slot = where;

		}

	}

	if ( !resolved.empty ( ) ) {

		int32_t owner_index = -1;

		for ( int32_t m = 0; m < modules.count ( ); m++ ) {

			if ( base::same_text ( modules [ static_cast < size_t > ( m ) ].name.get ( ), L"(this file)" ) && modules [ static_cast < size_t > ( m ) ].first + modules [ static_cast < size_t > ( m ) ].count == imports.count ( ) )
				owner_index = m;

		}

		if ( owner_index < 0 ) {

			module& owner = modules.emplace ( );

			owner.name.set ( L"(this file)" );
			owner.first = imports.count ( );
			owner.count = 0;
			owner_index = modules.count ( ) - 1;

		}

		for ( import& item : resolved ) {

			item.owner = owner_index;
			imports.push ( base::move ( item ) );
			modules [ static_cast < size_t > ( owner_index ) ].count++;

		}

	}

	if ( elf_machine == 21 && !global_pointer ) {

		for ( const section& item : sections ) {

			if ( base::same_text ( item.name, L".got" ) )
				global_pointer = item.address + 0x8000;

		}

	}

	if ( mips && !global_pointer ) {

		if ( global_table )
			global_pointer = global_table + 0x7FF0;
		else {

			for ( const section& item : sections ) {

				if ( base::same_text ( item.name, L".got" ) )
					global_pointer = item.address + 0x7FF0;

			}

		}

	}

	if ( elf_machine == 20 || elf_machine == 21 )
		power_symbols ( *this, elf_machine );

	bool kernel_candidate = elf_type == 2 && functions.empty ( ) && size > 0x100000;

	if ( !mappings.empty ( ) )
		base::sort ( mappings.data ( ), mappings.count ( ), [ ] ( const mapping& a, const mapping& b ) { return a.address < b.address; } );

	if ( ( entry || ( elf_zero_based ( elf_machine ) && elf_type == 2 ) ) && !named_entry ) {

		symbol& start = functions.emplace ( );

		start.name.set ( elf_type == 3 && !entry ? L"" : L"start" );
		start.address = entry;
		start.type = symbol_kind::ENTRY;

	}

	dll = elf_type == 3 && !entry;

	base::writer summary;

	summary.add ( L"ELF " ).add ( r.wide ? L"64" : L"32" ).add ( L"-bit " ).add ( r.big ? L"big" : L"little" ).add ( L"-endian " ).add ( elf_machine_name ( elf_machine ) ).add ( elf_type == 1 ? L" relocatable object" : ( elf_type == 2 ? L" executable" : ( elf_type == 3 ? ( interpreted ? L" position-independent executable" : L" shared object" ) : ( elf_type == 4 ? L" core file" : L" image" ) ) ) ).add ( L"." );
	note ( summary.text ( ) );

	if ( kernel_candidate )
		kallsyms_apply ( *this, r.big );

	if ( elf_type == 3 && oat_name_methods ( *this ) && !mappings.empty ( ) )
		base::sort ( mappings.data ( ), mappings.count ( ), [ ] ( const mapping& a, const mapping& b ) { return a.address < b.address; } );

	if ( elf_type == 1 )
		module_details ( *this );

	if ( elf_type == 4 )
		elf_core_parse ( *this, r, program_offset, program_entry, program_count, elf_machine );

	if ( arch == machine::UNKNOWN )
		note ( L"Plumb can't disassemble this processor yet, so code shows as data." );

	return true;

}