#include "analysis/real/state/state.h"
#include "loader/dos/segments/segments.h"
#include "loader/dos/mz/mz.h"
#include "loader/dos/com/com.h"
#include "loader/dos/ne/ne.h"
#include "x86/decoder/decoder.h"
#include "base/utility/utility.h"

const analysis::real_pointer_arg analysis::real_pointer_args [ ] = {
	{ 0x21, 0x09, x86::DS, x86::DX, REAL_READ },
	{ 0x21, 0x0A, x86::DS, x86::DX, REAL_WRITE },
	{ 0x21, 0x1A, x86::DS, x86::DX, REAL_WRITE },
	{ 0x21, 0x25, x86::DS, x86::DX, REAL_CODE },
	{ 0x21, 0x39, x86::DS, x86::DX, REAL_READ },
	{ 0x21, 0x3A, x86::DS, x86::DX, REAL_READ },
	{ 0x21, 0x3B, x86::DS, x86::DX, REAL_READ },
	{ 0x21, 0x3C, x86::DS, x86::DX, REAL_READ },
	{ 0x21, 0x3D, x86::DS, x86::DX, REAL_READ },
	{ 0x21, 0x3F, x86::DS, x86::DX, REAL_WRITE },
	{ 0x21, 0x40, x86::DS, x86::DX, REAL_READ },
	{ 0x21, 0x41, x86::DS, x86::DX, REAL_READ },
	{ 0x21, 0x43, x86::DS, x86::DX, REAL_READ },
	{ 0x21, 0x47, x86::DS, x86::SI, REAL_WRITE },
	{ 0x21, 0x4B, x86::DS, x86::DX, REAL_READ },
	{ 0x21, 0x4E, x86::DS, x86::DX, REAL_READ },
	{ 0x21, 0x56, x86::DS, x86::DX, REAL_READ },
	{ 0x21, 0x5A, x86::DS, x86::DX, REAL_WRITE },
	{ 0x21, 0x5B, x86::DS, x86::DX, REAL_READ },
	{ 0x21, 0x6C, x86::DS, x86::SI, REAL_READ },
	{ 0x10, 0x13, x86::ES, x86::BP, REAL_READ },
	{ 0x13, 0x02, x86::ES, x86::BX, REAL_WRITE },
	{ 0x13, 0x03, x86::ES, x86::BX, REAL_READ },
	{ 0x33, 0x0C, x86::ES, x86::DX, REAL_CODE },
};

const int32_t analysis::real_pointer_arg_count = static_cast < int32_t > ( sizeof ( real_pointer_args ) / sizeof ( real_pointer_args [ 0 ] ) );

int32_t analysis::real_slot ( uint8_t reg ) {

	if ( reg >= x86::AX && reg <= x86::DI )
		return reg - x86::AX;

	if ( reg >= x86::EAX && reg <= x86::EDI )
		return reg - x86::EAX;

	if ( reg >= x86::AL && reg <= x86::BL )
		return reg - x86::AL;

	if ( reg >= x86::AH && reg <= x86::BH )
		return reg - x86::AH;

	if ( reg >= x86::ES && reg <= x86::GS )
		return 8 + ( reg - x86::ES );

	return -1;

}

bool analysis::real_high ( uint8_t reg ) {

	return reg >= x86::AH && reg <= x86::BH;

}

bool analysis::real_get ( const real_regs& regs, uint8_t reg, uint32_t& value ) {

	int32_t slot = real_slot ( reg );

	if ( slot < 0 || !( regs.known & ( 1u << slot ) ) || ( reg >= x86::EAX && reg <= x86::EDI ) )
		return false;

	uint16_t whole = regs.value [ slot ];

	if ( real_high ( reg ) )
		value = whole >> 8;
	else if ( reg >= x86::AL && reg <= x86::BL )
		value = whole & 0xFF;
	else
		value = whole;

	return true;

}

