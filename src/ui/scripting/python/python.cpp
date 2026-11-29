#include "ui/scripting/python/python.h"
#include "ui/core/app/app.h"
#include "base/clock/clock.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void ui::python_bridge::print ( const wchar_t* text, int32_t length ) {

	for ( int32_t i = 0; i < length; i++ ) {

		if ( text [ i ] == L'\n' ) {

			flush ( );

			continue;

		}

		pending.push ( text [ i ] );

	}

}

void ui::python_bridge::flush ( ) {

	pending.push ( 0 );
	owner->script_print ( pending.data ( ) );
	pending.clear ( );

}

bool ui::python_bridge::forward ( const wchar_t* name, const script::value* args, int32_t count, script::value& result, bool& known ) {

	values->error = script::problem ( );
	reason [ 0 ] = 0;
	result = script::value ( );
	known = owner->script_call ( *values, name, args, count, result );

	if ( values->error.set ) {

		base::copy_text ( values->error.message, reason, 300 );

		return false;

	}

	return known;

}

bool ui::python_bridge::forward_numbers ( const wchar_t* name, const int64_t* numbers, int32_t count, script::value& result ) {

	script::value args [ 4 ];
	bool known = false;

	for ( int32_t i = 0; i < count && i < 4; i++ ) {

		args [ i ].type = script::kind::NUMBER;
		args [ i ].number = numbers [ i ];

	}

	return forward ( name, args, count, result, known );

}

bool ui::python_bridge::text_result ( script::value item, base::list < wchar_t >& out ) {

	out.clear ( );

	if ( item.type != script::kind::TEXT )
		return item.type == script::kind::NONE;

	const wchar_t* chars = values->text_of ( item );
	int32_t length = values->text_length ( item );

	for ( int32_t i = 0; i < length; i++ )
		out.push ( chars [ i ] );

	return true;

}

bool ui::python_bridge::number_list ( script::value item, base::list < uint64_t >& out ) {

	out.clear ( );

	if ( item.type != script::kind::LIST )
		return false;

	int32_t count = values->list_count ( item );

	for ( int32_t i = 0; i < count; i++ ) {

		script::value element = values->list_item ( item, i );

		if ( element.type == script::kind::NUMBER )
			out.push ( static_cast < uint64_t > ( element.number ) );

	}

	return true;

}

bool ui::python_bridge::disassemble ( uint64_t address, int32_t count, base::list < wchar_t >& out ) {

	int64_t numbers [ 2 ] = { static_cast < int64_t > ( address ), count };
	script::value result;

	return forward_numbers ( L"disassemble", numbers, 2, result ) && text_result ( result, out );

}

bool ui::python_bridge::decompile ( uint64_t address, base::list < wchar_t >& out ) {

	int64_t numbers [ 1 ] = { static_cast < int64_t > ( address ) };
	script::value result;

	return forward_numbers ( L"decompile", numbers, 1, result ) && text_result ( result, out );

}

bool ui::python_bridge::functions ( base::list < uint64_t >& out ) {

	script::value result;

	return forward_numbers ( L"functions", nullptr, 0, result ) && number_list ( result, out );

}

bool ui::python_bridge::name ( uint64_t address, base::list < wchar_t >& out ) {

	int64_t numbers [ 1 ] = { static_cast < int64_t > ( address ) };
	script::value result;

	return forward_numbers ( L"name", numbers, 1, result ) && text_result ( result, out );

}

bool ui::python_bridge::set_name ( uint64_t address, const wchar_t* name ) {

	script::value args [ 2 ];
	script::value result;
	bool known = false;

	args [ 0 ].type = script::kind::NUMBER;
	args [ 0 ].number = static_cast < int64_t > ( address );
	args [ 1 ] = values->text ( name );

	return forward ( L"set_name", args, 2, result, known ) && ( result.type != script::kind::NUMBER || result.number != 0 );

}

