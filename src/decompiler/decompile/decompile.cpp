#include "decompiler/decompile/decompile.h"
#include "decompiler/lift/ppc/callees/ppc_callees.h"
#include "decompiler/lift/mips/callees/mips_callees.h"
#include "decompiler/lift/described/lifter/described_lifter.h"
#include "decompiler/builder/builder.h"
#include "decompiler/abi/abi.h"
#include "decompiler/emit/program/program.h"
#include "decompiler/emit/layout/layout.h"
#include "decompiler/managed/entry/entry.h"
#include "decompiler/jvm/entry/entry.h"
#include "decompiler/dalvik/entry/entry.h"
#include "analysis/described/described.h"
#include "base/clock/clock.h"

bool decompiler::decompile ( const analysis::database& db, uint64_t function, namer& names, result& out ) {

	double started = base::seconds ( );

	out.text.clear ( );
	out.spans.clear ( );
	out.lines.clear ( );
	out.hints.clear ( );
	out.call_hints.clear ( );
	out.aliases.clear ( );
	out.function = function;

	if ( db.managed ( ) && db.cpu == analysis::isa::CIL )
		return managed::decompile ( db, function, &names, out );

	if ( db.il_part && db.file && db.file->dotnet && ( db.file->dotnet->method_at ( function ) >= 0 || managed::key_type ( function ) >= 0 ) )
		return managed::decompile ( db, function, &names, out );

	if ( db.managed ( ) && db.cpu == analysis::isa::JVM && db.file && db.file->java )
		return jvm::decompile ( db, function, out );

	if ( db.cpu == analysis::isa::DALVIK && db.file && db.file->dex )
		return dalvik::decompile ( db, function, out );

	bool arm64 = db.arm && db.cpu == analysis::isa::ARM64;
	bool wasm = db.cpu == analysis::isa::WASM && db.file && db.file->wasm;
	bool ppc = db.cpu == analysis::isa::PPC && db.file;
	bool arm32 = db.cpu == analysis::isa::ARM32 && db.file;
	bool riscv = db.cpu == analysis::isa::RISCV && db.file;
	bool mips = db.cpu == analysis::isa::MIPS && db.file;
	const dcpu* table = db.cpu == analysis::isa::DESCRIBED && db.file ? described_table ( db ) : nullptr;
	bool described = table != nullptr;

	if ( ( db.arm || db.risc ( ) || db.managed ( ) || db.cpu == analysis::isa::DESCRIBED ) && !arm64 && !wasm && !ppc && !arm32 && !riscv && !mips && !described ) {

		const wchar_t* message = db.cpu == analysis::isa::ARM32 ? L"// The decompiler doesn't handle 32-bit ARM yet." : ( db.cpu == analysis::isa::RISCV ? L"// The decompiler doesn't handle RISC-V yet." : L"// The decompiler doesn't handle MIPS yet." );
		message = db.cpu == analysis::isa::PPC ? L"// The decompiler doesn't handle PowerPC yet." : message;
		message = db.bytecode ( ) ? ( db.cpu == analysis::isa::WASM ? L"// The decompiler doesn't handle WebAssembly yet." : L"// The decompiler doesn't handle Dalvik bytecode yet." ) : message;
		message = db.managed ( ) ? ( db.cpu == analysis::isa::CIL ? L"// The decompiler doesn't handle .NET CIL yet." : L"// The decompiler doesn't handle JVM bytecode yet." ) : message;

		wchar_t described [ 96 ];

		if ( db.cpu == analysis::isa::DESCRIBED && analysis::described_message ( db, described, 96 ) )
			message = described;

		span note;
		line row;

		for ( int32_t i = 0; message [ i ]; i++ )
			out.text.push ( message [ i ] );

		note.length = out.text.count ( );
		note.kind = syntax::COMMENT;
		row.length = out.text.count ( );
		row.span_count = 1;
		row.address = function;
		out.spans.push ( note );
		out.lines.push ( row );
		out.instructions = 0;
		out.blocks = 0;
		out.ok = true;
		out.seconds = base::seconds ( ) - started;

		return true;

	}

	builder* b = new builder ( );

	b->db = &db;
	b->file = db.file;
	b->names = &names;
	b->out = &out;
	b->long_mode = described ? table->width == 8 : ( ( db.long_mode && !arm32 && !riscv && !mips ) || arm64 || ( ( ppc || riscv || mips ) && db.xlen == 64 ) );
	b->system_v = b->long_mode && db.file && db.file->system_v ( ) && !ppc && !riscv && !mips && !described;
	b->arm64 = arm64 || ppc || arm32 || riscv || mips || described;
	b->described = described;

	if ( described ) {

		for ( int32_t r = 0; r < table->register_count && r < 64; r++ ) {

			if ( r != table->stack && r != table->zero )
				b->described_general |= 1ull << r;

		}

		b->described_saved = table->saved;
		b->described_spoiled = table->clobbered;
		b->described_names = table->registers;
		b->described_name_count = table->register_count;
		b->described_stack = table->stack;
		b->described_stack_arguments = table->stack_arguments;

	}
	b->ppc = ppc;
	b->arm32 = arm32;
	b->riscv = riscv;
	b->mips = mips;
	b->mips_wide = mips && mips_wide_abi ( db );
	b->ppc_abi = ppc ? ppc_convention ( db ) : 0;
	b->sixteen = db.sixteen;
	b->function = function;

	use_abi ( b->system_v );

	const wchar_t* located = arm64 || ppc || arm32 || riscv || mips || described || b->system_v ? nullptr : names.prototype ( function );

	if ( located && has_locations ( located ) ) {

		base::writer problem;

		b->user_located = parse_prototype ( located, b->long_mode, b->prototype, problem ) && b->prototype.located;

	}

	bool ok = wasm ? b->lift_wasm ( ) : ( db.sixteen ? b->lift_real16 ( ) : ( arm64 ? b->lift_arm64 ( ) : ( ppc ? b->lift_ppc ( ) : ( arm32 ? b->lift_arm32 ( ) : ( riscv ? b->lift_riscv ( ) : ( mips ? b->lift_mips ( ) : ( described ? b->lift_described ( ) : b->lift ( ) ) ) ) ) ) ) );

	if ( ok ) {

		const wchar_t* declared = names.prototype ( function );

		if ( declared ) {

			base::writer problem;

			if ( parse_prototype ( declared, b->long_mode, b->prototype, problem ) ) {

				b->has_prototype = true;
				b->params = b->prototype.count;
				b->returns_value = !b->prototype.result_type.empty;
				b->returns_float = ( b->prototype.result_type.bits & FLOATING ) != 0;

				if ( b->returns_value )
					b->return_size = b->prototype.result_type.size;

			}

		}

		if ( !b->has_prototype && b->long_mode ) {

			for ( const block_code& item : b->code ) {

				if ( item.reachable && item.end == term::TAIL && item.returned >= 0 && !b->bare_return )
					b->returns_value = true;

			}

		}

		for ( const analysis::block& item : b->graph.blocks )
			out.instructions += item.instructions;

		out.blocks = b->graph.blocks.count ( );
		ok = emit ( *b );

		if ( ok ) {

			drop_unreachable ( out );
			space_lines ( out );

		}

	}

	out.ok = ok;
	out.seconds = base::seconds ( ) - started;
	delete b;

	return ok;

}