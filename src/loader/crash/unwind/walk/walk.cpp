#include "loader/crash/unwind/walk/walk.h"
#include "loader/crash/unwind/pe/pe.h"
#include "loader/crash/unwind/arm64/arm64.h"
#include "loader/crash/unwind/cfi/cfi.h"
#include "loader/crash/splice/splice.h"
#include "loader/core/symbols/symbols.h"
#include "base/strings/strings.h"

bool loader::crash_return_site ( const crash_view& view, machine arch, uint64_t address ) {

	if ( arch == machine::X64 || arch == machine::X86 ) {

		uint8_t b [ 8 ] = { };

		if ( address < 8 || !view.bytes ( address - 8, b, 8 ) )
			return false;

		if ( b [ 3 ] == 0xE8 )
			return true;

		for ( int32_t k = 2; k <= 7; k++ ) {

			if ( b [ 8 - k ] == 0xFF && ( ( b [ 9 - k ] >> 3 ) & 7 ) == 2 )
				return true;

		}

		return false;

	}

	if ( arch == machine::ARM64 ) {

		uint32_t word = view.u32 ( address - 4 );

		return ( word & 0xFC000000u ) == 0x94000000u || ( word & 0xFFFFFC1Fu ) == 0xD63F0000u || ( word & 0xFEFFF800u ) == 0xD63F0800u;

	}

	return view.readable ( address, 2 );

}

bool loader::crash_frame_chain ( const crash_view& view, machine arch, bool thumb, crash_regs& regs ) {

	int32_t fp_slot = crash_fp_slot ( arch );
	int32_t sp_slot = crash_sp_slot ( arch );
	int32_t pc_slot = crash_pc_slot ( arch );
	uint64_t width = crash_arch_wide ( arch ) ? 8 : 4;

	if ( arch == machine::ARM && thumb )
		fp_slot = 7;

	if ( fp_slot < 0 || !regs.known [ fp_slot ] )
		return false;

	uint64_t fp = regs.value [ fp_slot ];
	uint64_t sp = regs.value [ sp_slot ];

	if ( fp < sp || fp - sp > 0x1000000 )
		return false;

	uint64_t previous = 0;
	uint64_t back = 0;
	uint64_t below = fp + 2 * width;

	if ( arch == machine::ARM && !thumb ) {

		if ( !crash_load ( view, arch, fp, back ) || !crash_load ( view, arch, fp - 4, previous ) )
			return false;

		below = fp + 4;

	} else if ( !crash_load ( view, arch, fp, previous ) || !crash_load ( view, arch, fp + width, back ) )
		return false;

	if ( arch == machine::ARM )
		back &= ~1ull;

	crash_set ( regs, fp_slot, previous );
	crash_set ( regs, sp_slot, below );
	crash_set ( regs, pc_slot, back );

	if ( arch == machine::ARM64 )
		crash_set ( regs, 30, back );

	return true;

}

uint64_t loader::crash_eh_header ( const binary& file, crash_module& module ) {

	if ( module.eh_frame_probed )
		return module.eh_frame_header;

	module.eh_frame_probed = true;

	crash_view view;
	core_dynamic layout;

	crash_open_view ( file, view );

	if ( core_module_layout ( view, module, file.wide ( ), layout ) && layout.eh_frame_header )
		module.eh_frame_header = layout.eh_frame_header;

	if ( !module.eh_frame_header ) {

		base::writer wanted;

		wanted.add ( module.name.get ( ) ).add ( L" .eh_frame_hdr" );

		for ( const section& item : file.sections ) {

			if ( base::same_text ( item.name, wanted.text ( ) ) )
				module.eh_frame_header = item.address;

		}

	}

	return module.eh_frame_header;

}