bool ui::python_bridge::read_bytes ( uint64_t address, int32_t size, base::list < uint8_t >& out ) {

	int64_t numbers [ 2 ] = { static_cast < int64_t > ( address ), size };
	script::value result;
	base::list < uint64_t > got;

	out.clear ( );

	if ( !forward_numbers ( L"bytes", numbers, 2, result ) || !number_list ( result, got ) )
		return false;

	for ( uint64_t item : got )
		out.push ( static_cast < uint8_t > ( item ) );

	return true;

}

bool ui::python_bridge::refs_to ( uint64_t address, base::list < uint64_t >& out ) {

	int64_t numbers [ 1 ] = { static_cast < int64_t > ( address ) };
	script::value result;

	return forward_numbers ( L"refs_to", numbers, 1, result ) && number_list ( result, out );

}

bool ui::python_bridge::refs_from ( uint64_t address, base::list < uint64_t >& out ) {

	int64_t numbers [ 1 ] = { static_cast < int64_t > ( address ) };
	script::value result;

	return forward_numbers ( L"refs_from", numbers, 1, result ) && number_list ( result, out );

}

bool ui::python_bridge::here ( uint64_t& out ) {

	script::value result;

	if ( !forward_numbers ( L"here", nullptr, 0, result ) || result.type != script::kind::NUMBER )
		return false;

	out = static_cast < uint64_t > ( result.number );

	return true;

}

script::value ui::python_bridge::to_script ( python::interpreter& engine, const python::value& item, int32_t depth ) {

	script::value made;

	if ( item.tag == python::kind::BOOL || item.tag == python::kind::INT ) {

		made.type = script::kind::NUMBER;
		made.number = item.number;

		return made;

	}

	if ( item.tag == python::kind::FLOAT ) {

		made.type = script::kind::NUMBER;
		made.number = static_cast < int64_t > ( item.decimal );

		return made;

	}

	if ( item.tag != python::kind::OBJECT || depth > 16 )
		return made;

	if ( item.is ( python::shape::STR ) ) {

		const python::str_object* text = static_cast < const python::str_object* > ( item.item );

		return values->text ( text->text ( ), text->size ( ) );

	}

	if ( item.is ( python::shape::BIG ) ) {

		int64_t number = 0;

		if ( engine.integer_of ( item, number ) ) {

			made.type = script::kind::NUMBER;
			made.number = number;

		}

		return made;

	}

	if ( item.is ( python::shape::BYTES ) ) {

		const python::bytes_object* bytes = static_cast < const python::bytes_object* > ( item.item );

		made = values->list ( );

		for ( uint8_t byte : bytes->data ) {

			script::value element;

			element.type = script::kind::NUMBER;
			element.number = byte;
			values->push ( made, element );

		}

		return made;

	}

	if ( item.is ( python::shape::LIST ) || item.is ( python::shape::TUPLE ) ) {

		const python::sequence_object* sequence = static_cast < const python::sequence_object* > ( item.item );

		made = values->list ( );

		for ( const python::value& element : sequence->items )
			values->push ( made, to_script ( engine, element, depth + 1 ) );

		return made;

	}

	return made;

}

python::value ui::python_bridge::from_script ( python::interpreter& engine, script::value item, int32_t depth ) {

	if ( item.type == script::kind::NUMBER )
		return engine.make_int ( item.number );

	if ( item.type == script::kind::TEXT )
		return engine.make_str ( values->text_of ( item ), values->text_length ( item ) );

	if ( item.type != script::kind::LIST || depth > 16 )
		return python::value::none ( );

	python::value made = engine.make_list ( );
	int32_t count = values->list_count ( item );

	for ( int32_t i = 0; i < count; i++ )
		engine.push_item ( made, from_script ( engine, values->list_item ( item, i ), depth + 1 ) );

	return made;

}

