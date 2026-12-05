#ifdef PLUMB_HARNESS

#include "host/isa_lines/isa_lines.h"
#include "host/headless/capture.h"
#include "isa/matcher/matcher.h"
#include "isa/testing/testing.h"
#include "cpus/registry/registry.h"
#include "loader/firmware/options/options.h"
#include "base/files/files.h"
#include "base/utf8/utf8.h"

void host::isa_line ( const char* line, int32_t length, const wchar_t* arch, base::list < char >& out ) {

	char hex [ 256 ];
	int32_t used = 0;

	while ( used < length && used < 255 && line [ used ] != '|' ) {

		hex [ used ] = line [ used ];
		used++;

	}

	hex [ used ] = 0;

	uint8_t bytes [ 64 ];
	int32_t size = isa::parse_bytes ( hex, bytes, 64 );
	loader::binary file;
	base::writer problem;
	base::writer text;

	text.add ( L"" );

	if ( size > 0 && file.open_memory ( bytes, static_cast < uint64_t > ( size ), L"line", problem ) && loader::raw_arguments ( file, arch, L"0x1000", problem ) ) {

		const isa::description* cpu = cpus::described_for ( file );
		isa::instruction ins;
		wchar_t shown [ 200 ];

		if ( cpu && cpu->algebraic && cpu->variant && cpu->advance ) {

			base::writer joined;
			int32_t at = 0;
			uint8_t state = 0;

			while ( at < size ) {

				const isa::description* chosen = cpu->variant ( *cpu, state );

				if ( !isa::decode ( *chosen, bytes + at, static_cast < size_t > ( size - at ), 0x1000 + static_cast < uint64_t > ( at ), ins ) || !ins.length )
					break;

				isa::format_text ( ins, shown, 200 );

				if ( at )
					joined.add ( L"; " );

				joined.add ( shown );
				state = cpu->advance ( *chosen, ins, state );
				at += ins.length;

			}

			if ( at )
				text.number ( at ).add ( L"|" ).add ( joined.text ( ) );
			else
				text.add ( L"0|(bad)" );

		} else if ( cpu && isa::decode ( *cpu, bytes, static_cast < size_t > ( size ), 0x1000, ins ) ) {

			isa::format_text ( ins, shown, 200 );
			text.number ( ins.length ).add ( L"|" ).add ( shown );

		} else
			text.add ( L"0|(bad)" );

	} else
		text.add ( L"0|(bad)" );

	for ( int32_t i = 0; i < length; i++ )
		out.push ( line [ i ] );

	out.push ( '|' );

	char utf8 [ 600 ];
	int32_t written = base::utf8_from_wide ( text.text ( ), text.size ( ), utf8, 599 );

	for ( int32_t i = 0; i < written; i++ )
		out.push ( utf8 [ i ] );

	out.push ( '\n' );

}

bool host::isa_lines_mode ( ) {

	const wchar_t* source = argument ( L"--isa-lines" );
	const wchar_t* target = argument ( L"--out" );
	const wchar_t* arch = argument ( L"--arch" );

	if ( !source || !target || !arch )
		return false;

	base::list < char > input;
	base::list < char > out;

	if ( !files::read ( source, input ) )
		return true;

	int32_t start = 0;
	int32_t total = static_cast < int32_t > ( input.size ( ) );

	for ( int32_t i = 0; i <= total; i++ ) {

		if ( i < total && input [ static_cast < size_t > ( i ) ] != '\n' )
			continue;

		int32_t end = i;

		while ( end > start && ( input [ static_cast < size_t > ( end - 1 ) ] == '\r' ) )
			end--;

		if ( end > start )
			isa_line ( input.data ( ) + start, end - start, arch, out );

		start = i + 1;

	}

	write_text ( target, out );

	return true;

}

#endif