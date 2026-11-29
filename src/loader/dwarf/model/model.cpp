#include "loader/dwarf/model/model.h"

void loader::dwarf::result::clear ( ) {

	found = false;
	functions.clear ( );
	types.clear ( );
	globals.clear ( );
	lines.clear ( );
	files.clear ( );
	units.clear ( );
	spans.clear ( );
	problems.clear ( );
	entries = 0;

}

const loader::dwarf::line_row* loader::dwarf::find_line ( const result& data, uint64_t address ) {

	size_t low = 0;
	size_t high = data.lines.size ( );

	while ( low < high ) {

		size_t middle = low + ( high - low ) / 2;

		if ( data.lines [ middle ].address <= address )
			low = middle + 1;
		else
			high = middle;

	}

	if ( !low )
		return nullptr;

	const line_row& row = data.lines [ low - 1 ];

	return row.end_sequence ? nullptr : &row;

}

const loader::dwarf::function* loader::dwarf::find_function ( const result& data, uint64_t address ) {

	size_t low = 0;
	size_t high = data.spans.size ( );

	while ( low < high ) {

		size_t middle = low + ( high - low ) / 2;

		if ( data.spans [ middle ].start <= address )
			low = middle + 1;
		else
			high = middle;

	}

	for ( size_t back = 0; back < 8 && low > back; back++ ) {

		const function_span& span = data.spans [ low - 1 - back ];

		if ( address >= span.start && address < span.end && span.function >= 0 && static_cast < size_t > ( span.function ) < data.functions.size ( ) )
			return &data.functions [ static_cast < size_t > ( span.function ) ];

	}

	return nullptr;

}

const wchar_t* loader::dwarf::file_name ( const result& data, int32_t file ) {

	if ( file < 0 || file >= data.files.count ( ) )
		return L"";

	return data.files [ static_cast < size_t > ( file ) ].get ( );

}
