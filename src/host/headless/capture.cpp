#ifdef PLUMB_HARNESS

#include "host/headless/capture.h"
#include "ui/core/app/app.h"
#include "ui/core/session/session.h"
#include "analysis/syscalls/resolve/resolve.h"
#include "x86/instruction/instruction.h"
#include "x86/decoder/decoder.h"
#include "x86/printer/printer.h"
#include "x86/assembler/assembler.h"
#include "x86/assembler16/assembler16.h"
#include "arm64/decoder/decoder.h"
#include "arm64/printer/printer.h"
#include "arm32/decoder/decoder.h"
#include "arm32/printer/printer.h"
#include "riscv/decoder/decoder.h"
#include "riscv/printer/printer.h"
#include "mips/decoder/decoder.h"
#include "mips/printer/printer.h"
#include "ppc/decoder/decoder.h"
#include "ppc/printer/printer.h"
#include "isa/matcher/matcher.h"
#include "isa/printer/printer.h"
#include "isa/assembler/assembler.h"
#include "cpus/registry/registry.h"
#include "loader/firmware/options/options.h"
#include "host/self_test/self_test.h"
#include "host/remote_test/remote_test.h"
#include "host/debug_test/debug_test.h"
#if defined ( _WIN32 )
#include "host/tap_test/tap_test.h"
#include "host/call_test/call_test.h"
#include "host/invoke_test/invoke_test.h"
#include "host/patch_test/patch_test.h"
#include "host/protocol_test/protocol_test.h"
#include "host/crypt_test/crypt_test.h"
#endif
#include "host/pointer_test/pointer_test.h"
#include "host/gauge_bench/gauge_bench.h"
#include "host/wire_test/wire_test.h"
#include "host/script_bench/script_bench.h"
#include "host/listings/listings.h"
#include "host/bytecode/bytecode.h"
#include "host/segmented/segmented.h"
#include "host/idadump/idadump.h"
#include "host/isa_lines/isa_lines.h"
#include "host/typelibs/typelibs.h"
#include "decompiler/interproc/order/order.h"
#include "decompiler/emit/flags/flags.h"
#include "analysis/database/database.h"
#include "analysis/graph/graph.h"
#include "analysis/signatures/signatures.h"
#include "analysis/runtime_names/runtime_names.h"
#include "base/files/files.h"
#include "base/clock/clock.h"
#include "base/strings/strings.h"
#include "base/utf8/utf8.h"
#include "host/screenshots/screenshots.h"
#include "platform/files/files.h"
#include "platform/process/process.h"

int32_t host::argument_count = 0;

wchar_t** host::arguments = nullptr;

const wchar_t* host::argument ( const wchar_t* name ) {

	for ( int32_t i = 1; i + 1 < argument_count; i++ ) {

		if ( base::same_text ( arguments [ i ], name ) )
			return arguments [ i + 1 ];

	}

	return nullptr;

}

bool host::plugin_harness_mode ( ) {

	ui::app* plugin_app = new ui::app ( );
	bool handled = false;

	plugin_app->plugins_start ( );

	for ( int32_t i = 0; i < plugin_app->plugins.count ( ); i++ )
		plugin_app->plugin_load ( i );

	handled = plugin_app->plugin_harness ( );
	plugin_app->plugins_stop ( );
	delete plugin_app;

	return handled;

}

float host::parse_float ( const wchar_t* text ) {

	float value = 0.0f;
	float scale = 0.0f;
	bool negative = false;

	if ( *text == L'-' ) {

		negative = true;
		text++;

	}

	for ( ; *text; text++ ) {

		if ( *text == L'.' ) {

			scale = 0.1f;

			continue;

		}

		if ( *text < L'0' || *text > L'9' )
			break;

		if ( scale > 0.0f ) {

			value += static_cast < float > ( *text - L'0' ) * scale;
			scale *= 0.1f;

		} else
			value = value * 10.0f + static_cast < float > ( *text - L'0' );

	}

	return negative ? -value : value;

}

bool host::plain_names::name ( uint64_t address, bool code, wchar_t* out, int32_t room ) {

	return owner->symbol_name ( address, code, out, room );

}

bool host::plain_names::literal ( uint64_t address, wchar_t* out, int32_t room ) {

	return decompiler::string_literal ( owner->file, address, out, room );

}

wchar_t host::plain_names::number_form ( uint64_t address, int64_t value, int32_t occurrence ) {

	return owner->code_number_form ( address, value, occurrence );

}

const wchar_t* host::plain_names::prototype ( uint64_t function ) {

	return owner->prototype_for ( function );

}

const wchar_t* host::plain_names::role ( uint64_t function ) {

	return owner->callback_role ( function );

}

const wchar_t* host::plain_names::derived ( uint64_t function ) {

	return store.find ( function );

}

