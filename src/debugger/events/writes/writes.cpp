#include "debugger/events/writes/writes.h"

base::list < debugger::write_slot > debugger::write_table;

uint64_t debugger::write_pending_address = 0;

int32_t debugger::write_pending_size = 0;

uint64_t debugger::write_pending_pc = 0;

int64_t debugger::write_count = 0;

void debugger::clear_writes ( ) {

	write_table.clear ( );
	write_pending_address = 0;
	write_pending_size = 0;
	write_pending_pc = 0;
	write_count = 0;

}

void debugger::note_write ( uint64_t address, int32_t size, uint64_t pc ) {

	if ( write_table.empty ( ) )
		write_table.resize ( static_cast < size_t > ( 1 ) << write_table_bits );

	uint64_t mask = ( 1ull << write_table_bits ) - 1;

	for ( int32_t i = 0; i < size && i < write_span_limit; i++ ) {

		uint64_t at = address + static_cast < uint64_t > ( i );
		uint64_t slot = ( at * 0x9E3779B97F4A7C15ull ) >> ( 64 - write_table_bits );
		bool placed = false;

		for ( int32_t probe = 0; probe < 8 && !placed; probe++ ) {

			write_slot& item = write_table [ static_cast < size_t > ( ( slot + static_cast < uint64_t > ( probe ) ) & mask ) ];

			if ( !item.pc || item.address == at ) {

				item.address = at;
				item.pc = pc;
				placed = true;

			}

		}

		if ( !placed ) {

			write_slot& item = write_table [ static_cast < size_t > ( slot & mask ) ];

			item.address = at;
			item.pc = pc;

		}

	}

	write_count++;

}

uint64_t debugger::writer_of ( uint64_t address ) {

	if ( write_table.empty ( ) )
		return 0;

	uint64_t mask = ( 1ull << write_table_bits ) - 1;
	uint64_t slot = ( address * 0x9E3779B97F4A7C15ull ) >> ( 64 - write_table_bits );

	for ( int32_t probe = 0; probe < 8; probe++ ) {

		const write_slot& item = write_table [ static_cast < size_t > ( ( slot + static_cast < uint64_t > ( probe ) ) & mask ) ];

		if ( !item.pc )
			return 0;

		if ( item.address == address )
			return item.pc;

	}

	return 0;

}

uint64_t debugger::register_value ( const uint64_t* registers, uint8_t reg, uint64_t next ) {

	if ( reg >= x86::RAX && reg <= x86::R15 )
		return registers [ reg - x86::RAX ];

	if ( reg >= x86::EAX && reg <= x86::R15D )
		return registers [ reg - x86::EAX ] & 0xFFFFFFFFull;

	if ( reg >= x86::AX && reg <= x86::R15W )
		return registers [ reg - x86::AX ] & 0xFFFFull;

	if ( reg == x86::RIP || reg == x86::EIP )
		return next;

	return 0;

}

bool debugger::write_target ( const uint64_t* registers, const x86::instruction& ins, bool wide, uint64_t& address, int32_t& size ) {

	uint64_t next = ins.address + ins.length;
	uint64_t mask = wide ? ~0ull : 0xFFFFFFFFull;

	switch ( ins.name ) {

		case x86::mnemonic::movsb:
		case x86::mnemonic::stosb: size = 1; address = registers [ 7 ] & mask; return true;
		case x86::mnemonic::movsw:
		case x86::mnemonic::stosw: size = 2; address = registers [ 7 ] & mask; return true;
		case x86::mnemonic::movsd_:
		case x86::mnemonic::stosd: size = 4; address = registers [ 7 ] & mask; return true;
		case x86::mnemonic::movsq:
		case x86::mnemonic::stosq: size = 8; address = registers [ 7 ] & mask; return true;
		default: break;

	}

	for ( int32_t i = 0; i < ins.count && i < 5; i++ ) {

		const x86::operand& item = ins.operands [ i ];

		if ( !item.memory ( ) || !( item.access & x86::WRITE ) )
			continue;

		if ( item.segment == x86::FS || item.segment == x86::GS )
			return false;

		uint64_t value = static_cast < uint64_t > ( item.value );

		if ( item.base )
			value += register_value ( registers, item.base, next );

		if ( item.index )
			value += register_value ( registers, item.index, next ) * ( item.scale ? item.scale : 1 );

		address = value & mask;
		size = item.size ? item.size : 1;

		return true;

	}

	return false;

}

void debugger::plan_write ( const uint64_t* registers, const x86::instruction& ins, bool wide ) {

	uint64_t address = 0;
	int32_t size = 0;

	write_pending_size = 0;

	if ( write_target ( registers, ins, wide, address, size ) ) {

		write_pending_address = address;
		write_pending_size = size;
		write_pending_pc = ins.address;

	}

}

void debugger::commit_write ( ) {

	if ( write_pending_size > 0 )
		note_write ( write_pending_address, write_pending_size, write_pending_pc );

	write_pending_size = 0;

}