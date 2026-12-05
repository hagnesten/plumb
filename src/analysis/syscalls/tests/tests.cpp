#include "analysis/syscalls/tests/tests.h"
#include "analysis/syscalls/resolve/resolve.h"
#include "analysis/syscalls/tables/tables.h"
#include "analysis/syscalls/linux/linux.h"
#include "analysis/syscalls/windows/windows.h"
#include "analysis/syscalls/words/words.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void analysis::syscalls_test_file ( loader::binary& file, const uint8_t* bytes, uint32_t size, loader::machine arch, loader::format type ) {

	file.data = const_cast < uint8_t* > ( bytes );
	file.size = size;
	file.arch = arch;
	file.type = type;

	loader::section& code = file.sections.emplace ( );

	code.address = 0x1000;
	code.offset = 0;
	code.size = size;
	code.raw = size;
	code.read = true;
	code.execute = true;
	code.type = loader::kind::CODE;

}

int32_t analysis::syscalls_scan_test ( const uint8_t* bytes, uint32_t size, loader::machine arch, bool big, abi_width width, base::list < syscall_site >& out ) {

	loader::binary file;
	database db;

	syscalls_test_file ( file, bytes, size, arch, loader::format::ELF32 );
	db.file = &file;
	db.big = big;
	out.clear ( );

	uint64_t start = 0x1000;
	uint64_t end = 0x1000 + size;

	if ( arch == loader::machine::ARM && size >= 4 && !big && ( bytes [ 3 ] & 0xF0 ) != 0xE0 )
		start |= 1;

	if ( arch == loader::machine::ARM )
		scan_arm32_syscalls ( db, system::linux, start, end, out );
	else if ( arch == loader::machine::RISCV )
		scan_riscv_syscalls ( db, system::linux, width, start, end, out );
	else if ( arch == loader::machine::MIPS )
		scan_mips_syscalls ( db, system::linux, width, start, end, out );
	else if ( arch == loader::machine::PPC )
		scan_ppc_syscalls ( db, system::linux, width, start, end, out );
	else if ( arch == loader::machine::LOONGARCH )
		scan_loongarch_syscalls ( db, system::linux, start, end, out );
	else if ( arch == loader::machine::HEXAGON )
		scan_hexagon_syscalls ( db, system::linux, start, end, out );

	file.data = nullptr;
	file.size = 0;
	db.file = nullptr;

	return out.count ( );

}

