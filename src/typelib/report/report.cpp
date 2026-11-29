#include "typelib/report/report.h"

void typelib::report::add ( int32_t file, int32_t line, const char* first, const char* second, const char* third ) {

	total++;

	if ( problems.count ( ) >= limit )
		return;

	problem& item = problems.emplace ( );
	int32_t length = 0;

	item.file = file;
	item.line = line;

	const char* parts [ 3 ] = { first, second, third };

	for ( const char* part : parts ) {

		for ( ; part && *part && length < 199; part++ )
			item.message [ length++ ] = *part;

	}

	item.message [ length ] = 0;

}

const wchar_t* typelib::report::file_name ( int32_t file ) const {

	if ( file < 0 || file >= files.count ( ) )
		return L"<input>";

	return files [ static_cast < size_t > ( file ) ].get ( );

}

void typelib::report::format ( int32_t index, base::writer& out ) const {

	if ( index < 0 || index >= problems.count ( ) )
		return;

	const problem& item = problems [ static_cast < size_t > ( index ) ];

	out.add ( file_name ( item.file ) ).add ( L":" ).number ( item.line ).add ( L": " ).add ( item.message );

}

void typelib::report::clear ( ) {

	problems.clear ( );
	files.clear ( );
	total = 0;

}