void analysis::real_put ( real_regs& regs, uint8_t reg, bool known, uint32_t value ) {

	int32_t slot = real_slot ( reg );

	if ( slot < 0 )
		return;

	uint16_t bit = static_cast < uint16_t > ( 1u << slot );
	bool part = real_high ( reg ) || ( reg >= x86::AL && reg <= x86::BL );

	if ( !known || ( part && !( regs.known & bit ) ) ) {

		real_forget ( regs, slot );

		return;

	}

	if ( real_high ( reg ) )
		regs.value [ slot ] = static_cast < uint16_t > ( ( regs.value [ slot ] & 0x00FF ) | ( ( value & 0xFF ) << 8 ) );
	else if ( part )
		regs.value [ slot ] = static_cast < uint16_t > ( ( regs.value [ slot ] & 0xFF00 ) | ( value & 0xFF ) );
	else
		regs.value [ slot ] = static_cast < uint16_t > ( value );

	regs.known = static_cast < uint16_t > ( regs.known | bit );

}

void analysis::real_forget ( real_regs& regs, int32_t slot ) {

	if ( slot >= 0 && slot < 14 )
		regs.known = static_cast < uint16_t > ( regs.known & ~( 1u << slot ) );

}

bool analysis::real_segment_value ( const real_regs& regs, uint8_t segment, uint16_t& value ) {

	uint32_t got = 0;

	if ( !real_get ( regs, segment, got ) )
		return false;

	value = static_cast < uint16_t > ( got );

	return true;

}

uint8_t analysis::real_segment_of ( const x86::instruction& ins, const x86::operand& item ) {

	if ( item.segment )
		return item.segment;

	if ( ins.segment )
		return ins.segment;

	if ( item.base == x86::BP || item.base == x86::SP || item.base == x86::EBP || item.base == x86::ESP )
		return x86::SS;

	return x86::DS;

}

bool analysis::real_offset ( const real_regs& regs, const x86::operand& item, uint32_t& offset ) {

	if ( item.type != x86::kind::MEM || item.base == x86::RIP || item.base == x86::EIP )
		return false;

	bool wide = ( item.base >= x86::EAX && item.base <= x86::EDI ) || ( item.index >= x86::EAX && item.index <= x86::EDI );
	uint32_t sum = static_cast < uint32_t > ( item.value );

	if ( item.base != x86::NONE ) {

		uint32_t part = 0;

		if ( !real_get ( regs, item.base, part ) )
			return false;

		sum += part;

	}

	if ( item.index != x86::NONE ) {

		uint32_t part = 0;

		if ( !real_get ( regs, item.index, part ) )
			return false;

		sum += part * ( item.scale ? item.scale : 1 );

	}

	if ( wide )
		return false;

	offset = item.base == x86::NONE && item.index == x86::NONE && static_cast < uint64_t > ( item.value ) > 0xFFFF ? sum : sum & 0xFFFF;

	return true;

}

bool analysis::real_address ( const real_regs& regs, const x86::instruction& ins, const x86::operand& item, uint64_t& linear ) {

	uint32_t offset = 0;
	uint16_t segment = 0;

	if ( !real_offset ( regs, item, offset ) || !real_segment_value ( regs, real_segment_of ( ins, item ), segment ) )
		return false;

	linear = static_cast < uint64_t > ( segment ) * 16 + offset;

	return true;

}

bool analysis::real_string_ops ( const x86::instruction& ins, bool& source, bool& target ) {

	source = false;
	target = false;

	if ( ins.count )
		return false;

	switch ( ins.name ) {

		case x86::mnemonic::movsb:
		case x86::mnemonic::movsw:
		case x86::mnemonic::movsd:
		case x86::mnemonic::cmpsb:
		case x86::mnemonic::cmpsw:
		case x86::mnemonic::cmpsd:
			source = true;
			target = true;
			return true;

		case x86::mnemonic::lodsb:
		case x86::mnemonic::lodsw:
		case x86::mnemonic::lodsd:
		case x86::mnemonic::outsb:
		case x86::mnemonic::outsw:
		case x86::mnemonic::outsd:
		case x86::mnemonic::xlatb:
			source = true;
			return true;

		case x86::mnemonic::stosb:
		case x86::mnemonic::stosw:
		case x86::mnemonic::stosd:
		case x86::mnemonic::scasb:
		case x86::mnemonic::scasw:
		case x86::mnemonic::scasd:
		case x86::mnemonic::insb:
		case x86::mnemonic::insw:
		case x86::mnemonic::insd:
			target = true;
			return true;

		default:
			return false;

	}

}

