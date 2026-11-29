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
#include "cil/tests/tests.h"
#include "decompiler/managed/tests/tests.h"
#include "jvm/tests/tests.h"
#include "dalvik/tests/tests.h"
#include "wasm/tests/tests.h"
#include "loader/hex/hex.h"
#include "x86/tests/tests.h"
#include "analysis/interrupts/interrupts.h"
#include "loader/dos/tests/tests.h"
#include "loader/minidump/tests/tests.h"
#include "loader/core/tests/tests.h"
#include "loader/firmware/tests/tests.h"
#include "debugger/remote/packets/packets.h"
#include "cpus/i8051/tests/tests.h"
#include "cpus/avr/tests/tests.h"
#include "cpus/m6502/tests/tests.h"
#include "cpus/z80/tests/tests.h"
#include "cpus/sm83/tests/tests.h"
#include "cpus/msp430/tests/tests.h"
#include "cpus/ebpf/tests/tests.h"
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
	failed += analysis::interrupt_self_test ( report.data ( ), report.count ( ) );

	for ( int32_t i = 0; report [ i ]; i++ )
		out.push ( static_cast < char > ( report [ i ] < 128 ? report [ i ] : '?' ) );

	out.push ( '\n' );
	report [ 0 ] = 0;
	failed += loader::dos_self_test ( report.data ( ), report.count ( ) );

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

	base::writer line;

	line.add ( L"failures " ).number ( failed );
	append ( out, line );
	write_text ( target, out );

	return true;

}