bool host::plain_names::derive ( uint64_t function, const decompiler::result& code ) {

	bool changed = store.record ( function, code );

	if ( argument ( L"--caller-types" ) && hints.absorb ( code ) )
		changed = true;

	return changed;

}

const wchar_t* host::plain_names::local_type ( uint64_t function, const wchar_t* key ) {

	int32_t index = decompiler::param_key_index ( key );

	return index >= 0 ? hints.find ( function, index ) : nullptr;

}

bool host::plain_names::number_notes ( ) {

	return argument ( L"--numbers" ) != nullptr;

}

bool host::plain_names::expand_ternary ( ) {

	const wchar_t* style = argument ( L"--ternary" );

	return style && base::same_text ( style, L"if" );

}

bool host::plain_names::struct_field ( const wchar_t* type, int64_t offset, wchar_t* out, int32_t room, uint64_t& tag, int32_t& size ) {

	ui::code_names bridge;

	bridge.owner = owner;

	return bridge.struct_field ( type, offset, out, room, tag, size );

}

bool host::disasm_mode ( ) {

	const wchar_t* source = argument ( L"--disasm" );
	const wchar_t* target = argument ( L"--out" );

	if ( !source || !target )
		return false;

	loader::binary file;
	base::writer problem;

	if ( !file.open ( source, problem ) )
		return true;

	loader::raw_arguments ( file, argument ( L"--arch" ), argument ( L"--base" ), problem );
	x86::prepare ( );

	base::list < char > out;
	const isa::description* described = cpus::described_for ( file );
	uint8_t described_state = 0;
	bool long_mode = file.arch == loader::machine::X64;
	uint64_t decoded = 0;
	uint64_t bad = 0;
	uint64_t bytes = 0;
	double started = base::seconds ( );
	char utf8 [ 600 ];
	wchar_t text [ 300 ];
	uint8_t arm_it = 0;
	bool managed = managed_listing ( file, out, decoded, bad, bytes ) || bytecode_listing ( file, out, decoded, bad, bytes );
	bool sixteen = file.arch == loader::machine::X86 && file.code_bits == 16;
	segmented_listing real;

	real.names.file = &file;

	for ( const loader::section& item : file.sections ) {

		if ( item.type != loader::kind::CODE || !item.raw || managed )
			continue;

		const uint8_t* code = file.data + item.offset;
		uint64_t size = base::min ( item.raw, item.size );
		uint64_t at = 0;

		bytes += size;

		while ( at < size ) {

			uint64_t address = item.address + at;
			base::writer line;

			listing_address ( file, address, line );

			if ( described ) {

				isa::instruction word;
				uint64_t step = described->align ? described->align : 1;
				const isa::description* chosen = described->variant ? described->variant ( *described, described_state ) : described;

				if ( isa::decode ( chosen ? *chosen : *described, code + at, static_cast < size_t > ( size - at ), address, word ) ) {

					if ( word.cpu && word.cpu->advance )
						described_state = word.cpu->advance ( *word.cpu, word, described_state );

					isa::format_text ( word, text, 300 );
					line.add ( text );
					step = word.length;
					decoded++;

				} else {

					line.add ( L"(bad)" );
					bad++;

				}

				at += step;
				line.add ( L"\n" );

				int32_t length = base::utf8_from_wide ( line.text ( ), line.size ( ), utf8, 599 );

				for ( int32_t i = 0; i < length; i++ )
					out.push ( utf8 [ i ] );

				continue;

			}

			if ( file.arch == loader::machine::RISCV || file.arch == loader::machine::MIPS || file.arch == loader::machine::PPC ) {

				bool ok = false;
				uint32_t step = 4;

				if ( file.arch == loader::machine::RISCV ) {

					riscv::instruction word;

					ok = riscv::decode ( code + at, static_cast < size_t > ( size - at ), address, word, file.wide ( ) ? 64 : 32 );

					if ( ok ) {

						riscv::format_text ( word, text, 300 );
						step = word.length;

					} else
						step = 2;

				} else if ( file.arch == loader::machine::PPC ) {

					ppc::instruction word;
					ppc::variant mode;

					mode.wide = file.wide ( );
					mode.big = file.big_endian ( );
					ok = ppc::decode ( code + at, static_cast < size_t > ( size - at ), address, word, mode );

					if ( ok ) {

						ppc::format_text ( word, text, 300 );
						step = word.length;

					}

				} else {

					mips::instruction word;
					mips::variant mode;

					mode.wide = file.wide ( );
					mode.big = file.big_endian ( );
					mode.release6 = ( file.machine_flags >> 28 ) == 9 || ( file.machine_flags >> 28 ) == 10;
					ok = mips::decode ( code + at, static_cast < size_t > ( size - at ), address, word, mode );

					if ( ok )
						mips::format_text ( word, text, 300 );

				}

				if ( ok ) {

					line.add ( text );
					decoded++;

				} else {

					line.add ( L"(bad)" );
					bad++;

				}

				at += step;
				line.add ( L"\n" );

				int32_t length = base::utf8_from_wide ( line.text ( ), line.size ( ), utf8, 599 );

				for ( int32_t i = 0; i < length; i++ )
					out.push ( utf8 [ i ] );

				continue;

			}

			if ( file.arch == loader::machine::ARM ) {

				arm32::instruction word;
				arm32::mode state = file.thumb_at ( address ) ? arm32::mode::THUMB : arm32::mode::ARM;
				uint32_t step = state == arm32::mode::THUMB ? 2 : 4;

				if ( arm32::decode ( code + at, static_cast < size_t > ( size - at ), address, state, arm_it, word ) ) {

					arm32::format_text ( word, text, 300 );
					line.add ( text );
					arm_it = word.it;
					step = word.length;
					decoded++;

				} else {

					line.add ( L"(bad)" );
					bad++;

				}

				at += step;
				line.add ( L"\n" );

				int32_t length = base::utf8_from_wide ( line.text ( ), line.size ( ), utf8, 599 );

				for ( int32_t i = 0; i < length; i++ )
					out.push ( utf8 [ i ] );

				continue;

			}

			if ( file.arch == loader::machine::ARM64 ) {

				arm64::instruction word;

				if ( size - at >= 4 && arm64::decode ( code + at, 4, address, word ) ) {

					arm64::format_text ( word, text, 300 );
					line.add ( text );
					decoded++;

				} else {

					line.add ( L"(bad)" );
					bad++;

				}

				at += 4;
				line.add ( L"\n" );

				int32_t length = base::utf8_from_wide ( line.text ( ), line.size ( ), utf8, 599 );

				for ( int32_t i = 0; i < length; i++ )
					out.push ( utf8 [ i ] );

				continue;

			}

			x86::instruction ins;
			bool ok = sixteen ? x86::decode ( code + at, static_cast < size_t > ( size - at ), address, x86::mode::M16, ins ) : x86::decode ( code + at, static_cast < size_t > ( size - at ), address, long_mode, ins );

			if ( ok ) {

				if ( sixteen )
					real.text ( ins, line );
				else {

					x86::format_text ( ins, text, 300, nullptr, x86::ALWAYS_SIZE | x86::PLAIN_RIP | x86::SIGNED_IMM );
					line.add ( text );

				}

				at += ins.length;
				decoded++;

			} else {

				line.add ( L"(bad)" );
				real.clear ( );
				at++;
				bad++;

			}

			line.add ( L"\n" );

			int32_t length = base::utf8_from_wide ( line.text ( ), line.size ( ), utf8, 599 );

			for ( int32_t i = 0; i < length; i++ )
				out.push ( utf8 [ i ] );

		}

	}

	double elapsed = base::seconds ( ) - started;

	write_text ( target, out );

	base::writer summary;
	char line_out [ 400 ];

	summary.add ( L"decoded " ).number ( static_cast < int64_t > ( decoded ) ).add ( L" bad " ).number ( static_cast < int64_t > ( bad ) ).add ( L" bytes " ).number ( static_cast < int64_t > ( bytes ) ).add ( L" seconds " ).fixed ( elapsed, 4 ).add ( L"\n" );

	int32_t length = base::utf8_from_wide ( summary.text ( ), summary.size ( ), line_out, 399 );
	base::writer summary_path;

	summary_path.add ( target ).add ( L".summary" );

	int64_t handle = platform::open_write ( summary_path.text ( ) );

	if ( handle != platform::no_file ) {

		platform::write ( handle, line_out, static_cast < uint64_t > ( length ) );
		platform::close ( handle );

	}

	return true;

}

