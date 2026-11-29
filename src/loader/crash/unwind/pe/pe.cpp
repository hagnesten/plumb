#include "loader/crash/unwind/pe/pe.h"

const int32_t loader::crash_windows_slots [ 16 ] = { 0, 2, 1, 3, 7, 6, 4, 5, 8, 9, 10, 11, 12, 13, 14, 15 };

bool loader::crash_pe_directory ( const crash_view& view, uint64_t base, int32_t index, uint32_t& rva, uint32_t& size ) {

	if ( view.u16 ( base ) != 0x5A4D )
		return false;

	uint32_t header = view.u32 ( base + 0x3C );

	if ( header < 4 || header > 0x1000 || view.u32 ( base + header ) != 0x00004550u )
		return false;

	uint64_t optional = base + header + 24;
	uint16_t magic = view.u16 ( optional );
	uint64_t directories = optional + ( magic == 0x20B ? 112 : 96 );
	uint32_t count = view.u32 ( optional + ( magic == 0x20B ? 108 : 92 ) );

	if ( ( magic != 0x10B && magic != 0x20B ) || static_cast < uint32_t > ( index ) >= base::min ( count, 16u ) )
		return false;

	rva = view.u32 ( directories + static_cast < uint64_t > ( index ) * 8 );
	size = view.u32 ( directories + static_cast < uint64_t > ( index ) * 8 + 4 );

	return rva && size;

}

bool loader::crash_pe_function ( const crash_view& view, uint64_t base, uint64_t lookup, uint32_t entry_size, uint64_t& entry ) {

	uint32_t rva = 0;
	uint32_t size = 0;

	if ( lookup < base || lookup - base > 0xFFFFFFFFull || !crash_pe_directory ( view, base, 3, rva, size ) )
		return false;

	uint32_t target = static_cast < uint32_t > ( lookup - base );
	int64_t low = 0;
	int64_t high = static_cast < int64_t > ( size / entry_size ) - 1;
	uint64_t table = base + rva;

	while ( low <= high ) {

		int64_t middle = ( low + high ) / 2;
		uint64_t at = table + static_cast < uint64_t > ( middle ) * entry_size;
		uint32_t begin = view.u32 ( at );

		if ( !view.readable ( at, entry_size ) )
			return false;

		uint32_t end = entry_size == 12 ? view.u32 ( at + 4 ) : 0;

		if ( entry_size == 8 ) {

			uint32_t data = view.u32 ( at + 4 );

			end = ( data & 3 ) ? begin + ( ( data >> 2 ) & 0x7FF ) * 4 : begin + ( view.u32 ( base + data ) & 0x3FFFF ) * 4;

		}

		if ( target < begin )
			high = middle - 1;
		else if ( target >= end )
			low = middle + 1;
		else {

			entry = at;

			return true;

		}

	}

	return false;

}

