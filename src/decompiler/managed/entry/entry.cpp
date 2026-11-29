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
	analyze_flow ( state );

	if ( !build_structure ( state ) )
		return false;

	refine ( state, state.body );
	strip_return ( state );

	return !state.failed;

}

bool decompiler::managed::print_method_body ( const loader::clr::model& source, const loader::binary& file, int32_t method, text_sink& sink ) {

	method_state state;
	uint64_t address = source.methods [ static_cast < size_t > ( method ) ].code;

	prepare_method ( state, source, file, method );
	sink_line ( sink, L"{", syntax::PLAIN, address );
	sink.indent++;

	bool ok = run_method ( state );

	if ( ok )
		print_body ( state, sink );
	else {

		base::writer text;

		text.add ( L"// Couldn't rebuild C# from this method's IL (" ).number ( source.methods [ static_cast < size_t > ( method ) ].code_size ).add ( L" bytes); the listing has the instructions." );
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

	return ok;

}

void decompiler::managed::decompile_note ( result& out, const wchar_t* message, uint64_t address ) {

	text_sink sink;

	sink.out = &out;
	sink_line ( sink, message, syntax::COMMENT, address );

}

void decompiler::managed::decompile_method ( const loader::clr::model& source, const loader::binary& file, int32_t method, result& out ) {

	method_state head;
	text_sink sink;
	const loader::clr::method_info& info = source.methods [ static_cast < size_t > ( method ) ];
	uint64_t address = info.body ? info.code : 0;

	sink.out = &out;
	sink.address = address;
	prepare_method ( head, source, file, method );

	int32_t opened = open_context ( head, sink, info.owner, true, address );

	sink_begin ( sink, address );
	print_method_header ( head, sink, method );

	if ( !info.body ) {

		sink_put ( sink, L";" );
		sink_end ( sink );

	} else {

		sink_end ( sink );
		print_method_body ( source, file, method, sink );

	}

	close_context ( sink, opened, address );

}

void decompiler::managed::decompile_type ( const loader::clr::model& source, const loader::binary& file, int32_t type, result& out ) {

	method_state head;
	text_sink sink;

	sink.out = &out;
	head.source = &source;
	head.file = &file;
	head.owner = type;

	int32_t opened = open_context ( head, sink, type, false, 0 );

	print_whole_type ( source, file, type, sink, 0 );
	close_context ( sink, opened, 0 );

}

bool decompiler::managed::decompile ( const analysis::database& db, uint64_t function, result& out ) {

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
		decompile_type ( *source, *file, type, out );
	else {

		int32_t method = source->method_at ( function );

		if ( method < 0 )
			decompile_note ( out, L"// No .NET method starts here.", function );
		else
			decompile_method ( *source, *file, method, out );

	}

	out.ok = true;
	out.seconds = base::seconds ( ) - started;

	return true;

}
