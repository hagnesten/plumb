#include "analysis/syscalls/tests/tests.h"
#include "analysis/syscalls/resolve/resolve.h"
#include "analysis/syscalls/tables/tables.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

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