int32_t analysis::syscalls_self_test ( wchar_t* report, int32_t room ) {

	int32_t passed = 0;
	int32_t failed = 0;
	base::writer notes;

	auto verify = [ & ] ( bool ok, const wchar_t* what ) {

		if ( ok ) {

			passed++;

			return;

		}

		failed++;
		notes.add ( L"syscalls fail " ).add ( what ).add ( L"\n" );

	};

	auto sorted = [ ] ( const syscall_name_row* rows, int32_t count ) {

		for ( int32_t i = 1; i < count; i++ ) {

			if ( rows [ i - 1 ].number >= rows [ i ].number )
				return false;

		}

		return true;

	};

	auto named = [ ] ( system os, loader::machine arch, int64_t number, const wchar_t* expected, bool mach_expected ) {

		bool mach = false;
		const wchar_t* got = syscall_name ( os, arch, number, mach );

		return got && base::same_text ( got, expected ) && mach == mach_expected;

	};

	verify ( sorted ( darwin_calls, darwin_call_count ) && sorted ( mach_traps, mach_trap_count ) && sorted ( freebsd_calls, freebsd_call_count ) && sorted ( bsd_common_calls, bsd_common_count ) && sorted ( openbsd_calls, openbsd_call_count ) && sorted ( netbsd_calls, netbsd_call_count ), L"tables sorted" );
	verify ( named ( system::darwin, loader::machine::X64, 0x2000004, L"write", false ) && named ( system::darwin, loader::machine::X64, 0x100001F, L"mach_msg_trap", true ), L"darwin x86-64 classes" );
	verify ( named ( system::darwin, loader::machine::ARM64, 4, L"write", false ) && named ( system::darwin, loader::machine::ARM64, -31, L"mach_msg_trap", true ) && named ( system::darwin, loader::machine::ARM64, 516, L"ulock_wake", false ), L"darwin arm64 traps" );
	verify ( named ( system::freebsd, loader::machine::X64, 4, L"write", false ) && named ( system::freebsd, loader::machine::X64, 551, L"fstat", false ) && named ( system::freebsd, loader::machine::ARM64, 477, L"mmap", false ), L"freebsd calls" );
	verify ( named ( system::openbsd, loader::machine::X64, 7, L"getentropy", false ) && named ( system::openbsd, loader::machine::X64, 4, L"write", false ) && named ( system::netbsd, loader::machine::X64, 197, L"mmap", false ), L"openbsd and netbsd calls" );
	verify ( named ( system::linux, loader::machine::X64, 1, L"sys_write", false ) && named ( system::linux, loader::machine::ARM64, 64, L"sys_write", false ) && named ( system::linux, loader::machine::X86, 4, L"sys_write", false ), L"linux calls" );

	auto linux_named = [ ] ( loader::machine arch, abi_width width, int64_t number, const wchar_t* expected ) {

		const wchar_t* got = linux_syscall_name ( arch, number, width );

		return got && base::same_text ( got, expected );

	};

	verify ( sorted ( linux_arm_calls, linux_arm_count ) && sorted ( linux_riscv64_calls, linux_riscv64_count ) && sorted ( linux_riscv32_calls, linux_riscv32_count ) && sorted ( linux_mips_o32_calls, linux_mips_o32_count ) && sorted ( linux_mips_n64_calls, linux_mips_n64_count ) && sorted ( linux_mips_n32_calls, linux_mips_n32_count ) && sorted ( linux_ppc32_calls, linux_ppc32_count ) && sorted ( linux_ppc64_calls, linux_ppc64_count ), L"linux tables sorted" );
	verify ( linux_named ( loader::machine::ARM, abi_width::narrow, 4, L"sys_write" ) && linux_named ( loader::machine::ARM, abi_width::narrow, 0x0F0002, L"sys_arm_cacheflush" ) && linux_named ( loader::machine::ARM, abi_width::narrow, 120, L"sys_clone" ), L"linux arm eabi and private calls" );
	verify ( linux_named ( loader::machine::RISCV, abi_width::wide, 64, L"sys_write" ) && linux_named ( loader::machine::RISCV, abi_width::wide, 259, L"sys_riscv_flush_icache" ) && linux_named ( loader::machine::RISCV, abi_width::narrow, 63, L"sys_read" ), L"linux riscv calls" );
	verify ( linux_named ( loader::machine::MIPS, abi_width::narrow, 4004, L"sys_write" ) && linux_named ( loader::machine::MIPS, abi_width::wide, 5001, L"sys_write" ) && linux_named ( loader::machine::MIPS, abi_width::n32, 6001, L"sys_write" ) && !linux_syscall_name ( loader::machine::MIPS, 4, abi_width::narrow ), L"linux mips o32, n64, n32" );
	verify ( linux_named ( loader::machine::PPC, abi_width::narrow, 4, L"sys_write" ) && linux_named ( loader::machine::PPC, abi_width::wide, 4, L"sys_write" ) && linux_named ( loader::machine::LOONGARCH, abi_width::wide, 64, L"sys_write" ) && !linux_syscall_name ( loader::machine::LOONGARCH, 259, abi_width::wide ), L"linux powerpc and loongarch" );

	base::list < syscall_site > sites;
	const uint8_t arm_code [ 8 ] = { 0x04, 0x70, 0xA0, 0xE3, 0x00, 0x00, 0x00, 0xEF };
	const uint8_t arm_call [ 12 ] = { 0x04, 0x70, 0xA0, 0xE3, 0xFE, 0xFF, 0xFF, 0xEB, 0x00, 0x00, 0x00, 0xEF };
	const uint8_t thumb_code [ 4 ] = { 0x04, 0x27, 0x00, 0xDF };
	const uint8_t riscv_code [ 10 ] = { 0x93, 0x08, 0x00, 0x04, 0x73, 0x00, 0x00, 0x00, 0xF5, 0x48 };
	const uint8_t riscv_short [ 6 ] = { 0xF5, 0x48, 0x73, 0x00, 0x00, 0x00 };
	const uint8_t mips_code [ 8 ] = { 0x24, 0x02, 0x0F, 0xA4, 0x00, 0x00, 0x00, 0x0C };
	const uint8_t ppc_code [ 8 ] = { 0x38, 0x00, 0x00, 0x04, 0x44, 0x00, 0x00, 0x02 };
	const uint8_t loong_code [ 8 ] = { 0x0B, 0x00, 0x81, 0x03, 0x00, 0x00, 0x2B, 0x00 };

	verify ( syscalls_scan_test ( arm_code, 8, loader::machine::ARM, false, abi_width::narrow, sites ) == 1 && sites [ 0 ].address == 0x1004 && base::same_text ( sites [ 0 ].name, L"sys_write" ), L"arm svc with r7" );
	verify ( !syscalls_scan_test ( arm_call, 12, loader::machine::ARM, false, abi_width::narrow, sites ), L"arm call clears r7" );
	verify ( syscalls_scan_test ( thumb_code, 4, loader::machine::ARM, false, abi_width::narrow, sites ) == 1 && sites [ 0 ].address == 0x1002, L"thumb svc with r7" );
	verify ( syscalls_scan_test ( riscv_code, 10, loader::machine::RISCV, false, abi_width::wide, sites ) == 1 && base::same_text ( sites [ 0 ].name, L"sys_write" ), L"riscv ecall with a7" );
	verify ( syscalls_scan_test ( riscv_short, 6, loader::machine::RISCV, false, abi_width::wide, sites ) == 1 && base::same_text ( sites [ 0 ].name, L"sys_ioctl" ), L"riscv compressed li" );
	verify ( syscalls_scan_test ( mips_code, 8, loader::machine::MIPS, true, abi_width::narrow, sites ) == 1 && base::same_text ( sites [ 0 ].name, L"sys_write" ), L"mips syscall with v0" );
	verify ( syscalls_scan_test ( ppc_code, 8, loader::machine::PPC, true, abi_width::narrow, sites ) == 1 && base::same_text ( sites [ 0 ].name, L"sys_write" ), L"powerpc sc with r0" );
	verify ( syscalls_scan_test ( loong_code, 8, loader::machine::LOONGARCH, false, abi_width::wide, sites ) == 1 && base::same_text ( sites [ 0 ].name, L"sys_write" ), L"loongarch syscall with a7" );

	const uint8_t hexagon_code [ 8 ] = { 0xA6, 0xCB, 0x00, 0x78, 0x04, 0xC0, 0x00, 0x54 };

	verify ( syscalls_scan_test ( hexagon_code, 8, loader::machine::HEXAGON, false, abi_width::narrow, sites ) == 1 && sites [ 0 ].address == 0x1004 && base::same_text ( sites [ 0 ].name, L"sys_exit" ), L"hexagon trap0 with r6" );

	const uint8_t stubs [ 16 ] = { 0x4C, 0x8B, 0xD1, 0xB8, 0x0F, 0x00, 0x00, 0x00, 0x48, 0x89, 0x5C, 0x24, 0x08, 0x90, 0x90, 0xC3 };
	loader::binary library;
	windows_syscalls table;

	syscalls_test_file ( library, stubs, 16, loader::machine::X64, loader::format::ELF64 );

	const wchar_t* export_names [ 3 ] = { L"NtClose", L"NtSaveKey", L"RtlZero" };
	const uint64_t export_at [ 3 ] = { 0x1000, 0x1008, 0x1000 };

	for ( int32_t i = 0; i < 3; i++ ) {

		loader::exported& item = library.exports.emplace ( );

		item.name.set ( export_names [ i ] );
		item.address = export_at [ i ];

	}

	bool collected = windows_collect ( library, table ) == 1;

	windows_sort ( table );
	verify ( collected && base::same_text ( windows_syscall ( table, 15 ), L"NtClose" ) && !windows_syscall ( table, 16 ), L"windows stub numbers" );
	library.data = nullptr;
	library.size = 0;

	const windows_syscalls& host = windows_host_syscalls ( );
	wchar_t windows_folder [ 8 ];

	if ( platform::environment ( L"WINDIR", windows_folder, 8 ) > 0 ) {

		bool close_found = false;

		for ( const windows_entry& entry : host.entries ) {

			const wchar_t* name = host.names [ static_cast < size_t > ( entry.name ) ].get ( );

			if ( base::same_text ( name, L"NtClose" ) )
				close_found = base::same_text ( windows_syscall ( host, entry.number ), L"NtClose" );

		}

		verify ( host.entries.count ( ) > 400 && close_found, L"host ntdll and win32u stubs" );

	}

	bool mach = false;

	verify ( !syscall_name ( system::freebsd, loader::machine::X64, 9999, mach ) && !syscall_name ( system::darwin, loader::machine::X64, 0x3000001, mach ), L"unknown numbers stay unnamed" );

	syscall_site site;
	base::writer text;

	site.os = system::freebsd;
	site.name = L"write";
	describe_syscall ( site, text );
	verify ( base::same_text ( text.text ( ), L"FreeBSD write" ), L"description" );

	base::writer line;

	line.add ( notes.text ( ) ).add ( L"syscalls: " ).number ( passed ).add ( L" passed, " ).number ( failed ).add ( L" failed" );
	base::copy_text ( line.text ( ), report, room );

	return failed;

}