bool analysis::real_string_address ( const real_regs& regs, const x86::instruction& ins, bool target, uint64_t& linear ) {

	uint8_t segment = target ? x86::ES : ( ins.segment ? ins.segment : x86::DS );
	uint8_t reg = target ? x86::DI : ( ins.name == x86::mnemonic::xlatb ? x86::BX : x86::SI );
	uint16_t base_value = 0;
	uint32_t offset = 0;

	if ( ( ins.prefixes & x86::ADDRSIZE ) || !real_segment_value ( regs, segment, base_value ) || !real_get ( regs, reg, offset ) )
		return false;

	if ( ins.name == x86::mnemonic::xlatb ) {

		uint32_t low = 0;

		if ( !real_get ( regs, x86::AL, low ) )
			return false;

		offset = ( offset + low ) & 0xFFFF;

	}

	linear = static_cast < uint64_t > ( base_value ) * 16 + offset;

	return true;

}

void analysis::real_push ( real_regs& regs, bool known, uint16_t value ) {

	if ( regs.depth == 8 ) {

		for ( int32_t i = 1; i < 8; i++ )
			regs.stack [ i - 1 ] = regs.stack [ i ];

		regs.stack_known = static_cast < uint8_t > ( regs.stack_known >> 1 );
		regs.depth = 7;

	}

	regs.stack [ regs.depth ] = value;

	if ( known )
		regs.stack_known = static_cast < uint8_t > ( regs.stack_known | ( 1u << regs.depth ) );
	else
		regs.stack_known = static_cast < uint8_t > ( regs.stack_known & ~( 1u << regs.depth ) );

	regs.depth++;

}

bool analysis::real_pop ( real_regs& regs, uint16_t& value ) {

	if ( !regs.depth )
		return false;

	regs.depth--;
	value = regs.stack [ regs.depth ];

	bool known = ( regs.stack_known >> regs.depth ) & 1;

	regs.stack_known = static_cast < uint8_t > ( regs.stack_known & ~( 1u << regs.depth ) );

	return known;

}

bool analysis::real_arith ( x86::mnemonic name, uint32_t left, uint32_t right, uint32_t mask, uint32_t& result ) {

	switch ( name ) {

		case x86::mnemonic::add:
			result = ( left + right ) & mask;
			return true;

		case x86::mnemonic::sub:
			result = ( left - right ) & mask;
			return true;

		case x86::mnemonic::and_:
			result = left & right & mask;
			return true;

		case x86::mnemonic::or_:
			result = ( left | right ) & mask;
			return true;

		case x86::mnemonic::xor_:
			result = ( left ^ right ) & mask;
			return true;

		case x86::mnemonic::shl:
			result = right < 32 ? ( left << right ) & mask : 0;
			return true;

		case x86::mnemonic::shr:
			result = right < 32 ? ( left & mask ) >> right : 0;
			return true;

		default:
			return false;

	}

}

void analysis::real_clobber_call ( real_regs& regs ) {

	regs.known = static_cast < uint16_t > ( regs.known & ~( 0x00CF | ( 1u << real_slot_es ) ) );

}

void analysis::real_clobber_interrupt ( real_regs& regs, uint8_t vector, int32_t function ) {

	uint16_t lost = 0x000F | ( 1u << real_slot_es );
	bool keeps_es = function >= 0 && ( ( vector == 0x21 && function != 0x2F && function != 0x34 && function != 0x35 && function != 0x52 && function != 0x4B ) || ( vector == 0x10 && ( function >> 8 ) != 0x11 && function != 0x11 && function != 0x1B && function != 0x1C ) || ( vector == 0x13 && function != 0x08 ) || ( vector == 0x16 ) || ( vector == 0x1A ) );

	if ( keeps_es )
		lost = static_cast < uint16_t > ( lost & ~( 1u << real_slot_es ) );

	if ( vector == 0x21 && ( function == 0x1F || function == 0x32 || function == 0x29 ) )
		lost = static_cast < uint16_t > ( lost | 0x00C0 | ( 1u << real_slot_ds ) );

	if ( vector == 0x10 && function == 0x11 )
		lost = static_cast < uint16_t > ( lost | 0x0020 );

	regs.known = static_cast < uint16_t > ( regs.known & ~lost );

}

