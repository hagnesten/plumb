#include "decompiler/managed/entry/entry.h"
#include "decompiler/managed/body/body.h"
#include "decompiler/managed/stack/stack.h"
#include "decompiler/managed/flow/flow.h"
#include "decompiler/managed/structure/structure.h"
#include "decompiler/managed/refine/refine.h"
#include "decompiler/managed/slots/slots.h"
#include "decompiler/managed/statements/statements.h"
#include "decompiler/managed/headers/headers.h"
#include "decompiler/managed/classes/classes.h"
#include "decompiler/managed/closures/closures.h"
#include "decompiler/managed/idioms/idioms.h"
#include "decompiler/managed/machines/machines.h"
#include "decompiler/managed/strings/strings.h"
#include "decompiler/managed/attributes/attributes.h"
#include "loader/binary/binary.h"
#include "base/clock/clock.h"

uint64_t decompiler::managed::type_key ( int32_t type ) {

	return type_key_tag | static_cast < uint32_t > ( type );

}

int32_t decompiler::managed::key_type ( uint64_t key ) {

	if ( ( key & 0xFFFFFFFF00000000ull ) != type_key_tag )
		return -1;

	return static_cast < int32_t > ( key & 0x7FFFFFFF );

}

bool decompiler::managed::run_method ( method_state& state ) {

	if ( !decode_body ( state ) )
		return false;

	build_blocks ( state );
	build_scopes ( state );

	if ( !simulate ( state ) )
		return false;

	inline_slots ( state );

	if ( state.machine != machine_kind::NONE && !rewrite_machine ( state ) )
		return false;

	string_switches ( state );
	analyze_flow ( state );

	if ( !build_structure ( state ) )
		return false;

	drop_leave_gotos ( state, state.body, 0 );
	relabel ( state );
	refine ( state, state.body );
	rewrite_captures ( state );
	apply_all_idioms ( state );

	if ( state.machine != machine_kind::NONE )
		finish_machine ( state );

	strip_return ( state );
	relabel ( state );

	return !state.failed;

}

decompiler::managed::method_state* decompiler::managed::run_member ( const loader::clr::model& source, const loader::binary& file, int32_t method, decompiler::namer* names, bool& ok ) {

	const loader::clr::method_info& info = source.methods [ static_cast < size_t > ( method ) ];
	int32_t move = -1;
	machine_kind kind = machine_of ( source, method, move );
	method_state* state = new method_state ( );

	ok = false;

	if ( !info.body ) {

		prepare_method ( *state, source, file, method );
		state->names = names;

		return state;

	}

	if ( kind != machine_kind::NONE && move >= 0 ) {

		prepare_method ( *state, source, file, move );
		state->names = names;
		state->machine = kind;
		state->shown_method = method;
		state->display_self = true;
		state->rename_key = info.code;
		ok = run_method ( *state );

		if ( ok )
			return state;

		delete state;
		state = new method_state ( );

	}

	prepare_method ( *state, source, file, method );
	state->names = names;
	ok = run_method ( *state );

	return state;

}

void decompiler::managed::print_run_body ( method_state& state, text_sink& sink, bool ok ) {

	uint64_t address = state.code;

	sink_line ( sink, L"{", syntax::PLAIN, address );
	sink.indent++;

	if ( ok )
		print_body ( state, sink );
	else {

		base::writer text;

		text.add ( L"// Couldn't rebuild C# from this method's IL (" ).number ( state.code_size ).add ( L" bytes); the listing has the instructions." );
		sink_line ( sink, text.text ( ), syntax::COMMENT, address );

	}

	sink.indent--;
	sink_line ( sink, L"}", syntax::PLAIN, address );

	if ( sink.out ) {

		sink.out->instructions += state.code_items.count ( );
		sink.out->blocks += state.blocks.count ( );

		for ( uint8_t flag : state.labeled )
			sink.out->gotos += flag ? 1 : 0;

		sink.out->locals += state.locals.count ( );

	}

}

