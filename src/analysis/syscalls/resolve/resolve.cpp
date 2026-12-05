#include "analysis/syscalls/resolve/resolve.h"
#include "analysis/syscalls/tables/tables.h"
#include "analysis/syscalls/linux/linux.h"
#include "analysis/syscalls/windows/windows.h"
#include "analysis/syscalls/words/words.h"
#include "decompiler/lift/syscalls/syscalls.h"
#include "base/strings/strings.h"

analysis::system analysis::note_system ( const loader::binary& file ) {

	static const char* const owners [ 3 ] = { "FreeBSD", "NetBSD", "OpenBSD" };
	static const system kinds [ 3 ] = { system::freebsd, system::netbsd, system::openbsd };

	for ( const loader::section& item : file.sections ) {

		if ( !base::contains_folded ( item.name, L".note" ) || !item.raw || item.offset >= file.size )
			continue;

		if ( base::contains_folded ( item.name, L"netbsd" ) )
			return system::netbsd;

		if ( base::contains_folded ( item.name, L"openbsd" ) )
			return system::openbsd;

		uint64_t end = base::min ( item.offset + item.raw, file.size );

		for ( int32_t k = 0; k < 3; k++ ) {

			const char* owner = owners [ k ];
			int32_t length = base::text_length ( owner );

			for ( uint64_t at = item.offset; at + static_cast < uint64_t > ( length ) <= end; at++ ) {

				bool same = true;

				for ( int32_t c = 0; c < length && same; c++ )
					same = file.data [ at + static_cast < uint64_t > ( c ) ] == static_cast < uint8_t > ( owner [ c ] );

				if ( same )
					return kinds [ k ];

			}

		}

	}

	return system::unknown;

}

analysis::system analysis::binary_system ( const loader::binary& file ) {

	if ( file.type == loader::format::MACHO32 || file.type == loader::format::MACHO64 )
		return system::darwin;

	if ( file.type == loader::format::PE32 || file.type == loader::format::PE64 )
		return system::windows;

	if ( file.type != loader::format::ELF32 && file.type != loader::format::ELF64 )
		return system::unknown;

	uint8_t abi = file.size > 8 ? file.data [ 7 ] : 0;

	if ( abi == 9 )
		return system::freebsd;

	if ( abi == 2 )
		return system::netbsd;

	if ( abi == 12 )
		return system::openbsd;

	system noted = note_system ( file );

	return noted != system::unknown ? noted : system::linux;

}

const wchar_t* analysis::system_label ( system os ) {

	switch ( os ) {

		case system::linux: return L"Linux";
		case system::freebsd: return L"FreeBSD";
		case system::openbsd: return L"OpenBSD";
		case system::netbsd: return L"NetBSD";
		case system::darwin: return L"Darwin";
		case system::windows: return L"Windows";
		default: return L"";

	}

}

analysis::abi_width analysis::binary_width ( const loader::binary& file ) {

	if ( file.type == loader::format::ELF64 || file.type == loader::format::PE64 || file.type == loader::format::MACHO64 )
		return abi_width::wide;

	if ( file.type == loader::format::ELF32 && file.arch == loader::machine::MIPS && file.size > 40 ) {

		bool big = file.data [ 5 ] == 2;
		uint32_t flags = big ? ( static_cast < uint32_t > ( file.data [ 36 ] ) << 24 ) | ( file.data [ 37 ] << 16 ) | ( file.data [ 38 ] << 8 ) | file.data [ 39 ] : ( static_cast < uint32_t > ( file.data [ 39 ] ) << 24 ) | ( file.data [ 38 ] << 16 ) | ( file.data [ 37 ] << 8 ) | file.data [ 36 ];

		if ( flags & 0x20 )
			return abi_width::n32;

	}

	return abi_width::narrow;

}