int32_t loader::crash_unwind_step ( const binary& file, crash_image& image, const crash_view& view, bool first, crash_regs& regs, frame_source& how ) {

	machine arch = file.arch;
	int32_t pc_slot = crash_pc_slot ( arch );
	uint64_t pc = regs.value [ pc_slot ];
	uint64_t lookup = first ? pc : pc - 1;
	int32_t owner = crash_module_at ( image, lookup );
	bool windows = file.type == format::MINIDUMP;
	crash_regs next = regs;
	int32_t result = 0;

	if ( owner >= 0 ) {

		crash_module& module = image.modules [ static_cast < size_t > ( owner ) ];

		if ( windows && arch == machine::X64 ) {

			result = crash_unwind_x64 ( view, module.base, lookup, first, next );
			how = frame_source::TABLE;

		} else if ( windows && arch == machine::ARM64 ) {

			result = crash_unwind_arm64 ( view, module.base, lookup, first, next );
			how = result == 2 ? frame_source::LEAF : frame_source::TABLE;

		} else if ( !windows ) {

			result = crash_unwind_cfi ( view, module, arch, crash_eh_header ( file, module ), lookup, next );
			how = frame_source::CFI;

		}

	}

	if ( result > 0 ) {

		regs = next;

		return 1;

	}

	int32_t sp_slot = crash_sp_slot ( arch );
	bool thumb = arch == machine::ARM && file.thumb_at ( pc );
	uint8_t opcode = view.u8 ( pc );
	bool at_return = ( arch == machine::X86 || arch == machine::X64 ) && view.readable ( pc, 1 ) && ( opcode == 0xC3 || opcode == 0xC2 );

	next = regs;

	if ( first && at_return ) {

		uint64_t back = 0;

		if ( crash_load ( view, arch, regs.value [ sp_slot ], back ) && crash_return_site ( view, arch, back ) ) {

			uint64_t pop = arch == machine::X64 ? 8 : 4;

			if ( opcode == 0xC2 )
				pop += view.u16 ( pc + 1 );

			crash_set ( next, pc_slot, back );
			crash_set ( next, sp_slot, regs.value [ sp_slot ] + pop );
			regs = next;
			how = frame_source::LEAF;

			return 1;

		}

	}

	if ( crash_frame_chain ( view, arch, thumb, next ) && next.value [ pc_slot ] && ( arch == machine::ARM || crash_return_site ( view, arch, next.value [ pc_slot ] ) ) ) {

		regs = next;
		how = frame_source::CHAIN;

		return 1;

	}

	if ( !first )
		return 0;

	next = regs;

	if ( arch == machine::X64 || arch == machine::X86 ) {

		uint64_t back = 0;

		if ( !crash_load ( view, arch, regs.value [ sp_slot ], back ) || !crash_return_site ( view, arch, back ) )
			return 0;

		crash_set ( next, pc_slot, back );
		crash_set ( next, sp_slot, regs.value [ sp_slot ] + ( arch == machine::X64 ? 8 : 4 ) );

	} else {

		int32_t link = crash_ra_slot ( arch );

		if ( !regs.known [ link ] || !regs.value [ link ] )
			return 0;

		crash_set ( next, pc_slot, arch == machine::ARM ? regs.value [ link ] & ~1ull : regs.value [ link ] );

	}

	regs = next;
	how = frame_source::LEAF;

	return 1;

}

void loader::crash_scan_stack ( const binary& file, crash_image& image, const crash_view& view, crash_thread& thread ) {

	machine arch = file.arch;
	uint64_t width = crash_arch_wide ( arch ) ? 8 : 4;
	uint64_t sp = thread.sp;
	uint64_t top = sp + 0x10000;
	int32_t owner = file.section_at ( sp );

	if ( owner > 0 )
		top = base::min ( top, file.sections [ static_cast < size_t > ( owner ) ].address + file.sections [ static_cast < size_t > ( owner ) ].raw );

	if ( thread.stack_size && thread.stack <= sp )
		top = base::min ( top, thread.stack + thread.stack_size );

	for ( uint64_t at = sp; at + width <= top && thread.frame_count < crash_scan_limit; at += width ) {

		uint64_t value = 0;

		if ( !crash_load ( view, arch, at, value ) || !crash_code_at ( file, value ) || !crash_return_site ( view, arch, value ) )
			continue;

		crash_frame& made = image.frames.emplace ( );

		made.pc = value;
		made.sp = at + width;
		made.how = frame_source::SCAN;
		thread.frame_count++;

	}

}

