#include "loader/crash/testing/testing.h"
#include "base/strings/strings.h"

void loader::crash_bytes::u8 ( uint64_t value ) {

	bytes.push ( static_cast < uint8_t > ( value ) );

}

void loader::crash_bytes::u16 ( uint64_t value ) {

	for ( int32_t i = 0; i < 2; i++ )
		bytes.push ( static_cast < uint8_t > ( value >> ( ( big ? 1 - i : i ) * 8 ) ) );

}

void loader::crash_bytes::u32 ( uint64_t value ) {

	for ( int32_t i = 0; i < 4; i++ )
		bytes.push ( static_cast < uint8_t > ( value >> ( ( big ? 3 - i : i ) * 8 ) ) );

}

void loader::crash_bytes::u64 ( uint64_t value ) {

	for ( int32_t i = 0; i < 8; i++ )
		bytes.push ( static_cast < uint8_t > ( value >> ( ( big ? 7 - i : i ) * 8 ) ) );

}

void loader::crash_bytes::zeros ( uint64_t count ) {

	for ( uint64_t i = 0; i < count; i++ )
		bytes.push ( 0 );

}

void loader::crash_bytes::align ( uint64_t unit ) {

	while ( bytes.size ( ) % unit )
		bytes.push ( 0 );

}

void loader::crash_bytes::ascii ( const char* text, bool terminate ) {

	for ( ; text && *text; text++ )
		bytes.push ( static_cast < uint8_t > ( *text ) );

	if ( terminate )
		bytes.push ( 0 );

}

void loader::crash_bytes::utf16 ( const wchar_t* text ) {

	for ( ; text && *text; text++ )
		u16 ( static_cast < uint16_t > ( *text ) );

}

void loader::crash_bytes::put32 ( uint64_t at, uint32_t value ) {

	for ( int32_t i = 0; i < 4 && at + static_cast < uint64_t > ( i ) < bytes.size ( ); i++ )
		bytes [ static_cast < size_t > ( at + static_cast < uint64_t > ( i ) ) ] = static_cast < uint8_t > ( value >> ( ( big ? 3 - i : i ) * 8 ) );

}

void loader::crash_bytes::put64 ( uint64_t at, uint64_t value ) {

	for ( int32_t i = 0; i < 8 && at + static_cast < uint64_t > ( i ) < bytes.size ( ); i++ )
		bytes [ static_cast < size_t > ( at + static_cast < uint64_t > ( i ) ) ] = static_cast < uint8_t > ( value >> ( ( big ? 7 - i : i ) * 8 ) );

}

void loader::crash_bytes::raw ( const uint8_t* data, uint64_t count ) {

	for ( uint64_t i = 0; i < count; i++ )
		bytes.push ( data [ i ] );

}

uint32_t loader::crash_bytes::at ( ) const {

	return static_cast < uint32_t > ( bytes.size ( ) );

}

void loader::crash_report::put ( const wchar_t* text ) {

	for ( ; out && text && *text && length < room - 1; text++ )
		out [ length++ ] = *text;

	if ( out && room > 0 )
		out [ length < room ? length : room - 1 ] = 0;

}

void loader::crash_report::check ( bool good, const wchar_t* what ) {

	if ( good ) {

		passed++;

		return;

	}

	failures++;
	put ( suite );
	put ( L" fail: " );
	put ( what );
	put ( L"\n" );

}

void loader::crash_report::finish ( ) {

	base::writer line;

	line.add ( suite ).add ( L" passed " ).number ( passed ).add ( L", failed " ).number ( failures );
	put ( line.text ( ) );

}

bool loader::crash_note_has ( const binary& file, const wchar_t* needle ) {

	for ( const base::text& item : file.notes ) {

		const wchar_t* text = item.get ( );

		for ( int32_t i = 0; text [ i ]; i++ ) {

			int32_t k = 0;

			while ( needle [ k ] && text [ i + k ] == needle [ k ] )
				k++;

			if ( !needle [ k ] )
				return true;

		}

	}

	return false;

}

bool loader::crash_has_function ( const binary& file, const wchar_t* name, uint64_t address ) {

	for ( const symbol& item : file.functions ) {

		if ( item.address == address && base::same_text ( item.name.get ( ), name ) )
			return true;

	}

	return false;

}

bool loader::crash_has_label ( const binary& file, const wchar_t* name, uint64_t address ) {

	const symbol* found = file.label_at ( address );

	return found && base::same_text ( found->name.get ( ), name );

}

int32_t loader::crash_section_named ( const binary& file, const wchar_t* name ) {

	for ( int32_t i = 0; i < file.sections.count ( ); i++ ) {

		if ( base::same_text ( file.sections [ static_cast < size_t > ( i ) ].name, name ) )
			return i;

	}

	return -1;

}

const loader::crash_register* loader::crash_register_named ( const crash_image& image, int32_t thread, const wchar_t* name ) {

	if ( thread < 0 || thread >= image.threads.count ( ) )
		return nullptr;

	const crash_thread& item = image.threads [ static_cast < size_t > ( thread ) ];

	for ( int32_t i = 0; i < item.count; i++ ) {

		const crash_register& value = image.registers [ static_cast < size_t > ( item.first + i ) ];

		if ( base::same_text ( value.name, name ) )
			return &value;

	}

	return nullptr;

}

void loader::crash_damage ( const crash_bytes& source, const wchar_t* label, crash_report& report ) {

	int32_t opened = 0;
	uint64_t seed = 0x9E3779B97F4A7C15ull;
	base::writer problem;

	for ( uint64_t cut = 0; cut < source.bytes.size ( ); cut += 1 + cut / 16 ) {

		binary file;

		problem.clear ( );

		if ( file.open_memory ( source.bytes.data ( ), cut ? cut : 1, label, problem ) )
			opened++;

		file.close ( );

	}

	for ( int32_t round = 0; round < 64; round++ ) {

		crash_bytes copy;

		copy.bytes = source.bytes;

		for ( int32_t flip = 0; flip < 8 && !copy.bytes.empty ( ); flip++ ) {

			seed ^= seed << 13;
			seed ^= seed >> 7;
			seed ^= seed << 17;
			copy.bytes [ static_cast < size_t > ( seed % copy.bytes.size ( ) ) ] = static_cast < uint8_t > ( seed >> 40 );

		}

		binary file;

		problem.clear ( );

		if ( file.open_memory ( copy.bytes.data ( ), copy.bytes.size ( ), label, problem ) )
			opened++;

		file.close ( );

	}

	report.check ( opened > 0, L"damaged copies load without crashing" );

}