const wchar_t* analysis::linux_syscall_name ( loader::machine arch, int64_t number, abi_width width ) {

	const decompiler::syscall_entry* entry = nullptr;

	switch ( arch ) {

		case loader::machine::X64: entry = decompiler::linux_syscall ( number, true ); break;
		case loader::machine::X86: entry = decompiler::linux_syscall ( number, false ); break;
		case loader::machine::ARM64: entry = decompiler::arm64_syscall ( number ); break;
		case loader::machine::ARM: return syscall_lookup ( linux_arm_calls, linux_arm_count, number );
		case loader::machine::RISCV: return width == abi_width::wide ? syscall_lookup ( linux_riscv64_calls, linux_riscv64_count, number ) : syscall_lookup ( linux_riscv32_calls, linux_riscv32_count, number );
		case loader::machine::PPC: return width == abi_width::wide ? syscall_lookup ( linux_ppc64_calls, linux_ppc64_count, number ) : syscall_lookup ( linux_ppc32_calls, linux_ppc32_count, number );

		case loader::machine::MIPS:

			if ( width == abi_width::wide )
				return syscall_lookup ( linux_mips_n64_calls, linux_mips_n64_count, number );

			if ( width == abi_width::n32 )
				return syscall_lookup ( linux_mips_n32_calls, linux_mips_n32_count, number );

			return syscall_lookup ( linux_mips_o32_calls, linux_mips_o32_count, number );

		case loader::machine::LOONGARCH:
		case loader::machine::HEXAGON: {

			const wchar_t* name = syscall_lookup ( linux_riscv64_calls, linux_riscv64_count, number );

			return name && !base::contains_folded ( name, L"riscv" ) ? name : nullptr;

		}

		default: return nullptr;

	}

	return entry ? entry->name : nullptr;

}

const wchar_t* analysis::syscall_name ( system os, loader::machine arch, int64_t number, bool& mach, abi_width width ) {

	mach = false;

	switch ( os ) {

		case system::windows:
			return windows_syscall ( windows_host_syscalls ( ), number );

		case system::darwin: {

			if ( arch == loader::machine::X64 || arch == loader::machine::X86 ) {

				int64_t family = number >> 24;
				int64_t index = number & 0xFFFFFF;

				if ( family == 1 ) {

					mach = true;

					return syscall_lookup ( mach_traps, mach_trap_count, index );

				}

				return family == 2 ? syscall_lookup ( darwin_calls, darwin_call_count, index ) : nullptr;

			}

			if ( number < 0 ) {

				mach = true;

				return syscall_lookup ( mach_traps, mach_trap_count, -number );

			}

			return syscall_lookup ( darwin_calls, darwin_call_count, number );

		}

		case system::freebsd:
			return syscall_lookup ( freebsd_calls, freebsd_call_count, number );

		case system::openbsd: {

			const wchar_t* own = syscall_lookup ( openbsd_calls, openbsd_call_count, number );

			return own ? own : syscall_lookup ( bsd_common_calls, bsd_common_count, number );

		}

		case system::netbsd: {

			const wchar_t* own = syscall_lookup ( netbsd_calls, netbsd_call_count, number );

			return own ? own : syscall_lookup ( bsd_common_calls, bsd_common_count, number );

		}

		case system::linux:
			return linux_syscall_name ( arch, number, width );

		default:
			return nullptr;

	}

}

void analysis::describe_syscall ( const syscall_site& site, base::writer& out ) {

	out.add ( site.mach ? L"Mach" : system_label ( site.os ) ).add ( L" " ).add ( site.name );

}

void analysis::scan_x86_syscalls ( const database& db, system os, uint64_t start, uint64_t end, base::list < syscall_site >& out ) {

	bool known = false;
	int64_t value = 0;
	loader::machine arch = db.long_mode ? loader::machine::X64 : loader::machine::X86;

	for ( uint64_t at = start; at < end; ) {

		x86::instruction ins;

		if ( !db.decode ( at, ins ) || !ins.length ) {

			at++;
			known = false;

			continue;

		}

		uint64_t here = at;

		at += ins.length;

		const x86::operand& target = ins.operands [ 0 ];
		const x86::operand& source = ins.operands [ 1 ];
		bool accumulator = target.type == x86::kind::REG && ( target.reg == x86::RAX || target.reg == x86::EAX || target.reg == x86::AX || target.reg == x86::AL );

		bool gate = ins.name == x86::mnemonic::syscall || ins.name == x86::mnemonic::sysenter || ( ins.name == x86::mnemonic::int_ && target.type == x86::kind::IMM && ( target.value == 0x80 || target.value == 0x2E ) );

		if ( gate ) {

			if ( known ) {

				syscall_site site;

				site.address = here;
				site.number = value;
				site.os = os;
				site.name = syscall_name ( os, arch, value, site.mach );

				if ( site.name )
					out.push ( site );

			}

			known = false;

			continue;

		}

		if ( ins.control == x86::flow::CALL ) {

			known = false;

			continue;

		}

		if ( !accumulator )
			continue;

		if ( ins.name == x86::mnemonic::mov && source.type == x86::kind::IMM ) {

			known = true;
			value = target.reg == x86::EAX ? static_cast < int64_t > ( static_cast < uint32_t > ( source.value ) ) : source.value;

		} else if ( ins.name == x86::mnemonic::xor_ && source.type == x86::kind::REG && source.reg == target.reg ) {

			known = true;
			value = 0;

		} else if ( target.access & x86::WRITE )
			known = false;

	}

}

