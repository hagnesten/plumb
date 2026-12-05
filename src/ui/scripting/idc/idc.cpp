#include "ui/scripting/idc/idc.h"
#include "ui/scripting/bridge/bridge.h"
#include "ui/core/app/app.h"
#include "base/clock/clock.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void ui::idc_bridge::print ( const wchar_t* text, int32_t length ) {

	for ( int32_t i = 0; i < length; i++ ) {

		if ( text [ i ] == L'\n' ) {

			flush ( );

			continue;

		}

		pending.push ( text [ i ] );

	}

}

void ui::idc_bridge::flush ( ) {

	pending.push ( 0 );
	owner->script_print ( pending.data ( ) );
	pending.clear ( );

}

bool ui::idc_bridge::ready ( ) {

	return owner->file.loaded ( );

}

idc::value ui::idc_bridge::from_script ( script::value item, int32_t depth ) {

	if ( item.type == script::kind::NUMBER )
		return idc::make_long ( item.number );

	if ( item.type == script::kind::TEXT )
		return idc::make_text ( values->text_of ( item ), values->text_length ( item ) );

	if ( item.type != script::kind::LIST || depth > 16 )
		return idc::make_empty ( );

	idc::value made = idc::make_object ( -1 );
	int32_t count = values->list_count ( item );

	made.object->attributes.reserve ( static_cast < size_t > ( count ) );

	for ( int32_t i = 0; i < count; i++ ) {

		idc::attribute& entry = made.object->attributes.emplace ( );

		entry.key = idc::make_long ( i );
		entry.item = from_script ( values->list_item ( item, i ), depth + 1 );

	}

	return made;

}

bool ui::idc_bridge::invoke ( const wchar_t* name, const idc::value* args, int32_t count, idc::value& result, base::writer& reason ) {

	if ( ++uses > 4096 ) {

		delete values;
		values = new script::engine ( );
		uses = 0;

	}

	base::list < script::value > converted;

	for ( int32_t i = 0; i < count; i++ ) {

		const idc::value& item = args [ i ];
		script::value made;

		if ( item.is_long ( ) ) {

			made.type = script::kind::NUMBER;
			made.number = item.number;

		} else if ( item.is_real ( ) ) {

			made.type = script::kind::NUMBER;
			made.number = base::extended_clamp_long ( item.real );

		} else if ( item.is_text ( ) )
			made = values->text ( item.chars ( ), item.length ( ) );

		converted.push ( made );

	}

	script::value answer;

	values->error = script::problem ( );

	bool known = owner->script_call ( *values, name, converted.data ( ), count, answer );

	if ( values->error.set ) {

		reason.add ( values->error.message );

		return false;

	}

	if ( !known ) {

		reason.add ( L"Plumb has no function called " ).add ( name ).add ( L"." );

		return false;

	}

	result = from_script ( answer, 0 );

	return true;

}

bool ui::idc_bridge::read_file ( const wchar_t* path, const wchar_t* from, base::list < wchar_t >& source, base::writer& resolved ) {

	script_bridge files;

	files.owner = owner;

	return files.read_file ( path, from, source, resolved );

}

bool ui::app::run_idc_text ( const wchar_t* source, const wchar_t* label, base::list < wchar_t >* capture ) {

	idc::engine* engine = new idc::engine ( );
	idc_bridge bridge;
	double started = base::seconds ( );
	const wchar_t* shown = label;

	for ( const wchar_t* c = label; *c; c++ ) {

		if ( *c == L'\\' || *c == L'/' )
			shown = c + 1;

	}

	bridge.owner = this;
	bridge.values = new script::engine ( );
	script_capture = capture;
	script_touched = false;
	script_lines = 0;
	engine->jit_enabled = script_jit;

	bool ok = engine->load ( source, label, bridge ) && engine->run ( bridge );

	if ( !bridge.pending.empty ( ) )
		bridge.flush ( );

	if ( !ok ) {

		const idc::problem& error = engine->error;
		const wchar_t* where = error.file [ 0 ] ? error.file : label;
		const wchar_t* short_where = where;

		for ( const wchar_t* c = where; *c; c++ ) {

			if ( *c == L'\\' || *c == L'/' )
				short_where = c + 1;

		}

		base::writer line;

		line.add ( short_where );

		if ( error.line )
			line.add ( L"(" ).number ( error.line ).add ( L"," ).number ( error.column ).add ( L")" );

		line.add ( L": " ).add ( error.message );
		log ( log_kind::FAIL, line.text ( ) );

		if ( capture ) {

			for ( const wchar_t* c = line.text ( ); *c; c++ )
				capture->push ( *c );

			capture->push ( L'\n' );

		}

	} else
		log ( log_kind::GOOD, base::writer ( ).add ( L"Ran " ).add ( shown ).add ( engine->jit_used ? L" (JIT)" : L" (interpreted)" ).add ( L" in " ).fixed ( ( base::seconds ( ) - started ) * 1000.0, 1 ).add ( L" ms." ).text ( ) );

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
	delete bridge.values;

	return ok;

}