bool ui::python_bridge::call ( python::interpreter& owner_engine, const wchar_t* name, const python::value* args, int32_t count, python::value& result, bool& known ) {

	base::list < script::value > converted;

	for ( int32_t i = 0; i < count; i++ )
		converted.push ( to_script ( owner_engine, args [ i ], 0 ) );

	script::value answer;

	known = false;

	if ( !forward ( name, converted.data ( ), count, answer, known ) )
		return false;

	result = from_script ( owner_engine, answer, 0 );

	return true;

}

const wchar_t* ui::python_bridge::failure ( ) {

	return reason [ 0 ] ? reason : nullptr;

}

bool ui::app::run_python_text ( const wchar_t* source, const wchar_t* label, base::list < wchar_t >* capture ) {

	python::interpreter* engine = new python::interpreter ( );
	script::engine* values = new script::engine ( );
	python_bridge bridge;
	double started = base::seconds ( );
	const wchar_t* shown = label;

	for ( const wchar_t* c = label; *c; c++ ) {

		if ( *c == L'\\' || *c == L'/' )
			shown = c + 1;

	}

	python::mode fallback = python_aot ? python::mode::AOT : ( python_jit ? python::mode::JIT : python::mode::INTERPRET );

	bridge.owner = this;
	bridge.values = values;
	script_capture = capture;
	script_touched = false;
	script_lines = 0;
	engine->select_mode ( python_mode_of ( source, fallback ) );

	bool ok = engine->load ( source ) && engine->run ( bridge );

	if ( !bridge.pending.empty ( ) )
		bridge.flush ( );

	if ( !ok ) {

		base::writer line;

		line.add ( shown );

		if ( engine->error.line )
			line.add ( L"(" ).number ( engine->error.line ).add ( L")" );

		line.add ( L": " ).add ( engine->error.message );
		log ( log_kind::FAIL, line.text ( ) );

		if ( capture ) {

			for ( const wchar_t* c = line.text ( ); *c; c++ )
				capture->push ( *c );

			capture->push ( L'\n' );

		}

	} else {

		const wchar_t* modes [ 3 ] = { L"interpreted", L"JIT", L"AOT" };

		log ( log_kind::GOOD, base::writer ( ).add ( L"Ran " ).add ( shown ).add ( L" (" ).add ( modes [ static_cast < int32_t > ( engine->current_mode ( ) ) ] ).add ( L") in " ).fixed ( ( base::seconds ( ) - started ) * 1000.0, 1 ).add ( L" ms." ).text ( ) );

	}

	if ( script_touched ) {

		names_revision++;
		annotation_revision++;
		code_cache.clear ( );
		refresh_filter ( panel::FUNCTIONS );
		refresh_filter ( panel::NOTES );
		refresh_filter ( panel::STRUCTS );
		changed ( );

	}

	script_capture = nullptr;
	delete engine;
	delete values;

	return ok;

}

python::mode ui::python_mode_of ( const wchar_t* source, python::mode fallback ) {

	const wchar_t* at = source;

	for ( int32_t line = 0; line < 3 && *at; line++ ) {

		while ( *at == L' ' || *at == L'\t' )
			at++;

		if ( *at == L'#' ) {

			const wchar_t* end = at;

			while ( *end && *end != L'\n' )
				end++;

			for ( const wchar_t* p = at; p < end; p++ ) {

				if ( base::starts_with ( p, static_cast < int32_t > ( end - p ), L"plumb:" ) ) {

					const wchar_t* word = p + 6;

					while ( *word == L' ' )
						word++;

					int32_t room = static_cast < int32_t > ( end - word );

					if ( base::starts_with ( word, room, L"aot" ) )
						return python::mode::AOT;

					if ( base::starts_with ( word, room, L"jit" ) )
						return python::mode::JIT;

					if ( base::starts_with ( word, room, L"interpret" ) )
						return python::mode::INTERPRET;

				}

			}

		}

		while ( *at && *at != L'\n' )
			at++;

		if ( *at )
			at++;

	}

	return fallback;

}
