#include "analysis/syscalls/words/words.h"

bool analysis::syscall_read ( const loader::binary& file, uint64_t address, uint32_t width, bool big, uint32_t& out ) {

	uint64_t offset = 0;

	out = 0;

	if ( !file.offset_of ( address, offset ) || offset + width > file.size )
		return false;

	for ( uint32_t i = 0; i < width; i++ ) {

		uint32_t byte = file.data [ offset + i ];

		out |= big ? byte << ( ( width - 1 - i ) * 8 ) : byte << ( i * 8 );

	}

	return true;

}

void analysis::syscall_emit ( system os, loader::machine arch, abi_width width, uint64_t address, int64_t number, base::list < syscall_site >& out ) {

	syscall_site site;

	site.address = address;
	site.number = number;
	site.os = os;
	site.name = syscall_name ( os, arch, number, site.mach, width );

	if ( site.name )
		out.push ( site );

}

bool analysis::arm_writes_r7 ( uint32_t word ) {

	uint32_t group = ( word >> 26 ) & 3;
	uint32_t rd = ( word >> 12 ) & 15;

	if ( group == 0 ) {

		uint32_t opcode = ( word >> 21 ) & 15;
		bool data = ( word & 0x0E000000 ) == 0x02000000 || ( word & 0x0E000010 ) == 0 || ( word & 0x0E000090 ) == 0x10;

		return data && rd == 7 && ( opcode < 8 || opcode > 11 );

	}

	if ( group == 1 )
		return ( word & 0x00100000 ) && rd == 7;

	if ( ( word & 0x0E100000 ) == 0x08100000 )
		return ( word & 0x80 ) != 0;

	return false;

}

bool analysis::thumb_writes_r7 ( uint32_t half ) {

	if ( ( half & 0xE000 ) == 0x0000 && ( half & 0x1800 ) != 0x1800 )
		return ( half & 7 ) == 7;

	if ( ( half & 0xF800 ) == 0x1800 )
		return ( half & 7 ) == 7;

	if ( ( half & 0xE000 ) == 0x2000 )
		return ( half & 0x1800 ) != 0x0800 && ( ( half >> 8 ) & 7 ) == 7;

	if ( ( half & 0xFC00 ) == 0x4000 )
		return ( half & 7 ) == 7 && ( ( half >> 6 ) & 15 ) != 8 && ( ( half >> 6 ) & 15 ) != 10 && ( ( half >> 6 ) & 15 ) != 11;

	if ( ( half & 0xFF00 ) == 0x4600 || ( half & 0xFF00 ) == 0x4400 )
		return ( ( ( half >> 4 ) & 8 ) | ( half & 7 ) ) == 7;

	if ( ( half & 0xF800 ) == 0x4800 || ( half & 0xF800 ) == 0x9800 || ( half & 0xF000 ) == 0xA000 )
		return ( ( half >> 8 ) & 7 ) == 7;

	if ( ( half & 0xF000 ) == 0x5000 )
		return ( half & 0x0800 ) && ( half & 7 ) == 7;

	if ( ( half & 0xE000 ) == 0x6000 || ( half & 0xF000 ) == 0x8000 )
		return ( half & 0x0800 ) && ( half & 7 ) == 7;

	if ( ( half & 0xFE00 ) == 0xBC00 )
		return ( half & 0x80 ) != 0;

	if ( ( half & 0xF800 ) == 0xC800 )
		return ( half & 0x80 ) != 0;

	return false;

}