void host::write_text ( const wchar_t* path, const base::list < char >& out ) {

	int64_t handle = platform::open_write ( path );

	if ( handle == platform::no_file )
		return;

	platform::write ( handle, out.data ( ), static_cast < uint64_t > ( out.size ( ) ) );
	platform::close ( handle );

}

void host::append ( base::list < char >& out, const base::writer& line ) {

	char utf8 [ 4200 ];
	int32_t length = base::utf8_from_wide ( line.text ( ), line.size ( ), utf8, 4199 );

	for ( int32_t i = 0; i < length; i++ )
		out.push ( utf8 [ i ] );

	out.push ( '\n' );

}

bool host::analyze_mode ( ) {

	const wchar_t* source = argument ( L"--analyze" );
	const wchar_t* target = argument ( L"--out" );

	if ( !source || !target )
		return false;

	loader::binary file;
	base::writer problem;
	double opened = base::seconds ( );

	if ( !file.open ( source, problem ) )
		return true;

	loader::raw_arguments ( file, argument ( L"--arch" ), argument ( L"--base" ), problem );

	double loaded = base::seconds ( ) - opened;
	analysis::database* db = new analysis::database ( );
	const wchar_t* thread_text = argument ( L"--threads" );

	if ( thread_text )
		db->thread_limit = static_cast < int32_t > ( parse_float ( thread_text ) );

	db->build ( file, nullptr );

	base::list < char > out;
	base::writer line;
	uint64_t tables = 0;

	for ( const analysis::jump_table& item : db->tables )
		tables += item.count;

	line.add ( L"load " ).fixed ( loaded * 1000.0, 1 ).add ( L" ms, analysis " ).fixed ( db->seconds * 1000.0, 1 ).add ( L" ms on " ).number ( db->threads ).add ( L" threads" );
	append ( out, line );
	line.clear ( );
	line.add ( L"code " ).grouped ( db->code_bytes ).add ( L" bytes, instructions " ).grouped ( db->decoded ).add ( L", functions " ).grouped ( static_cast < uint64_t > ( db->functions.count ( ) ) ).add ( L", chunks " ).grouped ( static_cast < uint64_t > ( db->chunks.count ( ) ) );
	append ( out, line );
	line.clear ( );
	line.add ( L"refs " ).grouped ( static_cast < uint64_t > ( db->refs.count ( ) ) ).add ( L", switch tables " ).grouped ( static_cast < uint64_t > ( db->tables.count ( ) ) ).add ( L" with " ).grouped ( tables ).add ( L" cases" );
	append ( out, line );

	uint64_t covered = 0;

	for ( const analysis::code_map& map : db->maps ) {

		for ( uint64_t w = 0; w < map.words; w++ )
			covered += static_cast < uint64_t > ( __builtin_popcountll ( map.covered [ w ] ) );

	}

	line.clear ( );
	line.clear ( );
	line.add ( L"classes " ).number ( db->classes.count ( ) ).add ( L", virtual functions named " ).number ( db->virtuals.count ( ) );
	append ( out, line );

	if ( db->il_part ) {

		line.clear ( );
		line.add ( L"managed methods " ).grouped ( static_cast < uint64_t > ( db->il_part->functions.count ( ) ) ).add ( L", IL instructions " ).grouped ( db->il_part->decoded ).add ( L", IL refs " ).grouped ( static_cast < uint64_t > ( db->il_part->refs.count ( ) ) );
		append ( out, line );

	}

	for ( int32_t i = 0; i < db->classes.count ( ) && i < 12; i++ ) {

		const analysis::class_info& item = db->classes [ static_cast < size_t > ( i ) ];

		line.clear ( );
		line.add ( L"  " ).add ( item.name.get ( ) ).add ( L" methods " ).number ( item.methods ).add ( L" bases " ).number ( item.base_count ).add ( L" offset " ).number ( item.offset );

		for ( int32_t b = 0; b < item.base_count; b++ )
			line.add ( L" : " ).add ( db->class_bases [ static_cast < size_t > ( item.first_base + b ) ].get ( ) );

		append ( out, line );

	}

	line.clear ( );
	line.add ( L"coverage " ).fixed ( db->code_bytes ? 100.0 * static_cast < double > ( covered ) / static_cast < double > ( db->code_bytes ) : 0.0, 2 ).add ( L"%" );
	append ( out, line );

	if ( argument ( L"--functions" ) ) {

		for ( const analysis::function_info& item : db->functions ) {

			line.clear ( );
			line.hex ( item.start ).add ( L" " ).hex ( item.end ).add ( L" " ).hex ( item.flags ).add ( L" " ).number ( item.instructions ).add ( L" " ).number ( item.callers );
			append ( out, line );

		}

		for ( const analysis::jump_table& item : db->tables ) {

			line.clear ( );
			line.add ( L"table " ).hex ( item.jump ).add ( L" " ).hex ( item.table ).add ( L" " ).number ( item.count ).add ( L" " ).number ( static_cast < int64_t > ( item.type ) );
			append ( out, line );

		}

	}

	if ( argument ( L"--graphs" ) ) {

		for ( const analysis::function_info& item : db->functions ) {

			analysis::function_graph graph;

			if ( !analysis::build_graph ( *db, item.start, graph ) )
				continue;

			line.clear ( );
			line.add ( L"graph " ).hex ( item.start ).add ( L" blocks " ).number ( graph.blocks.count ( ) ).add ( L" edges " ).number ( graph.edges.count ( ) );
			append ( out, line );

			for ( const analysis::block& piece : graph.blocks ) {

				line.clear ( );
				line.add ( L"  block " ).hex ( piece.start ).add ( L" " ).hex ( piece.end ).add ( L" " ).number ( piece.instructions );
				append ( out, line );

			}

			for ( const analysis::edge& link : graph.edges ) {

				line.clear ( );
				line.add ( L"  edge " ).hex ( graph.blocks [ static_cast < size_t > ( link.from ) ].start ).add ( L" -> " ).hex ( graph.blocks [ static_cast < size_t > ( link.to ) ].start ).add ( L" " ).add ( analysis::edge_name ( link.kind ) ).add ( L" " ).number ( link.value );
				append ( out, line );

			}

		}

	}

	if ( argument ( L"--notes" ) ) {

		for ( const base::text& item : file.notes ) {

			line.clear ( );
			line.add ( L"note " ).add ( item.get ( ) );
			append ( out, line );

		}

		for ( const loader::symbol& item : file.functions ) {

			line.clear ( );
			line.add ( L"symbol " ).hex ( item.address ).add ( L" " ).add ( item.name.get ( ) );
			append ( out, line );

		}

	}

	if ( argument ( L"--syscalls" ) ) {

		base::list < analysis::syscall_site > sites;

		analysis::find_syscalls ( *db, sites );

		for ( const analysis::syscall_site& site : sites ) {

			line.clear ( );
			line.add ( L"syscall " ).hex ( site.address ).add ( L" " ).number ( site.number ).add ( L" " );
			analysis::describe_syscall ( site, line );
			append ( out, line );

		}

	}

	if ( argument ( L"--refs" ) ) {

		for ( const analysis::xref& item : db->refs ) {

			line.clear ( );
			line.add ( L"ref " ).hex ( db->ref_target ( item ) ).add ( L" " ).hex ( db->ref_source ( item ) ).add ( L" " ).add ( analysis::ref_name ( item.type ) );
			append ( out, line );

		}

	}

	if ( argument ( L"--runtime" ) ) {

		int32_t named = 0;

		for ( int32_t i = 0; i < db->functions.count ( ); i++ ) {

			uint64_t key = 0;
			const wchar_t* name = analysis::function_key ( *db, i, key ) ? analysis::runtime_name ( key ) : nullptr;

			if ( !name )
				continue;

			line.clear ( );
			line.add ( L"runtime " ).hex ( db->functions [ static_cast < size_t > ( i ) ].start ).add ( L" " ).add ( name );
			append ( out, line );
			named++;

		}

		line.clear ( );
		line.add ( L"runtime names " ).number ( named );
		append ( out, line );

	}

	write_text ( target, out );

	return true;

}

