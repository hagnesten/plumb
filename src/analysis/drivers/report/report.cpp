#include "analysis/drivers/report/report.h"
#include "analysis/drivers/names/names.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"

bool analysis::is_driver ( const loader::binary& file ) {

	if ( ( file.type != loader::format::PE32 && file.type != loader::format::PE64 ) || file.subsystem != 1 )
		return false;

	for ( const loader::module& item : file.modules ) {

		if ( base::compare_folded ( item.name.get ( ), L"ntoskrnl.exe" ) == 0 || base::compare_folded ( item.name.get ( ), L"hal.dll" ) == 0 || base::compare_folded ( item.name.get ( ), L"fltmgr.sys" ) == 0 )
			return true;

	}

	return false;

}

int32_t analysis::register_slot ( uint8_t reg ) {

	if ( reg >= x86::RAX && reg <= x86::R15 )
		return reg - x86::RAX;

	if ( reg >= x86::EAX && reg <= x86::R15D )
		return reg - x86::EAX;

	return -1;

}

bool analysis::function_address ( const database& db, uint64_t value ) {

	return value && db.function_starting ( value ) >= 0;

}

void analysis::set_dispatch ( driver_report& out, int32_t major, uint64_t function ) {

	for ( dispatch_entry& item : out.dispatch ) {

		if ( item.major == major ) {

			item.function = function;

			return;

		}

	}

	dispatch_entry& made = out.dispatch.emplace ( );

	made.major = major;
	made.function = function;

}

void analysis::scan_dispatch ( const database& db, uint64_t function, int32_t depth, driver_report& out, base::list < uint64_t >& seen ) {

	int32_t index = db.function_starting ( function );

	if ( index < 0 || depth > 2 )
		return;

	for ( uint64_t item : seen ) {

		if ( item == function )
			return;

	}

	seen.push ( function );

	const function_info& info = db.functions [ static_cast < size_t > ( index ) ];
	bool wide = db.long_mode;
	int32_t first_major = wide ? 0x70 : 0x38;
	int32_t step = wide ? 8 : 4;
	int32_t unload_offset = wide ? 0x68 : 0x34;
	int32_t start_io_offset = wide ? 0x60 : 0x30;
	register_values regs;
	base::list < uint64_t > callees;

	for ( uint64_t at = info.start; at < info.end; ) {

		x86::instruction ins;

		if ( !db.decode ( at, ins ) || !ins.length ) {

			at++;

			continue;

		}

		at += ins.length;

		const x86::operand& target = ins.operands [ 0 ];
		const x86::operand& source = ins.operands [ 1 ];

		if ( ins.control == x86::flow::CALL || ( ins.control == x86::flow::JUMP && at >= info.end ) ) {

			uint64_t destination = ins.target ( );

			if ( ins.direct ( ) && function_address ( db, destination ) )
				callees.push ( destination );

			if ( ins.control == x86::flow::CALL ) {

				for ( int32_t r = 0; r < 16; r++ ) {

					if ( r == 0 || r == 1 || r == 2 || ( r >= 8 && r <= 11 ) )
						regs.known [ r ] = false;

				}

			}

			continue;

		}

		if ( ins.name == x86::mnemonic::stosq || ins.name == x86::mnemonic::stosd ) {

			if ( ( ins.prefixes & x86::REP ) && regs.known [ 0 ] && function_address ( db, regs.value [ 0 ] ) ) {

				for ( int32_t major = 0; major < irp_major_count; major++ ) {

					bool present = false;

					for ( const dispatch_entry& item : out.dispatch )
						present = present || item.major == major;

					if ( !present )
						set_dispatch ( out, major, regs.value [ 0 ] );

				}

			}

			continue;

		}

		if ( ins.name == x86::mnemonic::lea && target.type == x86::kind::REG ) {

			int32_t slot = register_slot ( target.reg );
			uint64_t address = 0;

			if ( slot >= 0 ) {

				regs.known [ slot ] = ins.memory_target ( address ) && address;
				regs.value [ slot ] = address;

			}

			continue;

		}

		if ( ins.name == x86::mnemonic::mov && target.type == x86::kind::REG && source.type == x86::kind::IMM ) {

			int32_t slot = register_slot ( target.reg );

			if ( slot >= 0 ) {

				regs.known [ slot ] = true;
				regs.value [ slot ] = static_cast < uint64_t > ( source.value ) & ( target.size == 4 ? 0xFFFFFFFFull : ~0ull );

			}

			continue;

		}

		if ( ins.name == x86::mnemonic::mov && target.memory ( ) && target.base && !target.rip_relative ( ) ) {

			uint64_t stored = 0;
			bool have = false;

			if ( source.type == x86::kind::REG ) {

				int32_t slot = register_slot ( source.reg );

				have = slot >= 0 && regs.known [ slot ];
				stored = have ? regs.value [ slot ] : 0;

			} else if ( source.type == x86::kind::IMM ) {

				have = true;
				stored = static_cast < uint64_t > ( source.value ) & ( wide ? ~0ull : 0xFFFFFFFFull );

			}

			if ( !have || !function_address ( db, stored ) )
				continue;

			int32_t displacement = static_cast < int32_t > ( target.value );

			if ( target.index ) {

				for ( int32_t major = 0; major < irp_major_count; major++ ) {

					bool present = false;

					for ( const dispatch_entry& item : out.dispatch )
						present = present || item.major == major;

					if ( !present && displacement == first_major )
						set_dispatch ( out, major, stored );

				}

				continue;

			}

			if ( displacement == unload_offset )
				out.unload = stored;
			else if ( displacement == start_io_offset )
				out.start_io = stored;
			else if ( displacement >= first_major && displacement < first_major + irp_major_count * step && ( displacement - first_major ) % step == 0 )
				set_dispatch ( out, ( displacement - first_major ) / step, stored );

			continue;

		}

		if ( target.type == x86::kind::REG && ( target.access & x86::WRITE ) ) {

			int32_t slot = register_slot ( target.reg );

			if ( slot >= 0 )
				regs.known [ slot ] = false;

		}

	}

	for ( uint64_t callee : callees )
		scan_dispatch ( db, callee, depth + 1, out, seen );

}