void analysis::scan_arm32_syscalls ( const database& db, system os, uint64_t start, uint64_t end, base::list < syscall_site >& out ) {

	const loader::binary& file = *db.file;
	bool big = db.big;
	syscall_word_state state;

	if ( ( start & 1 ) || file.thumb_at ( start ) ) {

		for ( uint64_t at = start & ~1ull; at + 2 <= end; ) {

			uint32_t half = 0;

			if ( !syscall_read ( file, at, 2, big, half ) )
				return;

			bool wide = ( half & 0xF800 ) >= 0xE800;
			uint32_t second = 0;

			if ( wide && !syscall_read ( file, at + 2, 2, big, second ) )
				return;

			state.age++;

			if ( !wide && ( half & 0xFF00 ) == 0xDF00 ) {

				if ( state.known && state.age <= 8 )
					syscall_emit ( os, loader::machine::ARM, abi_width::narrow, at, state.value, out );

				state = syscall_word_state ( );

			} else if ( !wide && ( half & 0xFF00 ) == 0x2700 ) {

				state.known = true;
				state.value = half & 0xFF;
				state.age = 0;

			} else if ( wide && ( half & 0xFBF0 ) == 0xF240 && ( second & 0x8F00 ) == 0x0700 ) {

				state.known = true;
				state.value = ( ( half & 15 ) << 12 ) | ( ( half >> 10 & 1 ) << 11 ) | ( ( second >> 12 & 7 ) << 8 ) | ( second & 0xFF );
				state.age = 0;

			} else if ( wide ) {

				bool branch = ( half & 0xF800 ) == 0xF000 && ( second & 0x8000 );
				bool writes = ( ( second >> 8 ) & 15 ) == 7 && ( half & 0xFE00 ) != 0xE800 && ( half & 0xFE40 ) != 0xE840 && ( half & 0xFF10 ) != 0xF800 && !branch;

				if ( branch || writes || ( half == 0xE8BD && ( second & 0x80 ) ) )
					state = syscall_word_state ( );

			} else if ( ( half & 0xF000 ) == 0xD000 || ( half & 0xF800 ) == 0xE000 || ( half & 0xFF00 ) == 0x4700 || thumb_writes_r7 ( half ) )
				state = syscall_word_state ( );

			at += wide ? 4 : 2;

		}

		return;

	}

	for ( uint64_t at = start; at + 4 <= end; at += 4 ) {

		uint32_t word = 0;

		if ( !syscall_read ( file, at, 4, big, word ) )
			return;

		state.age++;

		if ( ( word & 0x0F000000 ) == 0x0F000000 && ( word >> 28 ) != 15 ) {

			uint32_t immediate = word & 0x00FFFFFF;

			if ( immediate == 0 && state.known && state.age <= 8 )
				syscall_emit ( os, loader::machine::ARM, abi_width::narrow, at, state.value, out );
			else if ( ( immediate & 0xF00000 ) == 0x900000 )
				syscall_emit ( os, loader::machine::ARM, abi_width::narrow, at, immediate - 0x900000, out );

			state = syscall_word_state ( );

		} else if ( ( word & 0x0FFFF000 ) == 0x03A07000 ) {

			uint32_t rotate = ( ( word >> 8 ) & 15 ) * 2;
			uint32_t value = word & 0xFF;

			state.known = true;
			state.value = rotate ? ( ( value >> rotate ) | ( value << ( 32 - rotate ) ) ) : value;
			state.age = 0;

		} else if ( ( word & 0x0FF0F000 ) == 0x03007000 ) {

			state.known = true;
			state.value = ( ( word >> 4 ) & 0xF000 ) | ( word & 0xFFF );
			state.age = 0;

		} else if ( ( word & 0x0E000000 ) == 0x0A000000 || ( word & 0x0FFFFFD0 ) == 0x012FFF10 || arm_writes_r7 ( word ) )
			state = syscall_word_state ( );

	}

}

bool analysis::riscv_writes_a7 ( uint32_t word, bool compressed ) {

	if ( !compressed ) {

		uint32_t opcode = word & 0x7F;
		bool has_rd = opcode == 0x37 || opcode == 0x17 || opcode == 0x03 || opcode == 0x13 || opcode == 0x1B || opcode == 0x33 || opcode == 0x3B || opcode == 0x2F || opcode == 0x73;

		return has_rd && ( ( word >> 7 ) & 31 ) == 17;

	}

	uint32_t quadrant = word & 3;
	uint32_t funct = ( word >> 13 ) & 7;
	uint32_t rd = ( word >> 7 ) & 31;

	if ( quadrant == 1 )
		return ( funct == 0 || funct == 1 || funct == 2 || funct == 3 ) && rd == 17;

	if ( quadrant == 2 )
		return ( funct == 0 || funct == 2 || funct == 3 || ( funct == 4 && ( ( word >> 2 ) & 31 ) ) ) && rd == 17;

	return false;

}