bool host::decompile_mode ( ) {

	const wchar_t* source = argument ( L"--decompile" );
	const wchar_t* target = argument ( L"--out" );

	if ( !source || !target )
		return false;

	ui::app* app = new ui::app ( );

	platform::report_crashes ( argument ( L"--crash" ) );
	app->persist = false;
	app->settings_frozen = true;
	app->analysis_sync = true;
	x86::prepare ( );

	if ( !app->open_file ( source ) )
		return true;

	const wchar_t* which = argument ( L"--function" );
	const wchar_t* limit_text = argument ( L"--count" );
	int32_t limit = limit_text ? static_cast < int32_t > ( parse_float ( limit_text ) ) : 12;
	base::list < char > out;
	base::list < char > timing;
	plain_names names;
	int32_t done = 0;
	double total = 0.0;
	int32_t failed = 0;

	names.owner = app;

	const analysis::database& db = *app->db;
	int32_t total_functions = db.functions.count ( );
	base::list < int32_t > order;
	base::list < base::list < char > > chunks;
	bool derive = !argument ( L"--no-derive" );

	chunks.fill ( static_cast < size_t > ( total_functions ), base::list < char > ( ) );

	if ( derive )
		decompiler::callee_order ( db, order );

	if ( !derive ) {

		for ( int32_t i = 0; i < total_functions; i++ )
			order.push ( i );

	}

	decompiler::caller_hints = argument ( L"--caller-types" ) != nullptr;
	int32_t passes = derive ? static_cast < int32_t > ( number_argument ( L"--passes", 1 ) ) : 1;
	base::list < char > pass_log;

	for ( int32_t pass = 1; pass < passes; pass++ ) {

		int32_t changed = 0;

		for ( int32_t step = 0; step < order.count ( ); step++ ) {

			const analysis::function_info& item = app->db->functions [ static_cast < size_t > ( order [ static_cast < size_t > ( step ) ] ) ];

			if ( item.flags & analysis::THUNK )
				continue;

			decompiler::result code;

			decompiler::decompile ( *app->db, item.start, names, code );

			if ( code.ok && names.derive ( item.start, code ) )
				changed++;

		}

		if ( argument ( L"--pass-log" ) ) {

			append ( pass_log, base::writer ( ).add ( L"pass " ).number ( pass ).add ( L" changed " ).number ( changed ).add ( L" hints " ).number ( names.hints.items.count ( ) ) );
			write_text ( argument ( L"--pass-log" ), pass_log );

		}

		if ( pass > 1 && !changed )
			break;

	}

	for ( int32_t step = 0; step < order.count ( ) && done < limit; step++ ) {

		int32_t i = order [ static_cast < size_t > ( step ) ];
		const analysis::function_info& item = app->db->functions [ static_cast < size_t > ( i ) ];
		wchar_t name [ 200 ];

		app->function_name ( i, name, 200 );

		if ( which && !base::same_text ( which, L"all" ) && !base::same_text ( which, name ) )
			continue;

		if ( item.flags & analysis::THUNK )
			continue;

		decompiler::result code;

		if ( argument ( L"--trace" ) ) {

			base::list < char > note;

			append ( note, base::writer ( ).hex ( item.start ) );
			write_text ( argument ( L"--trace" ), note );

		}

		decompiler::decompile ( *app->db, item.start, names, code );
		total += code.seconds;
		done++;

		if ( argument ( L"--times" ) ) {

			base::list < char > note;

			append ( note, base::writer ( ).hex ( item.start ).add ( L" " ).number ( static_cast < int64_t > ( code.seconds * 1000000.0 ) ).add ( L"\n" ) );
			for ( char c : note )
				timing.push ( c );

			write_text ( argument ( L"--times" ), timing );

		}

		if ( !code.ok ) {

			failed++;

			continue;

		}

		if ( derive )
			names.derive ( item.start, code );

		if ( limit > 200 && !which )
			continue;

		base::list < char >& chunk = chunks [ static_cast < size_t > ( i ) ];
		base::writer header;

		header.add ( L"//----- (" ).hex ( item.start, 16 ).add ( L")----------------------------------------------------" );
		append ( chunk, header );

		for ( const decompiler::line& line : code.lines ) {

			base::writer text;

			for ( int32_t k = 0; k < line.indent; k++ )
				text.add ( L"  " );

			for ( int32_t k = 0; k < line.length && k < 1800; k++ )
				text.add ( code.text [ static_cast < size_t > ( line.text + k ) ] );

			append ( chunk, text );

		}

		append ( chunk, base::writer ( ) );

	}

	for ( const base::list < char >& chunk : chunks ) {

		for ( char c : chunk )
			out.push ( c );

	}

	for ( int32_t i = 0; argument ( L"--managed" ) && db.il_part && i < db.il_part->functions.count ( ) && done < limit; i++ ) {

		const analysis::function_info& item = db.il_part->functions [ static_cast < size_t > ( i ) ];
		decompiler::result code;
		base::writer header;

		decompiler::decompile ( db, item.start, names, code );
		total += code.seconds;
		done++;

		if ( !code.ok ) {

			failed++;

			continue;

		}

		header.add ( L"//----- (" ).hex ( item.start, 16 ).add ( L")----------------------------------------------------" );
		append ( out, header );

		for ( const decompiler::line& line : code.lines ) {

			base::writer text;

			for ( int32_t k = 0; k < line.indent; k++ )
				text.add ( L"  " );

			for ( int32_t k = 0; k < line.length && k < 1800; k++ )
				text.add ( code.text [ static_cast < size_t > ( line.text + k ) ] );

			append ( out, text );

		}

		append ( out, base::writer ( ) );

	}

	base::writer summary;

	summary.add ( L"// " ).number ( done ).add ( L" functions, " ).number ( failed ).add ( L" failed, " ).fixed ( total * 1000.0, 1 ).add ( L" ms" );
	append ( out, summary );
	write_text ( target, out );

	return true;

}