void analysis::add_ioctl ( driver_report& out, uint32_t code, uint64_t site, uint64_t handler, uint64_t owner ) {

	for ( const ioctl_entry& item : out.ioctls ) {

		if ( item.code == code )
			return;

	}

	ioctl_entry& made = out.ioctls.emplace ( );

	made.code = code;
	made.site = site;
	made.handler = handler;
	made.owner = owner;

}

uint64_t analysis::equal_target ( const database& db, uint64_t after, uint64_t limit ) {

	x86::instruction next;

	if ( after >= limit || !db.decode ( after, next ) || next.control != x86::flow::BRANCH )
		return 0;

	if ( next.condition == 4 )
		return next.target ( );

	if ( next.condition == 5 )
		return next.next ( );

	return 0;

}

bool analysis::extend_chunk ( const database& db, uint64_t& end ) {

	int32_t next = db.function_starting ( end );

	if ( next < 0 )
		return false;

	uint64_t further = db.functions [ static_cast < size_t > ( next ) ].end;

	if ( further <= end )
		return false;

	end = further;

	return true;

}

void analysis::scan_ioctls ( const database& db, uint64_t function, int32_t depth, driver_report& out, base::list < uint64_t >& seen ) {

	int32_t index = db.function_starting ( function );

	if ( index < 0 || depth > 1 )
		return;

	for ( uint64_t item : seen ) {

		if ( item == function )
			return;

	}

	seen.push ( function );

	const function_info& info = db.functions [ static_cast < size_t > ( index ) ];
	int64_t running [ 16 ] = { };
	bool valid [ 16 ] = { };
	base::list < uint64_t > callees;
	int32_t before = out.ioctls.count ( );
	uint64_t end = info.end;
	bool falls = false;
	int32_t chunks = 0;

	for ( uint64_t at = info.start; at < end || ( falls && chunks < 8 && at == end && extend_chunk ( db, end ) && ++chunks ); ) {

		x86::instruction ins;

		if ( !db.decode ( at, ins ) || !ins.length ) {

			at++;
			falls = false;

			continue;

		}

		uint64_t here = at;

		at += ins.length;
		falls = ins.control != x86::flow::RETURN && ins.control != x86::flow::JUMP && ins.name != x86::mnemonic::int3;

		const x86::operand& target = ins.operands [ 0 ];
		const x86::operand& source = ins.operands [ 1 ];

		if ( ins.control == x86::flow::CALL && ins.direct ( ) && function_address ( db, ins.target ( ) ) ) {

			callees.push ( ins.target ( ) );

			continue;

		}

		if ( target.type != x86::kind::REG )
			continue;

		int32_t slot = register_slot ( target.reg );

		if ( slot < 0 )
			continue;

		if ( ( ins.name == x86::mnemonic::cmp ) && source.type == x86::kind::IMM ) {

			uint64_t code = static_cast < uint64_t > ( source.value ) & 0xFFFFFFFFull;

			uint64_t handler = equal_target ( db, at, end );

			if ( plausible_ioctl ( code ) && handler )
				add_ioctl ( out, static_cast < uint32_t > ( code ), here, handler, info.start );

			continue;

		}

		if ( ( ins.name == x86::mnemonic::sub || ins.name == x86::mnemonic::add ) && source.type == x86::kind::IMM ) {

			int64_t amount = ins.name == x86::mnemonic::sub ? source.value : -source.value;

			running [ slot ] = valid [ slot ] ? running [ slot ] + amount : amount;
			valid [ slot ] = true;

			uint64_t code = static_cast < uint64_t > ( running [ slot ] ) & 0xFFFFFFFFull;
			uint64_t handler = equal_target ( db, at, end );

			if ( plausible_ioctl ( code ) && handler )
				add_ioctl ( out, static_cast < uint32_t > ( code ), here, handler, info.start );

			continue;

		}

		if ( target.access & x86::WRITE )
			valid [ slot ] = false;

	}

	if ( out.ioctls.count ( ) == before ) {

		for ( uint64_t callee : callees )
			scan_ioctls ( db, callee, depth + 1, out, seen );

	}

}

