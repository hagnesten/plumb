#include "loader/crash/unwind/state/state.h"
#include "base/strings/strings.h"

uint8_t loader::crash_cursor::u8 ( ) {

	uint8_t value = 0;

	if ( buffer ) {

		if ( at >= buffer_size )
			ok = false;
		else
			value = buffer [ at ];

	} else if ( !view || !view->bytes ( at, &value, 1 ) )
		ok = false;

	at++;

	return value;

}

uint16_t loader::crash_cursor::u16 ( ) {

	uint16_t a = u8 ( );
	uint16_t b = u8 ( );

	return big ? static_cast < uint16_t > ( ( a << 8 ) | b ) : static_cast < uint16_t > ( a | ( b << 8 ) );

}

uint32_t loader::crash_cursor::u32 ( ) {

	uint32_t a = u16 ( );
	uint32_t b = u16 ( );

	return big ? ( a << 16 ) | b : a | ( b << 16 );

}

uint64_t loader::crash_cursor::u64 ( ) {

	uint64_t a = u32 ( );
	uint64_t b = u32 ( );

	return big ? ( a << 32 ) | b : a | ( b << 32 );

}

uint64_t loader::crash_cursor::uleb ( ) {

	uint64_t value = 0;
	int32_t shift = 0;

	for ( int32_t i = 0; i < 10 && ok; i++ ) {

		uint8_t byte = u8 ( );

		if ( shift < 64 )
			value |= static_cast < uint64_t > ( byte & 0x7F ) << shift;

		shift += 7;

		if ( !( byte & 0x80 ) )
			break;

	}

	return value;

}

int64_t loader::crash_cursor::sleb ( ) {

	int64_t value = 0;
	int32_t shift = 0;
	uint8_t byte = 0;

	for ( int32_t i = 0; i < 10 && ok; i++ ) {

		byte = u8 ( );

		if ( shift < 64 )
			value |= static_cast < int64_t > ( static_cast < uint64_t > ( byte & 0x7F ) << shift );

		shift += 7;

		if ( !( byte & 0x80 ) )
			break;

	}

	if ( shift < 64 && ( byte & 0x40 ) )
		value |= static_cast < int64_t > ( ~0ull << shift );

	return value;

}

uint64_t loader::crash_cursor::encoded ( uint8_t encoding, bool wide, uint64_t data_base ) {

	if ( encoding == 0xFF )
		return 0;

	uint64_t place = buffer ? buffer_address + at : at;
	uint64_t value = 0;

	switch ( encoding & 0x0F ) {

		case 0x00:
			value = wide ? u64 ( ) : u32 ( );
			break;

		case 0x01:
			value = uleb ( );
			break;

		case 0x02:
			value = u16 ( );
			break;

		case 0x03:
			value = u32 ( );
			break;

		case 0x04:
			value = u64 ( );
			break;

		case 0x09:
			value = static_cast < uint64_t > ( sleb ( ) );
			break;

		case 0x0A:
			value = static_cast < uint64_t > ( static_cast < int64_t > ( static_cast < int16_t > ( u16 ( ) ) ) );
			break;

		case 0x0B:
			value = static_cast < uint64_t > ( static_cast < int64_t > ( static_cast < int32_t > ( u32 ( ) ) ) );
			break;

		case 0x0C:
			value = u64 ( );
			break;

		default:
			ok = false;
			break;

	}

	switch ( encoding & 0x70 ) {

		case 0x10:
			value += place;
			break;

		case 0x30:
			value += data_base;
			break;

		default:
			break;

	}

	if ( !wide )
		value &= 0xFFFFFFFFull;

	if ( ( encoding & 0x80 ) && view ) {

		uint64_t target = 0;

		if ( !view->read_word ( value, wide, target ) )
			ok = false;

		value = target;

	}

	return value;

}

int32_t loader::crash_pc_slot ( machine arch ) {

	switch ( arch ) {

		case machine::X64: return 16;
		case machine::X86: return 8;
		case machine::ARM64: return 32;
		case machine::ARM: return 15;
		default: return -1;

	}

}

int32_t loader::crash_sp_slot ( machine arch ) {

	switch ( arch ) {

		case machine::X64: return 7;
		case machine::X86: return 4;
		case machine::ARM64: return 31;
		case machine::ARM: return 13;
		default: return -1;

	}

}

