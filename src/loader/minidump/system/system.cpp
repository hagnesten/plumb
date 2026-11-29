#include "loader/minidump/system/system.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"

loader::machine loader::minidump_machine ( uint16_t architecture ) {

	switch ( architecture ) {

		case 0:
			return machine::X86;

		case 5:
			return machine::ARM;

		case 9:
			return machine::X64;

		case 12:
			return machine::ARM64;

		default:
			return machine::UNKNOWN;

	}

}

void loader::minidump_read_system ( const minidump_reader& r, binary& file, crash_image& image ) {

	const minidump_stream* stream = r.find ( minidump_system_info );

	if ( !stream || stream->size < 32 )
		return;

	uint64_t at = stream->at;

	file.arch = minidump_machine ( r.u16 ( at ) );
	image.processors = r.u8 ( at + 6 );
	image.os_major = r.u32 ( at + 8 );
	image.os_minor = r.u32 ( at + 12 );
	image.os_build = r.u32 ( at + 16 );

}

void loader::minidump_read_misc ( const minidump_reader& r, crash_image& image ) {

	const minidump_stream* stream = r.find ( minidump_misc_info );

	if ( !stream || stream->size < 24 )
		return;

	uint64_t at = stream->at;
	uint32_t length = base::min ( r.u32 ( at ), stream->size );
	uint32_t flags = r.u32 ( at + 4 );

	if ( flags & 1 )
		image.process_id = r.u32 ( at + 8 );

	if ( flags & 2 )
		image.created = r.u32 ( at + 12 );

	if ( ( flags & 0x100 ) && length >= 832 ) {

		wchar_t buffer [ 261 ];
		int32_t k = 0;

		for ( ; k < 260; k++ ) {

			wchar_t c = static_cast < wchar_t > ( r.u16 ( at + 232 + static_cast < uint64_t > ( k ) * 2 ) );

			if ( !c )
				break;

			buffer [ k ] = c;

		}

		buffer [ k ] = 0;
		image.build.set ( buffer );

	}

}

void loader::minidump_read_handles ( const minidump_reader& r, crash_image& image, base::writer& summary ) {

	const minidump_stream* stream = r.find ( minidump_handle_data );

	if ( !stream || stream->size < 16 )
		return;

	uint64_t at = stream->at;
	uint32_t header = r.u32 ( at );
	uint32_t step = r.u32 ( at + 4 );
	uint32_t count = r.u32 ( at + 8 );

	if ( header < 16 || step < 32 )
		return;

	base::list < minidump_handle_kind > kinds;

	for ( uint32_t i = 0; i < count && i < 0x100000; i++ ) {

		uint64_t item = at + header + static_cast < uint64_t > ( i ) * step;

		if ( item + 32 > at + stream->size )
			break;

		base::text name;

		if ( !r.text ( r.u32 ( item + 8 ), name ) || name.empty ( ) )
			name.set ( L"Unknown" );

		image.handle_count++;

		bool found = false;

		for ( minidump_handle_kind& existing : kinds ) {

			if ( base::same_text ( existing.name.get ( ), name.get ( ) ) ) {

				existing.count++;
				found = true;

				break;

			}

		}

		if ( !found ) {

			minidump_handle_kind& made = kinds.emplace ( );

			made.name = name;
			made.count = 1;

		}

	}

	if ( !image.handle_count )
		return;

	base::sort ( kinds.data ( ), kinds.count ( ), [ ] ( const minidump_handle_kind& a, const minidump_handle_kind& b ) { return a.count > b.count; } );

	summary.add ( L"Handles: " ).number ( image.handle_count );

	for ( int32_t i = 0; i < kinds.count ( ) && i < 6; i++ ) {

		const minidump_handle_kind& item = kinds [ static_cast < size_t > ( i ) ];

		summary.add ( i ? L", " : L" (" ).add ( item.name.get ( ) ).add ( L" " ).number ( item.count );

	}

	summary.add ( kinds.count ( ) > 6 ? L", ...)." : L")." );

}

void loader::minidump_read_comments ( const minidump_reader& r, crash_image& image ) {

	for ( const minidump_stream& stream : r.streams ) {

		if ( ( stream.type != minidump_comment_a && stream.type != minidump_comment_w ) || !stream.size || !r.fits ( stream.at, stream.size ) )
			continue;

		bool wide = stream.type == minidump_comment_w;
		uint32_t units = wide ? stream.size / 2 : stream.size;
		base::list < wchar_t > chars;

		for ( uint32_t i = 0; i < units && i < 1000; i++ ) {

			wchar_t c = wide ? static_cast < wchar_t > ( r.u16 ( stream.at + static_cast < uint64_t > ( i ) * 2 ) ) : static_cast < wchar_t > ( r.u8 ( stream.at + i ) );

			if ( !c )
				break;

			chars.push ( c == L'\r' || c == L'\n' || c == L'\t' ? L' ' : c );

		}

		chars.push ( 0 );

		if ( chars.count ( ) > 1 )
			image.comments.emplace ( ).set ( chars.data ( ) );

	}

}