bool decompiler::managed::print_method_body ( const loader::clr::model& source, const loader::binary& file, int32_t method, text_sink& sink, decompiler::namer* names ) {

	bool ok = false;
	method_state* state = run_member ( source, file, method, names, ok );

	print_run_body ( *state, sink, ok );
	delete state;

	return ok;

}

void decompiler::managed::print_field_inits ( method_state& state, text_sink& sink ) {

	for ( int32_t statement : state.field_inits ) {

		const cs_statement& item = state.statements [ static_cast < size_t > ( statement ) ];
		const il_node& target = state.nodes [ static_cast < size_t > ( item.step.target ) ];

		if ( target.member.field < 0 )
			continue;

		print_field ( state, sink, target.member.field, &state, item.step.value );

	}

	if ( !state.field_inits.empty ( ) )
		sink_blank ( sink, state.code );

}

void decompiler::managed::print_member ( const loader::clr::model& source, const loader::binary& file, int32_t method, text_sink& sink, decompiler::namer* names, bool type_view ) {

	const loader::clr::method_info& info = source.methods [ static_cast < size_t > ( method ) ];
	uint64_t address = info.body ? info.code : 0;
	method_state head;
	bool ok = false;
	method_state* state = run_member ( source, file, method, names, ok );

	prepare_method ( head, source, file, method );
	head.names = names;

	if ( !type_view && ok )
		print_field_inits ( *state, sink );

	print_attributes ( head, sink, 0x06000000u | static_cast < uint32_t > ( method + 1 ), address );
	sink_begin ( sink, address );
	print_method_header ( head, sink, method, ok ? state : nullptr );

	if ( !info.body ) {

		sink_put ( sink, L";" );
		sink_end ( sink );
		delete state;

		return;

	}

	sink_end ( sink );
	print_run_body ( *state, sink, ok );
	delete state;

}

void decompiler::managed::decompile_note ( result& out, const wchar_t* message, uint64_t address ) {

	text_sink sink;

	sink.out = &out;
	sink_line ( sink, message, syntax::COMMENT, address );

}

void decompiler::managed::decompile_method ( const loader::clr::model& source, const loader::binary& file, int32_t method, decompiler::namer* names, result& out ) {

	method_state head;
	text_sink sink;
	const loader::clr::method_info& info = source.methods [ static_cast < size_t > ( method ) ];
	uint64_t address = info.body ? info.code : 0;

	sink.out = &out;
	sink.address = address;
	prepare_method ( head, source, file, method );
	head.names = names;

	int32_t opened = open_context ( head, sink, info.owner, true, address );

	print_member ( source, file, method, sink, names, false );
	close_context ( sink, opened, address );

}

void decompiler::managed::decompile_type ( const loader::clr::model& source, const loader::binary& file, int32_t type, decompiler::namer* names, result& out ) {

	method_state head;
	text_sink sink;

	sink.out = &out;
	head.source = &source;
	head.file = &file;
	head.owner = type;
	head.names = names;

	int32_t opened = open_context ( head, sink, type, false, 0 );

	print_whole_type ( source, file, type, sink, 0, names );
	close_context ( sink, opened, 0 );

}

bool decompiler::managed::decompile ( const analysis::database& db, uint64_t function, decompiler::namer* names, result& out ) {

	double started = base::seconds ( );
	const loader::binary* file = db.file;
	const loader::clr::model* source = file ? file->dotnet : nullptr;

	if ( !source ) {

		decompile_note ( out, L"// This image has no .NET metadata to decompile.", function );
		out.ok = true;
		out.seconds = base::seconds ( ) - started;

		return true;

	}

	int32_t type = key_type ( function );

	if ( type >= 0 && type < source->types.count ( ) )
		decompile_type ( *source, *file, type, names, out );
	else {

		int32_t method = source->method_at ( function );

		if ( method < 0 )
			decompile_note ( out, L"// No .NET method starts here.", function );
		else
			decompile_method ( *source, *file, method, names, out );

	}

	out.ok = true;
	out.seconds = base::seconds ( ) - started;

	return true;

}
