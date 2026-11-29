#include "loader/crash/unwind/arm64/arm64.h"
#include "loader/crash/unwind/pe/pe.h"

bool loader::crash_arm64_restore ( const crash_view& view, crash_regs& regs, int32_t slot, uint64_t address ) {

	uint64_t value = 0;

	if ( !view.read_word ( address, true, value ) )
		return false;

	crash_set ( regs, slot, value );

	return true;

}

bool loader::crash_arm64_packed ( const crash_view& view, uint32_t data, crash_regs& regs ) {

	uint32_t reg_f = ( data >> 13 ) & 7;
	uint32_t reg_i = ( data >> 16 ) & 15;
	uint32_t home = ( data >> 20 ) & 1;
	uint32_t chain = ( data >> 21 ) & 3;
	uint32_t frame = ( data >> 23 ) & 0x1FF;
	uint64_t int_size = static_cast < uint64_t > ( reg_i ) * 8 + ( chain == 1 ? 8 : 0 );
	uint64_t float_size = reg_f ? static_cast < uint64_t > ( reg_f + 1 ) * 8 : 0;
	uint64_t save_size = ( int_size + float_size + static_cast < uint64_t > ( home ) * 64 + 15 ) & ~15ull;
	uint64_t local_size = static_cast < uint64_t > ( frame ) * 16 > save_size ? static_cast < uint64_t > ( frame ) * 16 - save_size : 0;
	uint64_t& sp = regs.value [ 31 ];

	if ( chain == 3 || chain == 2 ) {

		if ( regs.known [ 29 ] && regs.value [ 29 ] >= sp )
			sp = regs.value [ 29 ];

		if ( !crash_arm64_restore ( view, regs, 29, sp ) || !crash_arm64_restore ( view, regs, 30, sp + 8 ) )
			return false;

	}

	sp += local_size;

	for ( uint32_t i = 0; i < reg_i; i++ ) {

		if ( !crash_arm64_restore ( view, regs, static_cast < int32_t > ( 19 + i ), sp + static_cast < uint64_t > ( i ) * 8 ) )
			return false;

	}

	if ( chain == 1 && !crash_arm64_restore ( view, regs, 30, sp + static_cast < uint64_t > ( reg_i ) * 8 ) )
		return false;

	sp += save_size;

	return true;

}

