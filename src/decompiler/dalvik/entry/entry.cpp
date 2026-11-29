#include "decompiler/dalvik/entry/entry.h"
#include "decompiler/dalvik/classes/classes.h"
#include "loader/binary/binary.h"
#include "base/clock/clock.h"

uint64_t decompiler::dalvik::class_key ( uint32_t part, uint32_t def ) {

	return class_key_tag | ( static_cast < uint64_t > ( part & 0xFFF ) << 32 ) | def;

}

bool decompiler::dalvik::key_class ( uint64_t key, uint32_t& part, uint32_t& def ) {

	if ( ( key & 0xFFFF000000000000ull ) != class_key_tag )
		return false;

	part = static_cast < uint32_t > ( ( key >> 32 ) & 0xFFF );
	def = static_cast < uint32_t > ( key & 0xFFFFFFFFu );

	return true;

}

void decompiler::dalvik::decompile_note ( result& out, const wchar_t* message, uint64_t address ) {

	java::text_sink sink;

	sink.out = &out;
	java::sink_line ( sink, message, syntax::COMMENT, address );

}

void decompiler::dalvik::decompile_method ( const loader::dex_image& image, const loader::binary& file, int32_t method, result& out ) {

	const loader::dex_method& item = image.methods [ static_cast < size_t > ( method ) ];
	const loader::dex_part& part = image.parts [ item.part ];
	java::method_state* state = new java::method_state ( );
	java::text_sink sink;

	sink.out = &out;
	sink.address = item.item;
	state->owner = dotted_class ( *state, part, loader::dex_u32 ( part, class_def ( part, item.def ) ) );
	print_class_line ( *state, sink, part, item.def );
	sink.indent++;
	print_method ( image, file, item.part, item.method, item.access, sink );
	sink.indent--;
	java::sink_line ( sink, L"}", syntax::PLAIN, item.item );
	delete state;

}

void decompiler::dalvik::decompile_class ( const loader::dex_image& image, const loader::binary& file, uint32_t part, uint32_t def, result& out ) {

	dex_counts counts;

	print_class ( image, file, part, def, out, counts );

}

bool decompiler::dalvik::decompile ( const analysis::database& db, uint64_t function, result& out ) {

	double started = base::seconds ( );
	const loader::binary* file = db.file;
	const loader::dex_image* image = file ? file->dex : nullptr;
	uint32_t part = 0;
	uint32_t def = 0;

	if ( !image ) {

		decompile_note ( out, L"// This image has no dex code to decompile.", function );
		out.ok = true;
		out.seconds = base::seconds ( ) - started;

		return true;

	}

	if ( key_class ( function, part, def ) && part < image->parts.size ( ) && def < image->parts [ part ].class_count )
		decompile_class ( *image, *file, part, def, out );
	else {

		int32_t method = loader::dex_method_index ( *image, function );

		if ( method < 0 )
			decompile_note ( out, L"// No Dalvik method starts here.", function );
		else
			decompile_method ( *image, *file, method, out );

	}

	out.ok = true;
	out.seconds = base::seconds ( ) - started;

	return true;

}