int32_t loader::crash_fp_slot ( machine arch ) {

	switch ( arch ) {

		case machine::X64: return 6;
		case machine::X86: return 5;
		case machine::ARM64: return 29;
		case machine::ARM: return 11;
		default: return -1;

	}

}

int32_t loader::crash_ra_slot ( machine arch ) {

	switch ( arch ) {

		case machine::X64: return 16;
		case machine::X86: return 8;
		case machine::ARM64: return 30;
		case machine::ARM: return 14;
		default: return -1;

	}

}

bool loader::crash_arch_wide ( machine arch ) {

	return arch == machine::X64 || arch == machine::ARM64;

}

const wchar_t* const loader::crash_x64_slot_names [ 17 ] = { L"rax", L"rdx", L"rcx", L"rbx", L"rsi", L"rdi", L"rbp", L"rsp", L"r8", L"r9", L"r10", L"r11", L"r12", L"r13", L"r14", L"r15", L"rip" };

const wchar_t* const loader::crash_x86_slot_names [ 9 ] = { L"eax", L"ecx", L"edx", L"ebx", L"esp", L"ebp", L"esi", L"edi", L"eip" };

int32_t loader::crash_slot_named ( machine arch, const wchar_t* name ) {

	if ( arch == machine::X64 ) {

		for ( int32_t i = 0; i < 17; i++ ) {

			if ( base::same_text ( crash_x64_slot_names [ i ], name ) )
				return i;

		}

		return -1;

	}

	if ( arch == machine::X86 ) {

		for ( int32_t i = 0; i < 9; i++ ) {

			if ( base::same_text ( crash_x86_slot_names [ i ], name ) )
				return i;

		}

		return -1;

	}

	if ( arch == machine::ARM64 ) {

		if ( base::same_text ( name, L"fp" ) )
			return 29;

		if ( base::same_text ( name, L"lr" ) )
			return 30;

		if ( base::same_text ( name, L"sp" ) )
			return 31;

		if ( base::same_text ( name, L"pc" ) )
			return 32;

		if ( name [ 0 ] == L'x' && name [ 1 ] >= L'0' && name [ 1 ] <= L'9' ) {

			int32_t number = name [ 1 ] - L'0';

			if ( name [ 2 ] >= L'0' && name [ 2 ] <= L'9' )
				number = number * 10 + ( name [ 2 ] - L'0' );

			return number <= 30 ? number : -1;

		}

		return -1;

	}

	if ( arch == machine::ARM ) {

		if ( base::same_text ( name, L"sp" ) )
			return 13;

		if ( base::same_text ( name, L"lr" ) )
			return 14;

		if ( base::same_text ( name, L"pc" ) )
			return 15;

		if ( name [ 0 ] == L'r' && name [ 1 ] >= L'0' && name [ 1 ] <= L'9' ) {

			int32_t number = name [ 1 ] - L'0';

			if ( name [ 2 ] >= L'0' && name [ 2 ] <= L'9' )
				number = number * 10 + ( name [ 2 ] - L'0' );

			return number <= 15 ? number : -1;

		}

	}

	return -1;

}

void loader::crash_regs_from_thread ( const crash_image& image, const crash_thread& thread, machine arch, crash_regs& out ) {

	out = crash_regs ( );

	for ( int32_t i = 0; i < thread.count; i++ ) {

		const crash_register& item = image.registers [ static_cast < size_t > ( thread.first + i ) ];
		int32_t slot = crash_slot_named ( arch, item.name );

		if ( slot >= 0 )
			crash_set ( out, slot, item.value );

	}

	crash_set ( out, crash_pc_slot ( arch ), thread.pc );
	crash_set ( out, crash_sp_slot ( arch ), thread.sp );

}

void loader::crash_set ( crash_regs& regs, int32_t slot, uint64_t value ) {

	if ( slot < 0 || slot >= crash_slots )
		return;

	regs.value [ slot ] = value;
	regs.known [ slot ] = true;

}

bool loader::crash_load ( const crash_view& view, machine arch, uint64_t address, uint64_t& value ) {

	return view.read_word ( address, crash_arch_wide ( arch ), value );

}
