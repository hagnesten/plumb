#include "debugger/ptrace/frames/frames.h"

#if defined ( __linux__ )

#include "debugger/ptrace/calls/calls.h"
#include "debugger/ptrace/state/state.h"
#include "loader/crash/unwind/cfi/cfi.h"
#include "loader/crash/unwind/walk/walk.h"

namespace {

	bool read_live ( void*, uint64_t address, uint8_t* out, uint64_t count ) {

		return debugger::trace::memory_read ( debugger::trace::bridge.memory, address, out, static_cast < size_t > ( count ) );

	}

}

uint64_t debugger::trace::eh_frame_header ( const loader::crash_view& view, uint64_t base ) {

	if ( view.u32 ( base ) != 0x464C457Fu || view.u8 ( base + 4 ) != 2 )
		return 0;

	uint64_t table = base + view.u64 ( base + 0x20 );
	uint32_t entry_size = view.u16 ( base + 0x36 );
	uint32_t count = view.u16 ( base + 0x38 );
	uint64_t lowest = ~0ull;
	uint64_t frames = 0;

	if ( entry_size < 0x38 || count > 256 )
		return 0;

	for ( uint32_t i = 0; i < count; i++ ) {

		uint64_t at = table + static_cast < uint64_t > ( i ) * entry_size;
		uint32_t kind = view.u32 ( at );
		uint64_t address = view.u64 ( at + 0x10 );

		if ( kind == 1 && address < lowest )
			lowest = address;

		if ( kind == 0x6474E550u )
			frames = address;

	}

	if ( !frames || lowest == ~0ull )
		return 0;

	return base - ( lowest & ~0xFFFull ) + frames;

}

void debugger::trace::user_to_dwarf ( const user_registers& in, loader::crash_regs& out ) {

	const int32_t order [ 17 ] = { 10, 12, 11, 5, 13, 14, 4, 19, 9, 8, 7, 6, 3, 2, 1, 0, 16 };

	out = loader::crash_regs ( );

	for ( int32_t i = 0; i < 17; i++ )
		loader::crash_set ( out, i, in.value [ order [ i ] ] );

}

int32_t debugger::trace::walk_live ( int32_t thread, frame_entry* out, int32_t room ) {

	user_registers raw;

	if ( !inferior.wide || !read_registers ( thread, raw ) )
		return 0;

	loader::crash_view view;

	view.live = read_live;

	base::list < live_module > modules;

	bridge.guard.enter_shared ( );

	for ( const module_info& item : bridge.loaded ) {

		live_module& made = modules.emplace ( );

		made.base = item.base;
		made.end = item.base + item.size;
		made.module.base = item.base;
		made.module.size = item.size;

	}

	bridge.guard.leave_shared ( );

	const loader::machine arch = loader::machine::X64;
	const int32_t pc_slot = 16;
	const int32_t sp_slot = 7;
	loader::crash_regs regs;
	int32_t count = 0;
	bool via_tables = false;

	user_to_dwarf ( raw, regs );

	while ( count < room ) {

		uint64_t pc = regs.value [ pc_slot ];
		uint64_t sp = regs.value [ sp_slot ];
		bool first = count == 0;

		if ( !pc )
			break;

		out [ count ].pc = pc;
		out [ count ].sp = sp;
		out [ count ].from_tables = via_tables;
		count++;
		via_tables = false;

		uint64_t lookup = first ? pc : pc - 1;
		live_module* owner = nullptr;

		for ( live_module& item : modules ) {

			if ( lookup >= item.base && lookup < item.end )
				owner = &item;

		}

		loader::crash_regs next = regs;
		bool moved = false;

		if ( owner ) {

			if ( !owner->probed ) {

				owner->probed = true;
				owner->header = eh_frame_header ( view, owner->base );
				owner->module.eh_frame_header = owner->header;
				owner->module.eh_frame_probed = true;

			}

			if ( loader::crash_unwind_cfi ( view, owner->module, arch, owner->header, lookup, next ) > 0 ) {

				moved = true;
				via_tables = true;

			}

		}

		if ( !moved ) {

			next = regs;

			uint8_t opcode = view.u8 ( pc );
			uint64_t back = 0;

			if ( first && ( opcode == 0xC3 || opcode == 0xC2 ) && loader::crash_load ( view, arch, sp, back ) && loader::crash_return_site ( view, arch, back ) ) {

				loader::crash_set ( next, pc_slot, back );
				loader::crash_set ( next, sp_slot, sp + 8 + ( opcode == 0xC2 ? view.u16 ( pc + 1 ) : 0 ) );
				moved = true;

			} else if ( loader::crash_frame_chain ( view, arch, false, next ) && next.value [ pc_slot ] && loader::crash_return_site ( view, arch, next.value [ pc_slot ] ) )
				moved = true;
			else if ( first && loader::crash_load ( view, arch, sp, back ) && loader::crash_return_site ( view, arch, back ) ) {

				next = regs;
				loader::crash_set ( next, pc_slot, back );
				loader::crash_set ( next, sp_slot, sp + 8 );
				moved = true;

			}

		}

		if ( !moved || ( !first && next.value [ sp_slot ] <= sp && next.value [ pc_slot ] == pc ) || next.value [ sp_slot ] < sp )
			break;

		regs = next;

	}

	return count;

}

bool debugger::trace::function_begin ( uint64_t address, uint64_t& begin ) {

	begin = 0;

	uint64_t base = 0;

	bridge.guard.enter_shared ( );

	for ( const module_info& item : bridge.loaded ) {

		if ( address >= item.base && address - item.base < item.size )
			base = item.base;

	}

	bridge.guard.leave_shared ( );

	if ( !base )
		return false;

	loader::crash_view view;
	loader::crash_cursor cursor;
	loader::cfi_frame frame;
	uint64_t entry = 0;

	view.live = read_live;

	uint64_t header = eh_frame_header ( view, base );

	loader::crash_cfi_cursor ( view, nullptr, 0, 0, cursor );

	if ( !header || !loader::crash_cfi_header_lookup ( view, header, address, true, entry ) || !loader::crash_cfi_fde ( cursor, entry, false, true, 0, frame ) )
		return false;

	if ( address < frame.begin || address - frame.begin >= frame.range )
		return false;

	begin = frame.begin;

	return true;

}

#endif