void analysis::real_step ( real_regs& regs, const x86::instruction& ins ) {

	const x86::operand& a = ins.operands [ 0 ];
	const x86::operand& b = ins.operands [ 1 ];
	uint32_t mask = a.size == 1 ? 0xFFu : 0xFFFFu;

	switch ( ins.name ) {

		case x86::mnemonic::mov:

			if ( ins.count == 2 && a.type == x86::kind::REG ) {

				uint32_t value = 0;
				bool known = false;

				if ( b.type == x86::kind::IMM ) {

					value = static_cast < uint32_t > ( b.value );
					known = true;

				} else if ( b.type == x86::kind::REG )
					known = real_get ( regs, b.reg, value );

				real_put ( regs, a.reg, known, value );

				return;

			}

			return;

		case x86::mnemonic::lea:

			if ( ins.count == 2 && a.type == x86::kind::REG ) {

				uint32_t offset = 0;

				real_put ( regs, a.reg, real_offset ( regs, b, offset ), offset );

			}

			return;

		case x86::mnemonic::add:
		case x86::mnemonic::sub:
		case x86::mnemonic::and_:
		case x86::mnemonic::or_:
		case x86::mnemonic::xor_:
		case x86::mnemonic::shl:
		case x86::mnemonic::shr:

			if ( ins.count == 2 && a.type == x86::kind::REG ) {

				if ( b.type == x86::kind::REG && b.reg == a.reg && ( ins.name == x86::mnemonic::xor_ || ins.name == x86::mnemonic::sub ) ) {

					real_put ( regs, a.reg, true, 0 );

					return;

				}

				uint32_t left = 0;
				uint32_t right = 0;
				uint32_t result = 0;
				bool known = real_get ( regs, a.reg, left );

				if ( b.type == x86::kind::IMM )
					right = static_cast < uint32_t > ( b.value ) & mask;
				else if ( b.type != x86::kind::REG || !real_get ( regs, b.reg, right ) )
					known = false;

				real_put ( regs, a.reg, known && real_arith ( ins.name, left, right, mask, result ), result );

			}

			return;

		case x86::mnemonic::inc:
		case x86::mnemonic::dec:

			if ( ins.count == 1 && a.type == x86::kind::REG ) {

				uint32_t value = 0;
				bool known = real_get ( regs, a.reg, value );

				real_put ( regs, a.reg, known, ( ins.name == x86::mnemonic::inc ? value + 1 : value - 1 ) & mask );

			}

			return;

		case x86::mnemonic::push:

			if ( ins.count == 1 ) {

				uint32_t value = 0;
				bool known = false;

				if ( a.type == x86::kind::IMM ) {

					value = static_cast < uint32_t > ( a.value );
					known = true;

				} else if ( a.type == x86::kind::REG )
					known = real_get ( regs, a.reg, value );

				real_push ( regs, known, static_cast < uint16_t > ( value ) );

			}

			return;

		case x86::mnemonic::pop:

			if ( ins.count == 1 ) {

				uint16_t value = 0;
				bool known = real_pop ( regs, value );

				if ( a.type == x86::kind::REG )
					real_put ( regs, a.reg, known, value );

			}

			return;

		case x86::mnemonic::pushf:
		case x86::mnemonic::pushfd:
			real_push ( regs, false, 0 );
			return;

		case x86::mnemonic::popf:
		case x86::mnemonic::popfd: {

			uint16_t value = 0;

			real_pop ( regs, value );

			return;

		}

		case x86::mnemonic::pusha:
		case x86::mnemonic::pushad:

			for ( int32_t i = 0; i < 8; i++ )
				real_push ( regs, false, 0 );

			return;

		case x86::mnemonic::popa:
		case x86::mnemonic::popad:

			regs.known = static_cast < uint16_t > ( regs.known & ~0x00FF );
			regs.depth = static_cast < uint8_t > ( regs.depth > 8 ? regs.depth - 8 : 0 );
			regs.stack_known = static_cast < uint8_t > ( regs.stack_known & ( ( 1u << regs.depth ) - 1 ) );

			return;

		case x86::mnemonic::xchg:

			if ( ins.count == 2 && a.type == x86::kind::REG && b.type == x86::kind::REG ) {

				uint32_t left = 0;
				uint32_t right = 0;
				bool left_known = real_get ( regs, a.reg, left );
				bool right_known = real_get ( regs, b.reg, right );

				real_put ( regs, a.reg, right_known, right );
				real_put ( regs, b.reg, left_known, left );

			} else {

				for ( int32_t i = 0; i < ins.count; i++ ) {

					if ( ins.operands [ i ].type == x86::kind::REG )
						real_forget ( regs, real_slot ( ins.operands [ i ].reg ) );

				}

			}

			return;

		case x86::mnemonic::les:
		case x86::mnemonic::lds:
		case x86::mnemonic::lss:
		case x86::mnemonic::lfs:
		case x86::mnemonic::lgs: {

			uint8_t segment = ins.name == x86::mnemonic::les ? x86::ES : ( ins.name == x86::mnemonic::lds ? x86::DS : ( ins.name == x86::mnemonic::lss ? x86::SS : ( ins.name == x86::mnemonic::lfs ? x86::FS : x86::GS ) ) );

			if ( a.type == x86::kind::REG )
				real_forget ( regs, real_slot ( a.reg ) );

			real_forget ( regs, real_slot ( segment ) );

			return;

		}

		case x86::mnemonic::cbw: {

			uint32_t low = 0;
			bool known = real_get ( regs, x86::AL, low );

			real_put ( regs, x86::AX, known, ( low & 0x80 ) ? ( low | 0xFF00 ) : low );

			return;

		}

		case x86::mnemonic::cwd: {

			uint32_t value = 0;
			bool known = real_get ( regs, x86::AX, value );

			real_put ( regs, x86::DX, known, ( value & 0x8000 ) ? 0xFFFF : 0 );

			return;

		}

		case x86::mnemonic::call:
		case x86::mnemonic::callf:
			real_clobber_call ( regs );
			return;

		case x86::mnemonic::int_:
			real_clobber_interrupt ( regs, static_cast < uint8_t > ( a.value ), -1 );
			return;

		case x86::mnemonic::enter:
		case x86::mnemonic::leave:
			real_forget ( regs, 5 );
			return;

		default:
			break;

	}

	for ( int32_t i = 0; i < ins.count; i++ ) {

		const x86::operand& item = ins.operands [ i ];

		if ( item.type == x86::kind::REG && ( item.access & x86::WRITE ) )
			real_forget ( regs, real_slot ( item.reg ) );

	}

	uint16_t lost = 0;
	bool source = false;
	bool target = false;

	if ( real_string_ops ( ins, source, target ) ) {

		if ( source )
			lost = static_cast < uint16_t > ( lost | 0x0040 );

		if ( target )
			lost = static_cast < uint16_t > ( lost | 0x0080 );

		if ( ins.prefixes & ( x86::REP | x86::REPNE ) )
			lost = static_cast < uint16_t > ( lost | 0x0002 );

		if ( ins.name == x86::mnemonic::lodsb || ins.name == x86::mnemonic::lodsw || ins.name == x86::mnemonic::lodsd || ins.name == x86::mnemonic::xlatb )
			lost = static_cast < uint16_t > ( lost | 0x0001 );

		if ( ins.name == x86::mnemonic::xlatb )
			lost = static_cast < uint16_t > ( lost & ~0x0040 );

	}

	switch ( ins.name ) {

		case x86::mnemonic::mul:
		case x86::mnemonic::div:
		case x86::mnemonic::idiv:
		case x86::mnemonic::rdtsc:
			lost = static_cast < uint16_t > ( lost | 0x0005 );
			break;

		case x86::mnemonic::imul:

			if ( ins.count == 1 )
				lost = static_cast < uint16_t > ( lost | 0x0005 );

			break;

		case x86::mnemonic::cpuid:
			lost = static_cast < uint16_t > ( lost | 0x000F );
			break;

		case x86::mnemonic::lahf:
		case x86::mnemonic::salc:
		case x86::mnemonic::aaa:
		case x86::mnemonic::aas:
		case x86::mnemonic::aam:
		case x86::mnemonic::aad:
		case x86::mnemonic::daa:
		case x86::mnemonic::das:
		case x86::mnemonic::cwde:
		case x86::mnemonic::cmpxchg:
		case x86::mnemonic::in:
			lost = static_cast < uint16_t > ( lost | 0x0001 );
			break;

		case x86::mnemonic::cdq:
			lost = static_cast < uint16_t > ( lost | 0x0004 );
			break;

		case x86::mnemonic::loop:
		case x86::mnemonic::loope:
		case x86::mnemonic::loopne:
			lost = static_cast < uint16_t > ( lost | 0x0002 );
			break;

		default:
			break;

	}

	regs.known = static_cast < uint16_t > ( regs.known & ~lost );

}

