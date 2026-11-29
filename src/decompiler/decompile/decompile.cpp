#include "decompiler/decompile/decompile.h"
#include "decompiler/builder/builder.h"
#include "decompiler/abi/abi.h"
#include "decompiler/emit/program/program.h"
#include "decompiler/emit/layout/layout.h"
#include "decompiler/managed/entry/entry.h"
#include "analysis/described/described.h"
#include "base/clock/clock.h"

bool decompiler::decompile ( const analysis::database& db, uint64_t function, namer& names, result& out ) {

	double started = base::seconds ( );

	out.text.clear ( );
	out.spans.clear ( );
	out.lines.clear ( );
	out.hints.clear ( );
	out.aliases.clear ( );
	out.function = function;

	if ( db.managed ( ) && db.cpu == analysis::isa::CIL )
		return managed::decompile ( db, function, out );

	bool arm64 = db.arm && db.cpu == analysis::isa::ARM64;

	if ( ( ( db.arm || db.risc ( ) || db.managed ( ) ) && !arm64 ) || db.sixteen ) {

		const wchar_t* message = db.cpu == analysis::isa::ARM32 ? L"// The decompiler doesn't handle 32-bit ARM yet." : ( db.cpu == analysis::isa::RISCV ? L"// The decompiler doesn't handle RISC-V yet." : L"// The decompiler doesn't handle MIPS yet." );
		message = db.cpu == analysis::isa::PPC ? L"// The decompiler doesn't handle PowerPC yet." : message;
		message = db.bytecode ( ) ? ( db.cpu == analysis::isa::WASM ? L"// The decompiler doesn't handle WebAssembly yet." : L"// The decompiler doesn't handle Dalvik bytecode yet." ) : message;
		message = db.managed ( ) ? ( db.cpu == analysis::isa::CIL ? L"// The decompiler doesn't handle .NET CIL yet." : L"// The decompiler doesn't handle JVM bytecode yet." ) : message;
		message = db.sixteen ? L"// The decompiler doesn't handle 16-bit x86 yet." : message;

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
	b->long_mode = db.long_mode || arm64;
	b->system_v = b->long_mode && db.file && db.file->system_v ( );
	b->arm64 = arm64;
	b->function = function;

	use_abi ( b->system_v );

	bool ok = arm64 ? b->lift_arm64 ( ) : b->lift ( );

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