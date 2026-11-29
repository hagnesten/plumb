#include "decompiler/jvm/entry/entry.h"
#include "decompiler/jvm/classes/classes.h"
#include "decompiler/jvm/body/body.h"
#include "loader/jvm/names/names.h"
#include "loader/binary/binary.h"
#include "base/clock/clock.h"

uint64_t decompiler::jvm::class_key ( int32_t owner ) {

	return class_key_tag | static_cast < uint32_t > ( owner );

}

int32_t decompiler::jvm::key_class ( uint64_t key ) {

	if ( ( key & 0xFFFFFFFF00000000ull ) != class_key_tag )
		return -1;

	return static_cast < int32_t > ( key & 0x7FFFFFFF );

}

void decompiler::jvm::decompile_note ( result& out, const wchar_t* message, uint64_t address ) {

	java::text_sink sink;

	sink.out = &out;
	java::sink_line ( sink, message, syntax::COMMENT, address );

}

void decompiler::jvm::decompile_method ( const loader::jvm::model& source, const loader::binary& file, int32_t method, result& out ) {

	java::method_state* state = new java::method_state ( );
	java::text_sink sink;
	jvm_source from;
	int32_t owner = source.methods [ static_cast < size_t > ( method ) ].owner;

	from.source = &source;
	from.file = &file;
	from.owner = owner;
	from.base = file.base;
	read_layout ( source, owner, from.layout );

	base::writer name;

	loader::jvm::class_title ( source, owner, name );
	state->owner = java::add_text ( *state, name.text ( ) );
	sink.out = &out;
	sink.address = file.base + source.methods [ static_cast < size_t > ( method ) ].code;
	print_class_line ( *state, sink, from );
	sink.indent++;
	print_method ( source, file, method, sink );
	sink.indent--;
	java::sink_line ( sink, L"}", syntax::PLAIN, sink.address );
	delete state;

}

void decompiler::jvm::decompile_class ( const loader::jvm::model& source, const loader::binary& file, int32_t owner, result& out ) {

	class_counts counts;

	print_class ( source, file, owner, out, counts );

}

bool decompiler::jvm::decompile ( const analysis::database& db, uint64_t function, result& out ) {

	double started = base::seconds ( );
	const loader::binary* file = db.file;
	const loader::jvm::model* source = file ? file->java : nullptr;

	if ( !source ) {

		decompile_note ( out, L"// This image has no Java class files to decompile.", function );
		out.ok = true;
		out.seconds = base::seconds ( ) - started;

		return true;

	}

	int32_t owner = key_class ( function );

	if ( owner >= 0 && owner < source->classes.count ( ) )
		decompile_class ( *source, *file, owner, out );
	else {

		int32_t method = function >= file->base ? source->method_at ( function - file->base ) : -1;

		if ( method < 0 )
			decompile_note ( out, L"// No Java method starts here.", function );
		else
			decompile_method ( *source, *file, method, out );

	}

	out.ok = true;
	out.seconds = base::seconds ( ) - started;

	return true;

}