void analysis::scan_riscv_syscalls ( const database& db, system os, abi_width width, uint64_t start, uint64_t end, base::list < syscall_site >& out ) {

	const loader::binary& file = *db.file;
	syscall_word_state state;

	for ( uint64_t at = start; at + 2 <= end; ) {

		uint32_t word = 0;

		if ( !syscall_read ( file, at, 2, false, word ) )
			return;

		bool compressed = ( word & 3 ) != 3;

		if ( !compressed && !syscall_read ( file, at, 4, false, word ) )
			return;

		state.age++;

		if ( !compressed && word == 0x00000073 ) {

			if ( state.known && state.age <= 12 )
				syscall_emit ( os, loader::machine::RISCV, width, at, state.value, out );

			state = syscall_word_state ( );

		} else if ( !compressed && ( word & 0x000FFFFF ) == 0x00000893 ) {

			state.known = true;
			state.value = static_cast < int32_t > ( word ) >> 20;
			state.age = 0;

		} else if ( compressed && ( word & 0xEF83 ) == 0x4881 ) {

			int64_t value = ( ( word >> 7 ) & 0x20 ) | ( ( word >> 2 ) & 31 );

			state.known = true;
			state.value = value & 0x20 ? value - 64 : value;
			state.age = 0;

		} else {

			uint32_t opcode = word & 0x7F;
			bool control = compressed ? ( ( word & 3 ) == 1 && ( ( word >> 13 ) & 7 ) >= 5 ) || ( ( word & 3 ) == 2 && ( ( word >> 13 ) & 7 ) == 4 && !( ( word >> 2 ) & 31 ) && ( ( word >> 7 ) & 31 ) ) : opcode == 0x63 || opcode == 0x6F || opcode == 0x67;

			if ( control || riscv_writes_a7 ( word, compressed ) )
				state = syscall_word_state ( );

		}

		at += compressed ? 2 : 4;

	}

}

bool analysis::mips_writes_v0 ( uint32_t word ) {

	uint32_t opcode = word >> 26;
	uint32_t rt = ( word >> 16 ) & 31;
	uint32_t rd = ( word >> 11 ) & 31;

	if ( opcode == 0 || opcode == 28 || opcode == 31 )
		return rd == 2;

	if ( ( opcode >= 8 && opcode <= 15 ) || opcode == 24 || opcode == 25 || ( opcode >= 32 && opcode <= 39 ) || opcode == 55 || opcode == 26 || opcode == 27 )
		return rt == 2;

	return false;

}

void analysis::scan_mips_syscalls ( const database& db, system os, abi_width width, uint64_t start, uint64_t end, base::list < syscall_site >& out ) {

	const loader::binary& file = *db.file;
	syscall_word_state state;

	for ( uint64_t at = start; at + 4 <= end; at += 4 ) {

		uint32_t word = 0;

		if ( !syscall_read ( file, at, 4, db.big, word ) )
			return;

		uint32_t opcode = word >> 26;

		state.age++;

		if ( ( word & 0xFC00003F ) == 0x0000000C ) {

			if ( state.known && state.age <= 8 )
				syscall_emit ( os, loader::machine::MIPS, width, at, state.value, out );

			state = syscall_word_state ( );

		} else if ( ( word & 0xFFFF0000 ) == 0x24020000 || ( word & 0xFFFF0000 ) == 0x64020000 ) {

			state.known = true;
			state.value = static_cast < int16_t > ( word & 0xFFFF );
			state.age = 0;

		} else if ( ( word & 0xFFFF0000 ) == 0x34020000 ) {

			state.known = true;
			state.value = word & 0xFFFF;
			state.age = 0;

		} else if ( ( opcode >= 1 && opcode <= 7 ) || ( opcode >= 20 && opcode <= 23 ) || ( opcode == 0 && ( ( word & 0x3F ) == 8 || ( word & 0x3F ) == 9 ) ) || mips_writes_v0 ( word ) )
			state = syscall_word_state ( );

	}

}

void analysis::scan_ppc_syscalls ( const database& db, system os, abi_width width, uint64_t start, uint64_t end, base::list < syscall_site >& out ) {

	const loader::binary& file = *db.file;
	syscall_word_state state;

	for ( uint64_t at = start; at + 4 <= end; at += 4 ) {

		uint32_t word = 0;

		if ( !syscall_read ( file, at, 4, db.big, word ) )
			return;

		uint32_t opcode = word >> 26;
		uint32_t first = ( word >> 21 ) & 31;
		uint32_t second = ( word >> 16 ) & 31;

		state.age++;

		if ( word == 0x44000002 || word == 0x44000001 ) {

			if ( state.known && state.age <= 16 )
				syscall_emit ( os, loader::machine::PPC, width, at, state.value, out );

			if ( word == 0x44000001 )
				state.age = 0;
			else
				state = syscall_word_state ( );

		} else if ( ( word & 0xFFFF0000 ) == 0x38000000 ) {

			state.known = true;
			state.value = static_cast < int16_t > ( word & 0xFFFF );
			state.age = 0;

		} else {

			bool control = ( opcode == 16 || opcode == 18 || opcode == 19 ) && ( word & 1 );
			bool writes = ( opcode >= 24 && opcode <= 29 ) ? second == 0 : ( opcode == 31 ? first == 0 || second == 0 : ( ( opcode >= 7 && opcode <= 15 ) || ( opcode >= 32 && opcode <= 35 ) || opcode == 40 || opcode == 42 || opcode == 58 ) && first == 0 );

			if ( control || writes )
				state = syscall_word_state ( );

		}

	}

}