bool analysis::find_driver ( const database& db, driver_report& out ) {

	out = driver_report ( );

	if ( !db.file || !is_driver ( *db.file ) || db.cpu != isa::X86 )
		return false;

	out.driver = true;
	out.entry = db.file->entry;

	int32_t index = db.function_starting ( out.entry );

	if ( index >= 0 ) {

		const function_info& info = db.functions [ static_cast < size_t > ( index ) ];

		for ( uint64_t at = info.start; at < info.end; ) {

			x86::instruction ins;

			if ( !db.decode ( at, ins ) || !ins.length )
				break;

			at += ins.length;

			if ( ins.control == x86::flow::JUMP && ins.direct ( ) && at >= info.end && function_address ( db, ins.target ( ) ) )
				out.driver_entry = ins.target ( );

		}

	}

	base::list < uint64_t > seen;

	scan_dispatch ( db, out.entry, 0, out, seen );

	base::sort ( out.dispatch.data ( ), out.dispatch.count ( ), [ ] ( const dispatch_entry& a, const dispatch_entry& b ) {

		return a.major < b.major;

	} );

	base::list < uint64_t > handlers;

	for ( const dispatch_entry& item : out.dispatch ) {

		if ( item.major == 0x0E || item.major == 0x0F || item.major == 0x0D ) {

			bool shared = false;

			for ( uint64_t done : handlers )
				shared = shared || done == item.function;

			if ( !shared )
				handlers.push ( item.function );

		}

	}

	for ( uint64_t handler : handlers ) {

		base::list < uint64_t > visited;

		scan_ioctls ( db, handler, 0, out, visited );

	}

	base::sort ( out.ioctls.data ( ), out.ioctls.count ( ), [ ] ( const ioctl_entry& a, const ioctl_entry& b ) {

		return a.code < b.code;

	} );

	return true;

}