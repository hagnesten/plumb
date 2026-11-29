#include "decompiler/java/sink/sink.h"
#include "base/strings/strings.h"

void decompiler::java::sink_begin ( text_sink& sink, uint64_t address ) {

	if ( sink.open )
		sink_end ( sink );

	sink.current = line ( );
	sink.current.text = sink.out->text.count ( );
	sink.current.first_span = sink.out->spans.count ( );
	sink.current.indent = sink.indent;
	sink.current.address = address ? address : sink.address;
	sink.open = true;

}

void decompiler::java::sink_put ( text_sink& sink, const wchar_t* text, syntax kind, uint64_t target ) {

	if ( !sink.open )
		sink_begin ( sink, sink.address );

	int32_t start = sink.out->text.count ( );

	for ( int32_t i = 0; text && text [ i ] && sink.out->text.count ( ) - sink.current.text < 1800; i++ )
		sink.out->text.push ( text [ i ] );

	int32_t length = sink.out->text.count ( ) - start;

	if ( length <= 0 || kind == syntax::PLAIN )
		return;

	span made;

	made.start = start;
	made.length = length;
	made.kind = kind;
	made.target = target;
	sink.out->spans.push ( made );

}

void decompiler::java::sink_char ( text_sink& sink, wchar_t value, syntax kind ) {

	wchar_t text [ 2 ] = { value, 0 };

	sink_put ( sink, text, kind );

}

void decompiler::java::sink_end ( text_sink& sink ) {

	if ( !sink.open )
		return;

	sink.current.length = sink.out->text.count ( ) - sink.current.text;
	sink.current.span_count = sink.out->spans.count ( ) - sink.current.first_span;
	sink.out->lines.push ( sink.current );
	sink.open = false;

}

void decompiler::java::sink_line ( text_sink& sink, const wchar_t* text, syntax kind, uint64_t address ) {

	sink_begin ( sink, address );
	sink_put ( sink, text, kind );
	sink_end ( sink );

}

void decompiler::java::sink_blank ( text_sink& sink, uint64_t address ) {

	sink_begin ( sink, address );
	sink_end ( sink );

}

bool decompiler::java::sink_empty_line ( const text_sink& sink ) {

	return !sink.out->lines.empty ( ) && sink.out->lines.back ( ).length == 0;

}

void decompiler::java::note_import ( text_sink& sink, const wchar_t* name ) {

	if ( !sink.imports || !name || !name [ 0 ] )
		return;

	for ( const base::text& have : *sink.imports ) {

		if ( base::same_text ( have.get ( ), name ) )
			return;

	}

	sink.imports->push ( base::text ( name ) );

}

void decompiler::java::put_integer ( base::writer& out, int64_t value ) {

	if ( value >= 0 ) {

		out.number ( value );

		return;

	}

	if ( value == -9223372036854775807ll - 1 ) {

		out.add ( L"-9223372036854775808" );

		return;

	}

	out.add ( L'-' ).number ( -value );

}

void decompiler::java::flatten_result ( const result& code, base::list < wchar_t >& out ) {

	out.clear ( );

	for ( const line& item : code.lines ) {

		for ( int32_t k = 0; k < item.indent; k++ )
			out.push ( L'\t' );

		for ( int32_t k = 0; k < item.length; k++ )
			out.push ( code.text [ static_cast < size_t > ( item.text + k ) ] );

		out.push ( L'\n' );

	}

	out.push ( 0 );

}

void decompiler::java::append_result ( result& out, const result& part, int32_t indent ) {

	int32_t text_base = out.text.count ( );
	int32_t span_base = out.spans.count ( );

	for ( wchar_t c : part.text )
		out.text.push ( c );

	for ( span item : part.spans ) {

		item.start += text_base;
		out.spans.push ( item );

	}

	for ( line item : part.lines ) {

		item.text += text_base;
		item.first_span += span_base;
		item.indent += indent;
		out.lines.push ( item );

	}

	out.instructions += part.instructions;
	out.blocks += part.blocks;
	out.gotos += part.gotos;
	out.locals += part.locals;

}