void analysis::scan_hexagon_syscalls ( const database& db, system os, uint64_t start, uint64_t end, base::list < syscall_site >& out ) {

	const loader::binary& file = *db.file;
	syscall_word_state state;
	uint32_t previous = 0xFFFFFFFF;

	for ( uint64_t at = start; at + 4 <= end; at += 4 ) {

		uint32_t word = 0;

		if ( !syscall_read ( file, at, 4, false, word ) )
			return;

		state.age++;

		bool extended = ( previous >> 28 ) == 0 && ( ( previous >> 14 ) & 3 ) != 0;

		if ( ( word & 0xFFFF20E3 ) == 0x54000000 && ( ( word >> 14 ) & 3 ) != 0 ) {

			if ( state.known && state.age <= 8 )
				syscall_emit ( os, loader::machine::HEXAGON, abi_width::narrow, at, state.value, out );

			state = syscall_word_state ( );

		} else if ( ( word & 0xFF200000 ) == 0x78000000 && ( ( word >> 14 ) & 3 ) != 0 && ( word & 31 ) == 6 ) {

			int64_t value = static_cast < int64_t > ( ( ( ( word >> 22 ) & 3 ) << 14 ) | ( ( ( word >> 16 ) & 31 ) << 9 ) | ( ( word >> 5 ) & 0x1FF ) );

			if ( extended )
				value = static_cast < int32_t > ( ( ( ( ( previous >> 16 ) & 0xFFF ) << 20 ) | ( ( previous & 0x3FFF ) << 6 ) ) | ( value & 0x3F ) );
			else
				value = value & 0x8000 ? value - 0x10000 : value;

			state.known = true;
			state.value = value;
			state.age = 0;

		} else if ( ( word & 31 ) == 6 && ( ( word >> 14 ) & 3 ) != 0 && ( word >> 28 ) != 0 && ( word >> 28 ) != 0xA && ( word >> 28 ) != 5 )
			state = syscall_word_state ( );

		previous = word;

	}

}

void analysis::scan_loongarch_syscalls ( const database& db, system os, uint64_t start, uint64_t end, base::list < syscall_site >& out ) {

	const loader::binary& file = *db.file;
	syscall_word_state state;

	for ( uint64_t at = start; at + 4 <= end; at += 4 ) {

		uint32_t word = 0;

		if ( !syscall_read ( file, at, 4, false, word ) )
			return;

		uint32_t major = word >> 22;
		uint32_t rd = word & 31;
		uint32_t rj = ( word >> 5 ) & 31;

		state.age++;

		if ( ( word & 0xFFFF8000 ) == 0x002B0000 ) {

			if ( state.known && state.age <= 8 )
				syscall_emit ( os, loader::machine::LOONGARCH, abi_width::wide, at, state.value, out );

			state = syscall_word_state ( );

		} else if ( rd == 11 && rj == 0 && major == 0x0E ) {

			state.known = true;
			state.value = ( word >> 10 ) & 0xFFF;
			state.age = 0;

		} else if ( rd == 11 && rj == 0 && ( major == 0x0A || major == 0x0B ) ) {

			int64_t value = ( word >> 10 ) & 0xFFF;

			state.known = true;
			state.value = value & 0x800 ? value - 0x1000 : value;
			state.age = 0;

		} else {

			uint32_t top = word >> 26;
			bool control = top >= 0x10 && top <= 0x1B;
			bool store = ( major >= 0xA4 && major <= 0xA7 ) || ( word >> 24 ) == 0x25 || ( word >> 24 ) == 0x27;

			if ( control || ( rd == 11 && !store ) )
				state = syscall_word_state ( );

		}

	}

}