void loader::crash_walk_thread ( const binary& file, crash_image& image, int32_t index ) {

	crash_thread& thread = image.threads [ static_cast < size_t > ( index ) ];

	thread.first_frame = image.frames.count ( );
	thread.frame_count = 0;

	machine arch = file.arch;
	int32_t pc_slot = crash_pc_slot ( arch );
	int32_t sp_slot = crash_sp_slot ( arch );
	int32_t fp_slot = crash_fp_slot ( arch );

	if ( !thread.context || pc_slot < 0 )
		return;

	crash_view view;
	crash_regs regs;

	crash_open_view ( file, view );
	crash_regs_from_thread ( image, thread, arch, regs );

	crash_frame& top = image.frames.emplace ( );

	top.pc = thread.pc;
	top.sp = thread.sp;
	top.frame = regs.value [ fp_slot ];
	top.how = frame_source::CONTEXT;
	thread.frame_count = 1;

	bool structured = false;

	for ( int32_t n = 1; n < crash_frame_limit; n++ ) {

		uint64_t old_pc = regs.value [ pc_slot ];
		uint64_t old_sp = regs.value [ sp_slot ];
		frame_source how = frame_source::CHAIN;

		if ( !crash_unwind_step ( file, image, view, n == 1, regs, how ) )
			break;

		uint64_t pc = regs.value [ pc_slot ];
		uint64_t sp = regs.value [ sp_slot ];

		if ( !pc || !regs.known [ sp_slot ] || sp < old_sp || ( sp == old_sp && pc == old_pc ) || ( sp == old_sp && n > 1 ) )
			break;

		crash_frame& made = image.frames.emplace ( );

		made.pc = pc;
		made.sp = sp;
		made.frame = regs.value [ fp_slot ];
		made.how = how;
		thread.frame_count++;
		structured = structured || how == frame_source::TABLE || how == frame_source::CFI || how == frame_source::CHAIN;

		if ( !crash_code_at ( file, pc ) && crash_module_at ( image, pc ) < 0 )
			break;

	}

	if ( thread.frame_count == 1 && !structured )
		crash_scan_stack ( file, image, view, thread );

}

const loader::symbol* loader::crash_nearest_symbol ( const binary& file, const crash_image& image, uint64_t address ) {

	int32_t owner = crash_module_at ( image, address );
	uint64_t floor = owner >= 0 ? image.modules [ static_cast < size_t > ( owner ) ].base : ( address > 0x100000 ? address - 0x100000 : 0 );
	const symbol* best = nullptr;

	for ( const symbol& item : file.functions ) {

		if ( item.address <= address && item.address > floor && !item.name.empty ( ) && ( !best || item.address > best->address ) )
			best = &item;

	}

	for ( const symbol& item : file.labels ) {

		if ( item.address <= address && item.address > floor && !item.name.empty ( ) && ( !best || item.address > best->address ) )
			best = &item;

	}

	return best;

}

const wchar_t* loader::crash_source_name ( frame_source how ) {

	switch ( how ) {

		case frame_source::CONTEXT: return L"context";
		case frame_source::TABLE: return L"unwind table";
		case frame_source::CFI: return L"CFI";
		case frame_source::CHAIN: return L"frame pointer";
		case frame_source::LEAF: return L"return address";
		default: return L"stack scan";

	}

}