uint64_t analysis::real_code_base ( const loader::binary& file, uint64_t linear ) {

	uint32_t segment = 0;
	uint32_t offset = 0;

	if ( loader::real_split ( file, linear, segment, offset ) )
		return static_cast < uint64_t > ( segment ) * 16;

	return linear & ~0xFFFFull;

}

uint64_t analysis::real_next ( const x86::instruction& ins, uint64_t cs_base ) {

	if ( ins.address < cs_base || ins.address - cs_base > 0xFFFF )
		return ins.next ( );

	return cs_base + ( ( ins.address - cs_base + ins.length ) & 0xFFFF );

}

bool analysis::real_decode ( const loader::binary& file, const uint8_t* bytes, size_t available, uint64_t linear, uint64_t cs_base, x86::instruction& out ) {

	if ( linear < cs_base || linear - cs_base > 0xFFFF )
		return x86::decode ( bytes, available, linear, x86::mode::M16, cs_base, out );

	uint64_t room = 0x10000 - ( linear - cs_base );

	if ( room >= 15 || available < room )
		return x86::decode ( bytes, available, linear, x86::mode::M16, cs_base, out );

	uint8_t buffer [ 16 ];
	size_t count = 0;

	for ( ; count < room; count++ )
		buffer [ count ] = bytes [ count ];

	for ( uint64_t k = 0; count < 15; k++ ) {

		uint32_t value = 0;

		if ( !real_read ( file, cs_base + k, 1, value ) )
			break;

		buffer [ count++ ] = static_cast < uint8_t > ( value );

	}

	return x86::decode ( buffer, count, linear, x86::mode::M16, cs_base, out );

}