bool loader::crash_arm64_codes ( const crash_view& view, uint64_t codes, uint64_t length, crash_regs& regs ) {

	uint64_t at = codes;
	uint64_t end = codes + length;
	uint64_t& sp = regs.value [ 31 ];

	while ( at < end ) {

		uint8_t a = view.u8 ( at );
		uint8_t b = view.u8 ( at + 1 );

		if ( a < 0x20 ) {

			sp += static_cast < uint64_t > ( a & 0x1F ) * 16;
			at += 1;

		} else if ( a < 0x40 ) {

			if ( !crash_arm64_restore ( view, regs, 19, sp ) || !crash_arm64_restore ( view, regs, 20, sp + 8 ) )
				return false;

			sp += static_cast < uint64_t > ( a & 0x1F ) * 8;
			at += 1;

		} else if ( a < 0x80 ) {

			uint64_t offset = static_cast < uint64_t > ( a & 0x3F ) * 8;

			if ( !crash_arm64_restore ( view, regs, 29, sp + offset ) || !crash_arm64_restore ( view, regs, 30, sp + offset + 8 ) )
				return false;

			at += 1;

		} else if ( a < 0xC0 ) {

			if ( !crash_arm64_restore ( view, regs, 29, sp ) || !crash_arm64_restore ( view, regs, 30, sp + 8 ) )
				return false;

			sp += static_cast < uint64_t > ( ( a & 0x3F ) + 1 ) * 8;
			at += 1;

		} else if ( a < 0xC8 ) {

			sp += static_cast < uint64_t > ( ( ( a & 7 ) << 8 ) | b ) * 16;
			at += 2;

		} else if ( a < 0xD0 ) {

			int32_t reg = 19 + static_cast < int32_t > ( ( ( a & 3 ) << 2 ) | ( b >> 6 ) );
			uint64_t offset = static_cast < uint64_t > ( b & 0x3F ) * 8;
			bool pre = ( a & 4 ) != 0;

			if ( pre )
				offset = 0;

			if ( !crash_arm64_restore ( view, regs, reg, sp + offset ) || !crash_arm64_restore ( view, regs, reg + 1, sp + offset + 8 ) )
				return false;

			if ( pre )
				sp += static_cast < uint64_t > ( ( b & 0x3F ) + 1 ) * 8;

			at += 2;

		} else if ( a < 0xD4 ) {

			int32_t reg = 19 + static_cast < int32_t > ( ( ( a & 3 ) << 2 ) | ( b >> 6 ) );

			if ( !crash_arm64_restore ( view, regs, reg, sp + static_cast < uint64_t > ( b & 0x3F ) * 8 ) )
				return false;

			at += 2;

		} else if ( a < 0xD6 ) {

			int32_t reg = 19 + static_cast < int32_t > ( ( ( a & 1 ) << 3 ) | ( b >> 5 ) );

			if ( !crash_arm64_restore ( view, regs, reg, sp ) )
				return false;

			sp += static_cast < uint64_t > ( ( b & 0x1F ) + 1 ) * 8;
			at += 2;

		} else if ( a < 0xD8 ) {

			int32_t reg = 19 + 2 * static_cast < int32_t > ( ( ( a & 1 ) << 2 ) | ( b >> 6 ) );
			uint64_t offset = static_cast < uint64_t > ( b & 0x3F ) * 8;

			if ( !crash_arm64_restore ( view, regs, reg, sp + offset ) || !crash_arm64_restore ( view, regs, 30, sp + offset + 8 ) )
				return false;

			at += 2;

		} else if ( a < 0xDA ) {

			at += 2;

		} else if ( a < 0xDC ) {

			sp += static_cast < uint64_t > ( ( b & 0x3F ) + 1 ) * 8;
			at += 2;

		} else if ( a < 0xDE ) {

			at += 2;

		} else if ( a == 0xDE ) {

			sp += static_cast < uint64_t > ( ( b & 0x1F ) + 1 ) * 8;
			at += 2;

		} else if ( a == 0xDF ) {

			at += 2;

		} else if ( a == 0xE0 ) {

			uint64_t size = ( static_cast < uint64_t > ( b ) << 16 ) | ( static_cast < uint64_t > ( view.u8 ( at + 2 ) ) << 8 ) | view.u8 ( at + 3 );

			sp += size * 16;
			at += 4;

		} else if ( a == 0xE1 ) {

			if ( !regs.known [ 29 ] )
				return false;

			sp = regs.value [ 29 ];
			at += 1;

		} else if ( a == 0xE2 ) {

			if ( !regs.known [ 29 ] )
				return false;

			sp = regs.value [ 29 ] - static_cast < uint64_t > ( b ) * 8;
			at += 2;

		} else if ( a == 0xE3 || a == 0xE6 || a == 0xFC ) {

			at += 1;

		} else if ( a == 0xE4 || a == 0xE5 ) {

			return true;

		} else if ( a == 0xE7 ) {

			at += 3;

		} else
			return false;

	}

	return true;

}

int32_t loader::crash_unwind_arm64 ( const crash_view& view, uint64_t base, uint64_t lookup, bool first, crash_regs& regs ) {

	uint64_t entry = 0;

	if ( !crash_pe_function ( view, base, lookup, 8, entry ) ) {

		if ( !first || !regs.known [ 30 ] )
			return 0;

		crash_set ( regs, 32, regs.value [ 30 ] );

		return 2;

	}

	uint32_t data = view.u32 ( entry + 4 );

	if ( data & 3 ) {

		if ( !crash_arm64_packed ( view, data, regs ) )
			return -1;

	} else {

		uint64_t header = base + data;
		uint32_t word = view.u32 ( header );
		uint32_t epilogs = ( word >> 22 ) & 0x1F;
		uint32_t words = ( word >> 27 ) & 0x1F;
		uint64_t at = header + 4;

		if ( !epilogs && !words ) {

			uint32_t extended = view.u32 ( at );

			epilogs = extended & 0xFFFF;
			words = ( extended >> 16 ) & 0xFF;
			at += 4;

		}

		if ( !( ( word >> 21 ) & 1 ) )
			at += static_cast < uint64_t > ( epilogs ) * 4;

		if ( !crash_arm64_codes ( view, at, static_cast < uint64_t > ( words ) * 4, regs ) )
			return -1;

	}

	if ( !regs.known [ 30 ] )
		return -1;

	crash_set ( regs, 32, regs.value [ 30 ] );

	return 1;

}