void analysis::scan_arm64_syscalls ( const database& db, system os, uint64_t start, uint64_t end, base::list < syscall_site >& out ) {

	syscall_tracker regs;
	int32_t number_reg = os == system::darwin ? 16 : 8;

	for ( uint64_t at = start; at < end; at += 4 ) {

		arm64::instruction ins;

		if ( !db.decode_arm ( at, ins ) || !ins.valid ( ) ) {

			regs = syscall_tracker ( );

			continue;

		}

		const arm64::operand& first = ins.operands [ 0 ];
		const arm64::operand& second = ins.operands [ 1 ];

		if ( base::same_text ( ins.name, "svc" ) ) {

			if ( os == system::windows && first.type == arm64::kind::IMM && first.value ) {

				syscall_site site;

				site.address = at;
				site.number = first.value;
				site.os = os;
				site.name = syscall_name ( os, loader::machine::ARM64, site.number, site.mach );

				if ( site.name )
					out.push ( site );

			} else if ( regs.known [ number_reg ] ) {

				syscall_site site;

				site.address = at;
				site.number = regs.value [ number_reg ];
				site.os = os;
				site.name = syscall_name ( os, loader::machine::ARM64, site.number, site.mach );

				if ( site.name )
					out.push ( site );

			}

			continue;

		}

		if ( ins.control == arm64::flow::CALL ) {

			regs = syscall_tracker ( );

			continue;

		}

		if ( first.type != arm64::kind::REG || first.reg >= 32 || ins.name [ 0 ] == 's' || ins.name [ 0 ] == 'c' || ins.name [ 0 ] == 't' || ins.name [ 0 ] == 'b' )
			continue;

		bool narrow = first.size == arm64::bank::W;

		if ( ( base::same_text ( ins.name, "mov" ) || base::same_text ( ins.name, "movz" ) ) && second.type == arm64::kind::IMM ) {

			int64_t value = second.value << ( second.modifier == arm64::shift::LSL ? second.amount : 0 );

			regs.known [ first.reg ] = true;
			regs.value [ first.reg ] = narrow ? static_cast < int64_t > ( static_cast < int32_t > ( value ) ) : value;

		} else if ( base::same_text ( ins.name, "movn" ) && second.type == arm64::kind::IMM ) {

			int64_t value = ~( second.value << ( second.modifier == arm64::shift::LSL ? second.amount : 0 ) );

			regs.known [ first.reg ] = true;
			regs.value [ first.reg ] = narrow ? static_cast < int64_t > ( static_cast < int32_t > ( value ) ) : value;

		} else
			regs.known [ first.reg ] = false;

	}

}

int32_t analysis::find_syscalls ( const database& db, base::list < syscall_site >& out ) {

	out.clear ( );

	if ( !db.file )
		return 0;

	system os = binary_system ( *db.file );
	abi_width width = binary_width ( *db.file );
	loader::machine arch = db.file->arch;

	if ( os == system::unknown )
		return 0;

	for ( const function_info& info : db.functions ) {

		if ( db.arm )
			scan_arm64_syscalls ( db, os, info.start, info.end, out );
		else if ( db.cpu == isa::X86 && ( arch == loader::machine::X86 || arch == loader::machine::X64 ) )
			scan_x86_syscalls ( db, os, info.start, info.end, out );
		else if ( arch == loader::machine::ARM )
			scan_arm32_syscalls ( db, os, info.start, info.end, out );
		else if ( arch == loader::machine::RISCV )
			scan_riscv_syscalls ( db, os, width, info.start, info.end, out );
		else if ( arch == loader::machine::MIPS )
			scan_mips_syscalls ( db, os, width, info.start, info.end, out );
		else if ( arch == loader::machine::PPC )
			scan_ppc_syscalls ( db, os, width, info.start, info.end, out );
		else if ( arch == loader::machine::LOONGARCH )
			scan_loongarch_syscalls ( db, os, info.start, info.end, out );
		else if ( arch == loader::machine::HEXAGON )
			scan_hexagon_syscalls ( db, os, info.start, info.end, out );

	}

	return out.count ( );

}