bool analysis::real_fetch ( const loader::binary& file, uint64_t linear, x86::instruction& out ) {

	int32_t index = file.section_at ( linear );
	uint64_t offset = 0;

	if ( index < 0 || !file.offset_of ( linear, offset ) )
		return false;

	const loader::section& owner = file.sections [ static_cast < size_t > ( index ) ];

	if ( linear < owner.address || linear - owner.address >= owner.raw )
		return false;

	uint64_t available = base::min < uint64_t > ( owner.address + owner.raw - linear, file.size - offset );

	return real_decode ( file, file.data + offset, static_cast < size_t > ( base::min < uint64_t > ( available, 15 ) ), linear, real_code_base ( file, linear ), out );

}

bool analysis::real_read ( const loader::binary& file, uint64_t linear, int32_t size, uint32_t& value ) {

	uint64_t offset = 0;

	if ( !file.offset_of ( linear, offset ) || offset + static_cast < uint64_t > ( size ) > file.size )
		return false;

	value = size == 4 ? file.read32 ( offset ) : ( size == 2 ? file.read16 ( offset ) : file.byte ( offset ) );

	return true;

}

bool analysis::real_auto_data ( const loader::binary& file, uint16_t& paragraph ) {

	if ( file.type != loader::format::NE )
		return false;

	loader::ne_info info;
	base::list < loader::ne_segment > segments;

	if ( !loader::ne_read ( file, info ) )
		return false;

	loader::ne_read_segments ( file, info, segments );

	if ( !info.auto_data || info.auto_data > segments.count ( ) )
		return false;

	paragraph = static_cast < uint16_t > ( segments [ static_cast < size_t > ( info.auto_data - 1 ) ].paragraph );

	return true;

}

