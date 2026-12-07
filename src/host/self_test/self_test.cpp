#ifdef PLUMB_HARNESS

#include "host/self_test/self_test.h"
#include "python/tests/tests.h"
#include "idc/tests/tests.h"
#include "arm64/tests/tests.h"
#include "arm32/tests/tests.h"
#include "riscv/tests/tests.h"
#include "mips/tests/tests.h"
#include "ppc/tests/tests.h"
#include "demangle/tests/tests.h"
#include "loader/dwarf/tests/tests.h"
#include "loader/idb/tests/tests.h"
#include "ui/tools/analysis/idatests/idatests.h"
#include "cil/tests/tests.h"
#include "decompiler/managed/tests/tests.h"
#include "jvm/tests/tests.h"
#include "dalvik/tests/tests.h"
#include "wasm/tests/tests.h"
#include "loader/hex/hex.h"
#include "x86/tests/tests.h"
#include "x86/assembler16_tests/assembler16_tests.h"
#include "analysis/interrupts/interrupts.h"
#include "analysis/real/tests/tests.h"
#include "analysis/tests/tests.h"
#include "loader/dos/tests/tests.h"
#include "decompiler/lift/x86_16/tests/real16_tests.h"
#include "decompiler/lift/arm32/tests/arm32_tests.h"
#include "decompiler/lift/riscv/tests/riscv_tests.h"
#include "decompiler/lift/mips/tests/mips_tests.h"
#include "decompiler/lift/described/tests/described_tests.h"
#include "decompiler/wasm/tests/wasm_tests.h"
#include "loader/dos/netest/netest.h"
#include "loader/dos/letest/letest.h"
#include "loader/minidump/tests/tests.h"
#include "loader/core/tests/tests.h"
#include "loader/kernel/tests/tests.h"
#include "loader/android/tests/tests.h"
#include "loader/objc/tests/tests.h"
#include "loader/dyld/tests/tests.h"
#include "loader/uefi/tests/tests.h"
#include "loader/il2cpp/tests/tests.h"
#include "loader/unreal/tests/tests.h"
#include "loader/script/tests/tests.h"
#include "loader/crash/checks/checks.h"
#include "loader/firmware/tests/tests.h"
#include "debugger/remote/packets/packets.h"
#include "cpus/i8051/tests/tests.h"
#include "cpus/avr/tests/tests.h"
#include "cpus/m6502/tests/tests.h"
#include "cpus/z80/tests/tests.h"
#include "cpus/sm83/tests/tests.h"
#include "cpus/msp430/tests/tests.h"
#include "cpus/ebpf/tests/tests.h"
#include "cpus/m68k/tests/tests.h"
#include "cpus/superh/tests/tests.h"
#include "cpus/sparc/tests/tests.h"
#include "cpus/xtensa/tests/tests.h"
#include "cpus/loongarch/tests/tests.h"
#include "cpus/assembly/assembly.h"
#include "cpus/niosii/tests/tests.h"
#include "cpus/pic/tests/tests.h"
#include "cpus/v850/tests/tests.h"
#include "cpus/m32r/tests/tests.h"
#include "cpus/s390x/tests/tests.h"
#include "cpus/arc/tests/tests.h"
#include "cpus/hexagon/tests/tests.h"
#include "cpus/tricore/tests/tests.h"
#include "cpus/switches/switches.h"
#include "cpus/arguments/arguments.h"
#include "typelib/tests/tests.h"
#include "gauge/tests/tests.h"
#include "fitting/tests/tests.h"
#include "procinfo/tests/tests.h"
#include "debugger/tests/tests.h"
#include "inspect/tests/tests.h"
#include "decompiler/typebank/tests/tests.h"
#include "script/tests/tests.h"
#include "decompiler/interproc/tests/tests.h"
#include "analysis/diff/tests/tests.h"
#include "analysis/classes/tests/tests.h"
#include "loader/lines/tests/tests.h"
#include "ui/tools/editing/itemtests/itemtests.h"
#include "ui/core/statustests/statustests.h"
#include "wire/tests/tests.h"
#include "ui/core/app/app.h"
#include "analysis/drivers/tests/tests.h"
#include "analysis/syscalls/tests/tests.h"
#include "host/headless/capture.h"

bool host::self_test_mode ( ) {

	const wchar_t* target = argument ( L"--self-test" );

	if ( !target )
		return false;

	base::list < wchar_t > report;
	base::list < char > out;
	int32_t failed = 0;

	report.resize ( 1 << 20 );
	report [ 0 ] = 0;

	if ( argument ( L"--described" ) ) {

		failed += decompiler::described_self_test ( report.data ( ), report.count ( ) );

		for ( int32_t i = 0; report [ i ]; i++ )
			out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

		append ( out, base::writer ( ).add ( L"\nfailures " ).number ( failed ) );
		write_text ( target, out );

		return true;

	}

	failed += python::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	report [ 0 ] = 0;
	failed += idc::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	report [ 0 ] = 0;
	failed += arm64::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	report [ 0 ] = 0;
	failed += demangle::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += riscv::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += mips::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += ppc::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += arm32::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::dwarf::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::idb::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += ui::ida_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += dalvik::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += wasm::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cil::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += decompiler::managed::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += jvm::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::hex_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += x86::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += x86::assembler16_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += analysis::interrupt_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += analysis::real_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += analysis::analysis_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::dos_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += decompiler::real16_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += decompiler::arm32_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += decompiler::riscv_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += decompiler::mips_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += decompiler::described_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += decompiler::wasm_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::ne_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::le_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::minidump_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::core_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::kernel_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::android_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::objc_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::dyld_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::uefi_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::il2cpp_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::unreal_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::script_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::crash_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::raw_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += debugger::remote::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::i8051::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::avr::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::m6502::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::z80::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::sm83::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::msp430::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::ebpf::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::m68k::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::superh::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::sparc::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::xtensa::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::loongarch::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::niosii::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::pic::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::v850::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::m32r::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::s390x::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::arc::self_test ( report.data ( ), report.count ( ) );
	failed += cpus::hexagon::self_test ( report.data ( ), report.count ( ) );
	failed += cpus::tricore::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::assembly_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += cpus::arguments_self_test ( report.data ( ), report.count ( ) );
	failed += cpus::switches_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += typelib::self_test ( report.data ( ), report.count ( ), argument ( L"--typelib-root" ), argument ( L"--typelib-emit" ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += gauge::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += fitting::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += procinfo::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += debugger::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += inspect::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += decompiler::bank_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += script::self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += decompiler::interproc_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += analysis::diff_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += analysis::classes_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::lines_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += ui::items_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += ui::status_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += wire::wire_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	{

		ui::app* plugin_app = new ui::app ( );

		plugin_app->plugins_start ( );

		for ( int32_t i = 0; i < plugin_app->plugins.count ( ); i++ )
			plugin_app->plugin_load ( i );

		failed += plugin_app->plugin_self_tests ( report.data ( ), report.count ( ) );
		plugin_app->plugins_stop ( );
		delete plugin_app;

	}

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += analysis::drivers_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += analysis::syscalls_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );

	base::writer line;

	line.add ( L"failures " ).number ( failed );
	append ( out, line );
	write_text ( target, out );

	return true;

}

#endif