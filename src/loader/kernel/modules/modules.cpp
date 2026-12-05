#include "loader/kernel/modules/modules.h"
#include "base/strings/strings.h"

bool loader::read_modinfo ( const uint8_t* data, uint64_t size, module_info& out ) {

	out = module_info ( );

	uint64_t at = 0;
	wchar_t key [ 64 ];
	wchar_t value [ 512 ];

	while ( at < size ) {

		if ( !data [ at ] ) {

			at++;

			continue;

		}

		int32_t k = 0;
		int32_t v = 0;
		bool in_value = false;

		for ( ; at < size && data [ at ]; at++ ) {

			wchar_t c = static_cast < wchar_t > ( data [ at ] );

			if ( !in_value && c == L'=' )
				in_value = true;
			else if ( !in_value && k < 63 )
				key [ k++ ] = c;
			else if ( in_value && v < 511 )
				value [ v++ ] = c;

		}

		while ( v > 0 && value [ v - 1 ] == L' ' )
			v--;

		key [ k ] = 0;
		value [ v ] = 0;

		if ( !in_value )
			continue;

		out.found = true;

		if ( base::same_text ( key, L"name" ) )
			out.name.set ( value );
		else if ( base::same_text ( key, L"description" ) )
			out.description.set ( value );
		else if ( base::same_text ( key, L"license" ) )
			out.license.set ( value );
		else if ( base::same_text ( key, L"author" ) && out.author.empty ( ) )
			out.author.set ( value );
		else if ( base::same_text ( key, L"depends" ) )
			out.depends.set ( value );
		else if ( base::same_text ( key, L"vermagic" ) )
			out.vermagic.set ( value );
		else if ( base::same_text ( key, L"version" ) )
			out.version.set ( value );
		else if ( base::same_text ( key, L"alias" ) )
			out.aliases++;
		else if ( base::same_text ( key, L"parm" ) )
			out.parameters++;

	}

	return out.found;

}

int32_t loader::module_exports ( binary& file ) {

	int32_t added = 0;

	for ( const symbol& label : file.labels ) {

		const wchar_t* text = label.name.get ( );

		if ( !base::starts_with ( text, base::text_length ( text ), L"__ksymtab_" ) )
			continue;

		const wchar_t* wanted = text + 10;
		const symbol* target = nullptr;

		for ( const symbol& item : file.functions ) {

			if ( base::same_text ( item.name.get ( ), wanted ) ) {

				target = &item;

				break;

			}

		}

		for ( int32_t i = 0; !target && i < file.labels.count ( ); i++ ) {

			if ( base::same_text ( file.labels [ static_cast < size_t > ( i ) ].name.get ( ), wanted ) )
				target = &file.labels [ static_cast < size_t > ( i ) ];

		}

		if ( !target )
			continue;

		exported& made = file.exports.emplace ( );

		made.name.set ( wanted );
		made.address = target->address;
		added++;

	}

	return added;

}

void loader::module_details ( binary& file ) {

	for ( const section& item : file.sections ) {

		if ( !base::same_text ( item.name, L".modinfo" ) || !item.raw || item.offset >= file.size )
			continue;

		module_info info;

		if ( !read_modinfo ( file.data + item.offset, base::min ( item.raw, file.size - item.offset ), info ) )
			return;

		base::writer line;

		line.add ( L"Linux kernel module" );

		if ( !info.name.empty ( ) )
			line.add ( L" " ).add ( info.name.get ( ) );

		if ( !info.version.empty ( ) )
			line.add ( L" " ).add ( info.version.get ( ) );

		if ( !info.description.empty ( ) )
			line.add ( L": " ).add ( info.description.get ( ) );

		line.add ( L"." );
		file.notes.push ( base::text ( line.text ( ) ) );

		line.clear ( );

		if ( !info.license.empty ( ) )
			line.add ( L"License " ).add ( info.license.get ( ) );

		if ( !info.author.empty ( ) )
			line.add ( line.text ( ) [ 0 ] ? L", by " : L"By " ).add ( info.author.get ( ) );

		line.add ( line.text ( ) [ 0 ] ? L", " : L"" ).add ( info.depends.empty ( ) ? L"no dependencies" : L"depends on " ).add ( info.depends.empty ( ) ? L"" : info.depends.get ( ) );

		if ( info.aliases )
			line.add ( L", " ).number ( info.aliases ).add ( info.aliases == 1 ? L" device alias" : L" device aliases" );

		if ( info.parameters )
			line.add ( L", " ).number ( info.parameters ).add ( info.parameters == 1 ? L" parameter" : L" parameters" );

		line.add ( L"." );
		file.notes.push ( base::text ( line.text ( ) ) );

		if ( !info.vermagic.empty ( ) )
			file.notes.push ( base::text ( base::writer ( ).add ( L"Built for kernel " ).add ( info.vermagic.get ( ) ).add ( L"." ).text ( ) ) );

		int32_t exports = module_exports ( file );

		if ( exports )
			file.notes.push ( base::text ( base::writer ( ).add ( L"Exports " ).number ( exports ).add ( exports == 1 ? L" symbol to other modules." : L" symbols to other modules." ).text ( ) ) );

		return;

	}

}