uint64_t host::number_argument ( const wchar_t* name, uint64_t fallback ) {

	const wchar_t* text = argument ( name );
	char narrow [ 32 ];
	int32_t length = 0;
	int64_t value = 0;

	if ( !text )
		return fallback;

	for ( ; text [ length ] && length < 31; length++ )
		narrow [ length ] = static_cast < char > ( text [ length ] >= L'A' && text [ length ] <= L'Z' ? text [ length ] + 32 : ( text [ length ] < 128 ? text [ length ] : '?' ) );

	narrow [ length ] = 0;

	return x86::parse_number ( narrow, value ) ? static_cast < uint64_t > ( value ) : fallback;

}

bool host::assemble_mode ( ) {

	const wchar_t* source = argument ( L"--assemble" );
	const wchar_t* target = argument ( L"--out" );

	if ( !source || !target )
		return false;

	x86::prepare ( );

	base::list < char > input;
	base::list < char > out;
	bool sixteen = number_argument ( L"--bits", 64 ) == 16;
	uint64_t code_base = number_argument ( L"--cs", 0 ) * 16;

	if ( !files::read ( source, input ) )
		return true;

	input.push ( 0 );

	const char* cursor = input.data ( );
	const wchar_t* arch = argument ( L"--arch" );
	const isa::description* described = nullptr;
	loader::binary probe;
	base::writer problem_text;
	uint8_t blank [ 4 ] = { };
	uint64_t running = number_argument ( L"--at", 0x1000 );

	if ( arch && probe.open_memory ( blank, 4, L"line", problem_text ) && loader::raw_arguments ( probe, arch, L"0x1000", problem_text ) )
		described = cpus::described_for ( probe );

	while ( *cursor && described ) {

		char line [ 256 ];
		int32_t length = 0;

		while ( *cursor && *cursor != '\n' && length < 255 ) {

			if ( *cursor != '\r' )
				line [ length++ ] = *cursor;

			cursor++;

		}

		if ( *cursor )
			cursor++;

		line [ length ] = 0;

		if ( !length )
			continue;

		isa::assembled made;
		base::writer result;

		for ( int32_t i = 0; i < length; i++ )
			result.add ( static_cast < wchar_t > ( static_cast < uint8_t > ( line [ i ] ) ) );

		result.add ( L"  |  " );

		if ( !isa::assemble ( *described, line, running, made ) )
			result.add ( L"ERROR" );
		else {

			for ( int32_t i = 0; i < made.length; i++ )
				result.hex ( made.bytes [ i ], 2 ).add ( L" " );

			running += static_cast < uint64_t > ( made.length );

		}

		append ( out, result );

	}

	while ( *cursor && !described ) {

		wchar_t line [ 256 ];
		int32_t length = 0;

		while ( *cursor && *cursor != '\n' && length < 255 ) {

			if ( *cursor != '\r' )
				line [ length++ ] = static_cast < wchar_t > ( static_cast < uint8_t > ( *cursor ) );

			cursor++;

		}

		if ( *cursor )
			cursor++;

		line [ length ] = 0;

		if ( !length )
			continue;

		uint8_t bytes [ 16 ];
		wchar_t problem [ 200 ];
		wchar_t text [ 300 ];
		uint64_t address = sixteen ? code_base + number_argument ( L"--at", 0x100 ) : 0x140001000;
		int32_t made = sixteen ? x86::assemble16 ( line, address, code_base, code_base, nullptr, bytes, 16, problem, 200 ) : x86::assemble ( line, address, true, nullptr, bytes, 16, problem, 200 );
		base::writer result;

		result.add ( line ).add ( L"  |  " );

		if ( made < 0 )
			result.add ( L"ERROR " ).add ( problem );
		else {

			x86::instruction ins;

			for ( int32_t i = 0; i < made; i++ )
				result.hex ( bytes [ i ], 2 ).add ( L" " );

			bool decoded = sixteen ? x86::decode ( bytes, static_cast < size_t > ( made ), address, x86::mode::M16, code_base, ins ) : x86::decode ( bytes, static_cast < size_t > ( made ), address, true, ins );

			if ( decoded ) {

				x86::format_text ( ins, text, 300, nullptr, x86::PLAIN_RIP );
				result.add ( L" =>  " ).add ( text );

			}

		}

		append ( out, result );

	}

	write_text ( target, out );

	return true;

}

