#ifdef PLUMB_HARNESS

#include "host/segmented/segmented.h"
#include "loader/dos/segments/segments.h"
#include "analysis/interrupts/interrupts.h"

bool host::segment_names::name ( uint64_t address, bool code, wchar_t* out, int32_t room ) {

	return code && file && loader::real_text ( *file, address, out, room ) > 0;

}

void host::segmented_listing::text ( const x86::instruction& ins, base::writer& line ) {

	wchar_t text [ 300 ];
	uint8_t vector = 0;

	x86::format_text ( ins, text, 300, &names, x86::ALWAYS_SIZE | x86::PLAIN_RIP | x86::SIGNED_IMM );
	line.add ( text );

	if ( analysis::interrupt_vector ( ins, vector ) ) {

		base::writer note;

		if ( analysis::interrupt_comment ( vector, analysis::interrupt_function ( history, count, vector ), note ) )
			line.add ( L"  ; " ).add ( note.text ( ) );

	}

	if ( ins.control != x86::flow::NONE ) {

		clear ( );

		return;

	}

	if ( count == 8 ) {

		for ( int32_t i = 1; i < 8; i++ )
			history [ i - 1 ] = history [ i ];

		count = 7;

	}

	history [ count++ ] = ins;

}

void host::segmented_listing::clear ( ) {

	count = 0;

}

void host::listing_address ( const loader::binary& file, uint64_t address, base::writer& line ) {

	wchar_t text [ 16 ];

	if ( file.code_bits == 16 && loader::real_text ( file, address, text, 16 ) > 0 )
		line.add ( text );
	else
		line.hex ( address );

	line.add ( L"|" );

}

#endif
