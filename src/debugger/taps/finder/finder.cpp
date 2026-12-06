#include "debugger/taps/finder/finder.h"
#include "debugger/events/writes/writes.h"
#include "x86/decoder/decoder.h"

int32_t debugger::gpr_number ( uint8_t reg ) {

	if ( reg >= x86::RAX && reg <= x86::R15 )
		return reg - x86::RAX;

	if ( reg >= x86::EAX && reg <= x86::R15D )
		return reg - x86::EAX;

	if ( reg >= x86::AX && reg <= x86::R15W )
		return reg - x86::AX;

	return -1;

}

bool debugger::find_accessor ( const uint8_t* before, int32_t available, uint64_t after, const uint64_t* registers, uint64_t address, int32_t size, bool want_write, tap_finding& out ) {

	bool found = false;
	int32_t found_score = 0;

	for ( int32_t length = 1; length <= 15 && length <= available; length++ ) {

		const uint8_t* code = before + available - length;
		x86::instruction ins;

		if ( !x86::decode ( code, static_cast < size_t > ( length ), after - static_cast < uint64_t > ( length ), true, ins ) || ins.length != length )
			continue;

		bool relevant = false;
		bool wrote = false;
		bool verified = false;
		bool inferred = false;

		for ( int32_t i = 0; i < ins.count && i < 5; i++ ) {

			const x86::operand& item = ins.operands [ i ];

			if ( !item.memory ( ) || item.segment == x86::FS || item.segment == x86::GS || !item.access )
				continue;

			bool writes = ( item.access & x86::WRITE ) != 0;

			if ( want_write && !writes )
				continue;

			uint64_t value = static_cast < uint64_t > ( item.value );

			if ( item.base )
				value += register_value ( registers, item.base, after );

			if ( item.index )
				value += register_value ( registers, item.index, after ) * ( item.scale ? item.scale : 1 );

			int32_t span = item.size ? item.size : 1;
			int32_t base_number = gpr_number ( item.base );
			int32_t index_number = gpr_number ( item.index );
			bool clobbered = false;

			for ( int32_t k = 0; k < ins.count && k < 5; k++ ) {

				const x86::operand& other = ins.operands [ k ];

				if ( other.memory ( ) || !( other.access & x86::WRITE ) || other.reg == 0 )
					continue;

				int32_t number = gpr_number ( other.reg );

				if ( number >= 0 && ( number == base_number || number == index_number ) )
					clobbered = true;

			}

			relevant = true;
			wrote = wrote || writes;

			if ( value < address + static_cast < uint64_t > ( size ) && address < value + static_cast < uint64_t > ( span ) )
				verified = true;
			else if ( clobbered )
				inferred = true;

		}

		if ( !relevant )
			continue;

		int32_t score = verified ? 2 : ( inferred ? 1 : 0 );

		if ( found && ( score < found_score || ( score == found_score && length <= out.length ) ) )
			continue;

		found = true;
		found_score = score;
		out.pc = after - static_cast < uint64_t > ( length );
		out.length = length;
		out.wrote = wrote;
		out.verified = verified;
		out.inferred = inferred && !verified;

		for ( int32_t i = 0; i < length && i < tap_bytes; i++ )
			out.bytes [ i ] = code [ i ];

	}

	return found;

}