bool loader::crash_x64_epilog ( const crash_view& view, uint64_t pc, uint64_t begin, uint64_t end, crash_regs& regs ) {

	crash_regs work = regs;
	uint64_t at = pc;

	for ( int32_t step = 0; step < 24; step++ ) {

		uint8_t b [ 8 ] = { };

		if ( !view.bytes ( at, b, 1 ) )
			return false;

		view.bytes ( at, b, 8 );

		bool tail = false;

		if ( step > 0 && b [ 0 ] == 0xE9 ) {

			int32_t displacement = static_cast < int32_t > ( b [ 1 ] | ( b [ 2 ] << 8 ) | ( b [ 3 ] << 16 ) | ( static_cast < uint32_t > ( b [ 4 ] ) << 24 ) );
			uint64_t target = at + 5 + static_cast < uint64_t > ( static_cast < int64_t > ( displacement ) );

			if ( target >= begin && target < end )
				return false;

			tail = true;

		}

		if ( b [ 0 ] == 0xC3 || b [ 0 ] == 0xC2 || tail ) {

			uint64_t back = 0;

			if ( !crash_load ( view, machine::X64, work.value [ 7 ], back ) )
				return false;

			work.value [ 7 ] += 8 + ( b [ 0 ] == 0xC2 ? static_cast < uint64_t > ( b [ 1 ] | ( b [ 2 ] << 8 ) ) : 0 );
			crash_set ( work, 16, back );
			regs = work;

			return true;

		}

		if ( b [ 0 ] >= 0x58 && b [ 0 ] <= 0x5F ) {

			uint64_t value = 0;

			if ( !crash_load ( view, machine::X64, work.value [ 7 ], value ) )
				return false;

			crash_set ( work, crash_windows_slots [ b [ 0 ] - 0x58 ], value );
			work.value [ 7 ] += 8;
			at += 1;

			continue;

		}

		if ( b [ 0 ] == 0x41 && b [ 1 ] >= 0x58 && b [ 1 ] <= 0x5F ) {

			uint64_t value = 0;

			if ( !crash_load ( view, machine::X64, work.value [ 7 ], value ) )
				return false;

			crash_set ( work, crash_windows_slots [ 8 + b [ 1 ] - 0x58 ], value );
			work.value [ 7 ] += 8;
			at += 2;

			continue;

		}

		if ( step == 0 && b [ 0 ] == 0x48 && b [ 1 ] == 0x83 && b [ 2 ] == 0xC4 ) {

			work.value [ 7 ] += static_cast < uint64_t > ( static_cast < int64_t > ( static_cast < int8_t > ( b [ 3 ] ) ) );
			at += 4;

			continue;

		}

		if ( step == 0 && b [ 0 ] == 0x48 && b [ 1 ] == 0x81 && b [ 2 ] == 0xC4 ) {

			work.value [ 7 ] += static_cast < uint64_t > ( static_cast < int64_t > ( static_cast < int32_t > ( b [ 3 ] | ( b [ 4 ] << 8 ) | ( b [ 5 ] << 16 ) | ( static_cast < uint32_t > ( b [ 6 ] ) << 24 ) ) ) );
			at += 7;

			continue;

		}

		if ( step == 0 && ( b [ 0 ] == 0x48 || b [ 0 ] == 0x49 ) && b [ 1 ] == 0x8D && ( ( b [ 2 ] >> 3 ) & 7 ) == 4 ) {

			uint8_t mod = b [ 2 ] >> 6;
			int32_t rm = ( b [ 2 ] & 7 ) | ( b [ 0 ] == 0x49 ? 8 : 0 );
			uint64_t length = 3;

			if ( mod == 0 || mod == 3 || ( b [ 2 ] & 7 ) == 4 )
				return false;

			int64_t displacement = mod == 1 ? static_cast < int8_t > ( b [ 3 ] ) : static_cast < int32_t > ( b [ 3 ] | ( b [ 4 ] << 8 ) | ( b [ 5 ] << 16 ) | ( static_cast < uint32_t > ( b [ 6 ] ) << 24 ) );
			int32_t slot = crash_windows_slots [ rm ];

			if ( !work.known [ slot ] )
				return false;

			length += mod == 1 ? 1 : 4;
			work.value [ 7 ] = work.value [ slot ] + static_cast < uint64_t > ( displacement );
			at += length;

			continue;

		}

		return false;

	}

	return false;

}