bool loader::crash_symbol_fits ( const binary& file, const crash_image& image, const symbol& named, uint64_t lookup ) {

	int32_t owner = crash_module_at ( image, lookup );

	if ( file.type == format::MINIDUMP && owner >= 0 && ( file.arch == machine::X64 || file.arch == machine::ARM64 ) ) {

		crash_view view;
		uint64_t entry = 0;
		uint64_t base = image.modules [ static_cast < size_t > ( owner ) ].base;
		uint32_t size = file.arch == machine::X64 ? 12 : 8;

		crash_open_view ( file, view );

		if ( crash_pe_function ( view, base, lookup, size, entry ) ) {

			uint64_t begin = base + view.u32 ( entry );

			if ( file.arch == machine::X64 ) {

				uint32_t unwind = view.u32 ( entry + 8 );

				for ( int32_t hop = 0; hop < 32; hop++ ) {

					uint64_t info = base + ( unwind & ~1u );

					if ( unwind & 1 ) {

						begin = base + view.u32 ( info );
						unwind = view.u32 ( info + 8 );

						continue;

					}

					uint8_t flags = view.u8 ( info ) >> 3;
					uint8_t count = view.u8 ( info + 2 );

					if ( !( flags & 4 ) )
						break;

					uint64_t parent = info + 4 + static_cast < uint64_t > ( ( count + 1 ) & ~1 ) * 2;

					begin = base + view.u32 ( parent );
					unwind = view.u32 ( parent + 8 );

				}

			}

			return named.address >= begin;

		}

	}

	uint64_t reach = file.type == format::MINIDUMP ? 0x2000 : 0x10000;

	return lookup - named.address <= reach;

}

void loader::crash_frame_text ( const binary& file, const crash_image& image, const crash_frame& frame, base::writer& out ) {

	crash_place ( image, frame.pc, out );

	uint64_t lookup = frame.how == frame_source::CONTEXT || !frame.pc ? frame.pc : frame.pc - 1;
	const symbol* named = crash_nearest_symbol ( file, image, lookup );

	if ( named && !crash_symbol_fits ( file, image, *named, lookup ) )
		named = nullptr;

	if ( named ) {

		out.add ( L"  " ).add ( named->name.get ( ) );

		if ( frame.pc != named->address )
			out.add ( L"+0x" ).hex ( frame.pc - named->address );

	}

}

void loader::crash_stack_notes ( binary& file, crash_image& image ) {

	if ( image.stack_note_first >= 0 && image.stack_note_first <= file.notes.count ( ) )
		file.notes.resize ( static_cast < size_t > ( image.stack_note_first ) );

	image.stack_note_first = file.notes.count ( );

	bool decimal = file.type != format::MINIDUMP;

	for ( const crash_thread& thread : image.threads ) {

		if ( !thread.frame_count )
			continue;

		base::writer line;

		line.add ( L"Call stack of thread " );

		if ( decimal )
			line.number ( thread.id );
		else
			line.add ( L"0x" ).hex ( thread.id );

		line.add ( L":" );
		file.notes.emplace ( ).set ( line.text ( ) );

		for ( int32_t i = 0; i < thread.frame_count && i < 48; i++ ) {

			const crash_frame& frame = image.frames [ static_cast < size_t > ( thread.first_frame + i ) ];

			line.clear ( );
			line.add ( L"  #" ).number ( i ).add ( i < 10 ? L"   " : L"  " );
			crash_frame_text ( file, image, frame, line );
			line.add ( L"  (" ).add ( crash_source_name ( frame.how ) ).add ( L", sp 0x" ).hex ( frame.sp ).add ( L")" );
			file.notes.emplace ( ).set ( line.text ( ) );

		}

		if ( thread.frame_count > 48 ) {

			line.clear ( );
			line.add ( L"  ... " ).number ( thread.frame_count - 48 ).add ( L" more frames" );
			file.notes.emplace ( ).set ( line.text ( ) );

		}

	}

}

void loader::crash_walk_all ( binary& file ) {

	if ( !file.crash )
		return;

	crash_image& image = *file.crash;

	image.frames.clear ( );

	for ( int32_t i = 0; i < image.threads.count ( ); i++ )
		crash_walk_thread ( file, image, i );

	crash_stack_notes ( file, image );

}