bool host::psc_mode ( ) {

	const wchar_t* script_path = argument ( L"--psc" );
	const wchar_t* target = argument ( L"--out" );
	const wchar_t* binary = argument ( L"--open" );

	if ( !script_path || !target )
		return false;

	ui::app* app = new ui::app ( );
	base::list < wchar_t > captured;
	base::list < char > out;

	app->persist = false;
	app->settings_frozen = true;
	app->analysis_sync = true;
	app->script_jit = !argument ( L"--no-jit" );

	if ( argument ( L"--library" ) )
		app->library_path.set ( argument ( L"--library" ) );
	x86::prepare ( );

	if ( binary && !app->open_file ( binary ) )
		return true;

	app->run_script_file ( script_path, &captured );

	int32_t length = base::utf8_from_wide ( captured.data ( ), captured.count ( ), nullptr, 0 );

	if ( length > 0 ) {

		out.resize ( static_cast < size_t > ( length ) );
		base::utf8_from_wide ( captured.data ( ), captured.count ( ), out.data ( ), length );

	}

	write_text ( target, out );

	return true;

}

bool host::runtime_keys_mode ( ) {

	const wchar_t* target = argument ( L"--runtime-keys" );

	if ( !target )
		return false;

	base::list < harvested_key > found;
	x86::prepare ( );

	for ( int32_t a = 1; a < argument_count; a++ ) {

		const wchar_t* path = arguments [ a ];
		int32_t length = 0;

		while ( path [ length ] )
			length++;

		bool elf = length > 4 && base::same_text ( path + length - 4, L".elf" );

		if ( !elf && ( length < 5 || path [ length - 4 ] != L'.' || ( base::fold_case ( path [ length - 3 ] ) != L'e' && base::fold_case ( path [ length - 3 ] ) != L'd' ) ) )
			continue;

		base::writer keyed;

		keyed.add ( path );

		if ( elf ) {

			base::writer stripped;

			for ( int32_t k = 0; k < length - 4; k++ )
				stripped.add ( path [ k ] );

			stripped.add ( L".stripped" );

			if ( !platform::exists ( stripped.text ( ) ) )
				continue;

			keyed.clear ( );
			keyed.add ( stripped.text ( ) );

		}

		ui::app* named = new ui::app ( );

		named->persist = false;
		named->settings_frozen = true;
		named->analysis_sync = true;

		if ( !named->open_file ( path ) || !named->db ) {

			delete named;

			continue;

		}

		base::list < ui::user_name > by_address;

		for ( int32_t i = 0; i < named->db->functions.count ( ); i++ ) {

			wchar_t name [ 400 ];

			if ( !named->meaningful_name ( i, name, 400 ) )
				continue;

			ui::user_name& item = by_address.emplace ( );

			item.address = named->db->functions [ static_cast < size_t > ( i ) ].start;
			item.text.set ( name );

		}

		named->close_file ( );
		delete named;

		ui::app* app = new ui::app ( );

		app->persist = false;
		app->settings_frozen = true;
		app->analysis_sync = true;
		app->load_pdb = false;

		if ( !app->open_file ( keyed.text ( ) ) || !app->db ) {

			delete app;

			continue;

		}

		for ( int32_t i = 0; i < app->db->functions.count ( ); i++ ) {

			wchar_t name [ 400 ];
			uint64_t key = 0;
			uint64_t start = app->db->functions [ static_cast < size_t > ( i ) ].start;
			const ui::user_name* match = nullptr;
			int32_t low = 0;
			int32_t high = by_address.count ( ) - 1;

			while ( low <= high && !match ) {

				int32_t middle = ( low + high ) / 2;
				uint64_t value = by_address [ static_cast < size_t > ( middle ) ].address;

				if ( value == start )
					match = &by_address [ static_cast < size_t > ( middle ) ];
				else if ( value < start )
					low = middle + 1;
				else
					high = middle - 1;

			}

			if ( !match || app->db->functions [ static_cast < size_t > ( i ) ].name >= 0 || !analysis::function_key ( *app->db, i, key ) )
				continue;

			int32_t k = 0;

			for ( const wchar_t* at = match->text.get ( ); *at && k < 399; at++ )
				name [ k++ ] = *at;

			name [ k ] = 0;

			if ( base::same_text ( name, L"main" ) || base::same_text ( name, L"wmain" ) || ( name [ 0 ] == L'c' && name [ 1 ] == L'o' && name [ 2 ] == L'r' && name [ 3 ] == L'p' && name [ 4 ] == L'u' && name [ 5 ] == L's' ) )
				continue;

			bool known = false;

			for ( harvested_key& item : found ) {

				if ( item.key != key )
					continue;

				known = true;

				if ( !base::same_text ( item.name.get ( ), name ) )
					item.clash = true;

			}

			if ( !known ) {

				harvested_key& item = found.emplace ( );

				item.key = key;
				item.name.set ( name );

			}

		}

		app->close_file ( );
		delete app;

	}

	base::list < char > out;

	for ( const harvested_key& item : found ) {

		if ( item.clash )
			continue;

		base::writer line;

		line.hex ( item.key, 16 ).add ( L" " ).add ( item.name.get ( ) );
		append ( out, line );

	}

	write_text ( target, out );

	return true;

}