bool loader::crash_x64_codes ( const crash_view& view, uint64_t base, uint32_t unwind, uint64_t offset, crash_regs& regs, bool& machine_frame, int32_t depth ) {

	if ( depth > 32 )
		return false;

	uint64_t info = base + unwind;
	uint8_t head = view.u8 ( info );
	uint8_t version = head & 7;
	uint8_t flags = head >> 3;
	uint8_t prolog = view.u8 ( info + 1 );
	uint8_t count = view.u8 ( info + 2 );
	uint8_t frame = view.u8 ( info + 3 );
	int32_t frame_reg = frame & 15;
	uint64_t frame_offset = static_cast < uint64_t > ( frame >> 4 ) * 16;

	if ( ( version != 1 && version != 2 ) || !view.readable ( info, 4 + static_cast < uint64_t > ( count ) * 2 ) )
		return false;

	bool in_prolog = offset < prolog;
	uint64_t frame_base = regs.value [ 7 ];

	if ( frame_reg ) {

		bool established = true;

		for ( uint8_t i = 0; i < count && in_prolog; i++ ) {

			uint8_t code_offset = view.u8 ( info + 4 + static_cast < uint64_t > ( i ) * 2 );
			uint8_t op = view.u8 ( info + 5 + static_cast < uint64_t > ( i ) * 2 ) & 15;

			if ( op == 3 && code_offset > offset )
				established = false;

		}

		int32_t slot = crash_windows_slots [ frame_reg ];

		if ( established && regs.known [ slot ] )
			frame_base = regs.value [ slot ] - frame_offset;

	}

	for ( uint8_t i = 0; i < count; ) {

		uint64_t at = info + 4 + static_cast < uint64_t > ( i ) * 2;
		uint8_t code_offset = view.u8 ( at );
		uint8_t op_byte = view.u8 ( at + 1 );
		uint8_t op = op_byte & 15;
		uint8_t op_info = op_byte >> 4;
		uint8_t slots = 1;

		switch ( op ) {

			case 1: slots = op_info ? 3 : 2; break;
			case 4: slots = 2; break;
			case 5: slots = 3; break;
			case 6: slots = version == 2 ? 2 : 1; break;
			case 7: slots = version == 2 ? 3 : 2; break;
			case 8: slots = 2; break;
			case 9: slots = 3; break;
			default: break;

		}

		bool skip = ( in_prolog && code_offset > offset ) || op == 6;

		if ( !skip ) {

			uint64_t& rsp = regs.value [ 7 ];

			switch ( op ) {

				case 0: {

					uint64_t value = 0;

					if ( !crash_load ( view, machine::X64, rsp, value ) )
						return false;

					crash_set ( regs, crash_windows_slots [ op_info ], value );
					rsp += 8;

					break;

				}

				case 1:
					rsp += op_info ? view.u32 ( at + 2 ) : static_cast < uint64_t > ( view.u16 ( at + 2 ) ) * 8;
					break;

				case 2:
					rsp += static_cast < uint64_t > ( op_info ) * 8 + 8;
					break;

				case 3:

					if ( !regs.known [ crash_windows_slots [ frame_reg ] ] )
						return false;

					rsp = regs.value [ crash_windows_slots [ frame_reg ] ] - frame_offset;

					break;

				case 4:
				case 5: {

					uint64_t where = frame_base + ( op == 4 ? static_cast < uint64_t > ( view.u16 ( at + 2 ) ) * 8 : view.u32 ( at + 2 ) );
					uint64_t value = 0;

					if ( !crash_load ( view, machine::X64, where, value ) )
						return false;

					crash_set ( regs, crash_windows_slots [ op_info ], value );

					break;

				}

				case 10: {

					uint64_t top = rsp + ( op_info ? 8 : 0 );
					uint64_t pc = 0;
					uint64_t stack = 0;

					if ( !crash_load ( view, machine::X64, top, pc ) || !crash_load ( view, machine::X64, top + 24, stack ) )
						return false;

					crash_set ( regs, 16, pc );
					rsp = stack;
					machine_frame = true;

					return true;

				}

				default:
					break;

			}

		}

		i = static_cast < uint8_t > ( i + slots );

	}

	if ( flags & 4 ) {

		uint64_t chained = info + 4 + static_cast < uint64_t > ( ( count + 1 ) & ~1 ) * 2;
		uint32_t parent = view.u32 ( chained + 8 );

		return crash_x64_codes ( view, base, parent, ~0ull, regs, machine_frame, depth + 1 );

	}

	return true;

}

int32_t loader::crash_unwind_x64 ( const crash_view& view, uint64_t base, uint64_t lookup, bool first, crash_regs& regs ) {

	uint64_t entry = 0;

	if ( !crash_pe_function ( view, base, lookup, 12, entry ) )
		return 0;

	uint32_t begin = view.u32 ( entry );
	uint32_t end = view.u32 ( entry + 4 );
	uint32_t unwind = view.u32 ( entry + 8 );

	for ( int32_t hop = 0; hop < 8 && ( unwind & 1 ); hop++ ) {

		uint64_t indirect = base + ( unwind & ~1u );

		begin = view.u32 ( indirect );
		end = view.u32 ( indirect + 4 );
		unwind = view.u32 ( indirect + 8 );

	}

	uint64_t pc = regs.value [ 16 ];

	if ( first && crash_x64_epilog ( view, pc, base + begin, base + end, regs ) )
		return 1;

	bool machine_frame = false;
	uint64_t offset = lookup - base - begin;

	if ( !crash_x64_codes ( view, base, unwind, offset, regs, machine_frame, 0 ) )
		return -1;

	if ( !machine_frame ) {

		uint64_t back = 0;

		if ( !crash_load ( view, machine::X64, regs.value [ 7 ], back ) )
			return -1;

		regs.value [ 7 ] += 8;
		crash_set ( regs, 16, back );

	}

	return 1;

}