void analysis::real_initial ( const loader::binary& file, uint64_t linear, bool entry, const real_regs* program, real_regs& out ) {

	out = real_regs ( );

	uint32_t segment = 0;
	uint32_t offset = 0;

	if ( loader::real_split ( file, linear, segment, offset ) )
		real_put ( out, x86::CS, true, segment );

	if ( file.type == loader::format::COM ) {

		real_put ( out, x86::CS, true, loader::com_load_segment );
		real_put ( out, x86::DS, true, loader::com_load_segment );
		real_put ( out, x86::ES, true, loader::com_load_segment );
		real_put ( out, x86::SS, true, loader::com_load_segment );

		return;

	}

	if ( file.type == loader::format::NE ) {

		uint16_t data = 0;

		if ( real_auto_data ( file, data ) ) {

			real_put ( out, x86::DS, true, data );

			if ( !file.dll )
				real_put ( out, x86::SS, true, data );

		}

		return;

	}

	if ( file.type == loader::format::MZ && entry ) {

		loader::mz_header header;

		if ( loader::mz_read ( file, header ) ) {

			uint32_t psp = loader::mz_load_segment - 0x10;

			real_put ( out, x86::DS, true, psp );
			real_put ( out, x86::ES, true, psp );
			real_put ( out, x86::SS, true, ( loader::mz_load_segment + header.ss ) & 0xFFFF );

		}

		return;

	}

	if ( !entry && program ) {

		for ( int32_t slot = real_slot_es; slot <= real_slot_ds; slot++ ) {

			if ( slot == real_slot_cs || !( program->known & ( 1u << slot ) ) || ( out.known & ( 1u << slot ) ) )
				continue;

			out.value [ slot ] = program->value [ slot ];
			out.known = static_cast < uint16_t > ( out.known | ( 1u << slot ) );

		}

	}

}

void analysis::real_program ( const loader::binary& file, real_regs& out ) {

	real_regs regs;
	uint64_t at = file.entry;

	real_initial ( file, at, true, nullptr, regs );
	out = regs;
	out.known = static_cast < uint16_t > ( out.known & ( ( 1u << real_slot_ds ) | ( 1u << real_slot_ss ) ) );

	if ( file.type != loader::format::MZ && file.type != loader::format::BOOT )
		return;

	bool moved = false;

	for ( int32_t step = 0; step < 96; step++ ) {

		x86::instruction ins;

		if ( !real_fetch ( file, at, ins ) )
			break;

		bool writes_ds = ( ins.count && ins.operands [ 0 ].type == x86::kind::REG && ins.operands [ 0 ].reg == x86::DS ) || ins.name == x86::mnemonic::lds;

		real_step ( regs, ins );

		if ( writes_ds ) {

			uint16_t value = 0;

			if ( real_segment_value ( regs, x86::DS, value ) ) {

				real_forget ( out, real_slot_ds );
				real_put ( out, x86::DS, true, value );
				moved = true;

			}

		}

		if ( ins.control == x86::flow::JUMP && ins.direct ( ) && ins.operands [ 0 ].type == x86::kind::REL ) {

			at = ins.target ( );

			continue;

		}

		if ( ins.control == x86::flow::RETURN || ins.control == x86::flow::STOP || ins.control == x86::flow::JUMP )
			break;

		if ( ins.control == x86::flow::CALL && moved )
			break;

		at = real_next ( ins, real_code_base ( file, ins.address ) );

	}

	if ( file.type == loader::format::BOOT && !moved )
		real_forget ( out, real_slot_ds );

}

const analysis::real_assume* analysis::real_find ( const base::list < real_assume >& items, uint64_t address ) {

	int32_t low = 0;
	int32_t high = items.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const real_assume& item = items [ static_cast < size_t > ( middle ) ];

		if ( item.address == address )
			return &item;

		if ( item.address < address )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return nullptr;

}