bool host::debug_main ( ) {

	argument_count = platform::arguments ( arguments );

	if ( !arguments || argument_count < 2 )
		return false;

	if ( runtime_keys_mode ( ) )
		return true;

	if ( self_test_mode ( ) )
		return true;

	if ( remote_test_mode ( ) )
		return true;

	if ( debug_test_mode ( ) )
		return true;

#if defined ( _WIN32 )

	if ( tap_test_mode ( ) )
		return true;

	if ( call_test_mode ( ) )
		return true;

	if ( invoke_test_mode ( ) )
		return true;

	if ( patch_test_mode ( ) )
		return true;

	if ( protocol_test_mode ( ) )
		return true;

	if ( crypt_test_mode ( ) )
		return true;

	if ( plugin_harness_mode ( ) )
		return true;

#endif

	if ( pointer_test_mode ( ) )
		return true;

	if ( remote_real_mode ( ) )
		return true;

	if ( gauge_bench_mode ( ) )
		return true;

	if ( wire_test_mode ( ) )
		return true;

	if ( script_bench_mode ( ) )
		return true;

	if ( psc_mode ( ) )
		return true;

	if ( idb_mode ( ) )
		return true;

	if ( disasm_mode ( ) )
		return true;

	if ( isa_lines_mode ( ) )
		return true;

	if ( typelibs_mode ( ) )
		return true;

	if ( analyze_mode ( ) )
		return true;

	if ( decompile_mode ( ) )
		return true;

	if ( assemble_mode ( ) )
		return true;

	return capture_mode ( );

}

#endif