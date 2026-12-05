#include "loader/android/oat/oat.h"
#include "loader/android/methods/methods.h"
#include "loader/dexcontainer/dexcontainer.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"
#include "platform/files/files.h"

bool loader::oat_header ( const uint8_t* data, uint64_t size, uint64_t oat, oat_header_info& out ) {

	out = oat_header_info ( );

	if ( oat + 32 > size || data [ oat ] != 'o' || data [ oat + 1 ] != 'a' || data [ oat + 2 ] != 't' || data [ oat + 3 ] != '\n' || data [ oat + 7 ] )
		return false;

	for ( int32_t i = 4; i < 7; i++ ) {

		if ( data [ oat + i ] < '0' || data [ oat + i ] > '9' )
			return false;

		out.version = out.version * 10 + static_cast < uint32_t > ( data [ oat + i ] - '0' );

	}

	out.isa = static_cast < uint32_t > ( dex_raw ( data, size, oat + 12, 4 ) );
	out.dex_count = static_cast < uint32_t > ( dex_raw ( data, size, oat + 20, 4 ) );
	out.dex_files = static_cast < uint32_t > ( dex_raw ( data, size, oat + 24, 4 ) );
	out.executable = static_cast < uint32_t > ( dex_raw ( data, size, oat + 28, 4 ) );

	return out.dex_count && out.dex_count <= 4096 && out.dex_files >= 32 && oat + out.dex_files < size;

}

bool loader::oat_record ( const uint8_t* data, uint64_t size, uint64_t at, oat_dex_record& out ) {

	uint32_t length = static_cast < uint32_t > ( dex_raw ( data, size, at, 4 ) );

	if ( !length || length > 4096 || at + 16 + length > size )
		return false;

	wchar_t text [ 4100 ];

	for ( uint32_t k = 0; k < length; k++ ) {

		uint8_t c = data [ at + 4 + k ];

		if ( c < 0x20 || c > 0x7E )
			return false;

		text [ k ] = static_cast < wchar_t > ( c );

	}

	text [ length ] = 0;
	out.location.set ( text );
	out.checksum = static_cast < uint32_t > ( dex_raw ( data, size, at + 4 + length, 4 ) );
	out.dex_offset = static_cast < uint32_t > ( dex_raw ( data, size, at + 8 + length, 4 ) );
	out.class_offsets = static_cast < uint32_t > ( dex_raw ( data, size, at + 12 + length, 4 ) );
	out.fixed_end = at + 16 + length;

	return true;

}

bool loader::oat_records ( const uint8_t* data, uint64_t size, uint64_t oat, const oat_header_info& head, base::list < oat_dex_record >& out ) {

	out.clear ( );

	uint64_t at = oat + head.dex_files;

	for ( uint32_t i = 0; i < head.dex_count; i++ ) {

		oat_dex_record& made = out.emplace ( );

		if ( !oat_record ( data, size, at, made ) ) {

			out.pop ( );

			break;

		}

		if ( i + 1 == head.dex_count )
			break;

		bool found = false;

		for ( uint64_t extra = 0; extra <= 16 && !found; extra++ ) {

			oat_dex_record probe;
			uint64_t next = made.fixed_end + extra * 4;

			if ( oat_record ( data, size, next, probe ) && probe.location.size ( ) > 1 ) {

				at = next;
				found = true;

			}

		}

		if ( !found )
			break;

	}

	return !out.empty ( );

}

bool loader::oat_class_layout ( const uint8_t* data, uint64_t size, uint64_t klass, uint32_t methods, bool counted, uint64_t limit, base::list < uint32_t >& out ) {

	out.clear ( );

	for ( uint32_t i = 0; i < methods; i++ )
		out.push ( 0 );

	if ( klass + 4 > size )
		return false;

	int16_t status = static_cast < int16_t > ( dex_raw ( data, size, klass, 2 ) );
	uint32_t type = static_cast < uint32_t > ( dex_raw ( data, size, klass + 2, 2 ) );
	uint64_t at = klass + 4;

	if ( status < -3 || status > 15 || type > 2 )
		return false;

	if ( type == 2 )
		return true;

	if ( counted ) {

		if ( dex_raw ( data, size, at, 4 ) != methods )
			return false;

		at += 4;

	}

	uint64_t words = ( static_cast < uint64_t > ( methods ) + 31 ) / 32;
	uint64_t bitmap = 0;

	if ( type == 1 ) {

		uint64_t bytes = words * 4;

		if ( !counted ) {

			bytes = dex_raw ( data, size, at, 4 );
			at += 4;

			if ( bytes % 4 || bytes < words * 4 || bytes > words * 4 + 4 )
				return false;

		}

		bitmap = at;
		at += bytes;

	}

	int32_t compiled = 0;

	for ( uint32_t i = 0; i < methods; i++ ) {

		if ( type == 1 && !( ( dex_raw ( data, size, bitmap + ( i / 32 ) * 4, 4 ) >> ( i % 32 ) ) & 1 ) )
			continue;

		if ( at + 4 > size )
			return false;

		uint32_t code = static_cast < uint32_t > ( dex_raw ( data, size, at, 4 ) );

		at += 4;

		if ( code && ( code < 0x100 || code >= limit ) )
			return false;

		out [ i ] = code;
		compiled += code ? 1 : 0;

	}

	return type == 0 || compiled > 0;

}

bool loader::oat_class_code ( const uint8_t* data, uint64_t size, uint64_t klass, uint32_t methods, uint32_t version, uint64_t limit, base::list < uint32_t >& out ) {

	base::list < uint32_t > plain;
	base::list < uint32_t > counted;
	bool plain_ok = oat_class_layout ( data, size, klass, methods, false, limit, plain );
	bool counted_ok = oat_class_layout ( data, size, klass, methods, true, limit, counted );

	if ( counted_ok && ( !plain_ok || version >= 225 ) ) {

		out = base::move ( counted );

		return true;

	}

	if ( plain_ok ) {

		out = base::move ( plain );

		return true;

	}

	out.clear ( );

	return false;

}

int32_t loader::oat_collect ( const uint8_t* data, uint64_t size, uint64_t oat, uint64_t limit, const uint8_t* vdex, uint64_t vdex_size, base::list < oat_named >& out, oat_header_info& head, int32_t& dex_used ) {

	out.clear ( );
	dex_used = 0;

	base::list < oat_dex_record > records;
	base::list < dex_span > spans;
	base::writer kind;

	if ( !oat_header ( data, size, oat, head ) || !oat_records ( data, size, oat, head, records ) )
		return 0;

	if ( !vdex || !dex_vdex_spans ( vdex, vdex_size, spans, kind ) )
		return 0;

	bool arm = head.isa == 1 || head.isa == 3;

	for ( int32_t d = 0; d < records.count ( ) && d < spans.count ( ); d++ ) {

		const oat_dex_record& record = records [ static_cast < size_t > ( d ) ];
		const dex_span& span = spans [ static_cast < size_t > ( d ) ];
		dex_view dex;

		if ( !dex_view_open ( vdex + span.offset, span.extent, dex ) )
			continue;

		uint64_t table = oat + record.class_offsets;

		if ( !record.class_offsets || table + dex.classes * 4ull > size )
			continue;

		int32_t before = out.count ( );
		base::list < uint32_t > methods;
		base::list < uint32_t > code;

		for ( uint32_t c = 0; c < dex.classes; c++ ) {

			uint32_t klass = static_cast < uint32_t > ( dex_raw ( data, size, table + c * 4ull, 4 ) );

			if ( !klass || oat + klass >= size || !dex_view_class_methods ( dex, c, methods ) || methods.empty ( ) )
				continue;

			if ( !oat_class_code ( data, size, oat + klass, static_cast < uint32_t > ( methods.count ( ) ), head.version, limit, code ) )
				continue;

			for ( int32_t m = 0; m < methods.count ( ); m++ ) {

				uint32_t offset = code [ static_cast < size_t > ( m ) ];

				if ( !offset )
					continue;

				base::writer name;

				if ( !dex_view_method ( dex, methods [ static_cast < size_t > ( m ) ], name ) )
					continue;

				oat_named& made = out.emplace ( );

				made.thumb = arm && ( offset & 1 );
				made.address = arm ? offset & ~1u : offset;
				made.name.set ( name.text ( ) );

			}

		}

		dex_used += out.count ( ) > before ? 1 : 0;

	}

	base::sort ( out.data ( ), out.count ( ), [ ] ( const oat_named& a, const oat_named& b ) { return a.address < b.address; } );

	return out.count ( );

}

void loader::oat_companion ( const wchar_t* path, base::writer& out ) {

	out.clear ( );

	int32_t length = base::text_length ( path );
	int32_t dot = -1;

	for ( int32_t i = 0; i < length; i++ ) {

		if ( path [ i ] == L'.' )
			dot = i;
		else if ( path [ i ] == L'\\' || path [ i ] == L'/' )
			dot = -1;

	}

	for ( int32_t i = 0; i < ( dot < 0 ? length : dot ); i++ )
		out.add ( path [ i ] );

	out.add ( L".vdex" );

}

int32_t loader::oat_name_methods ( binary& file ) {

	uint64_t address = 0;

	for ( const symbol& item : file.labels ) {

		if ( base::same_text ( item.name.get ( ), L"oatdata" ) )
			address = item.address;

	}

	uint64_t oat = 0;
	oat_header_info head;

	if ( !address || !file.offset_of ( address, oat ) || !oat_header ( file.data, file.size, oat, head ) )
		return 0;

	base::writer companion;
	platform::mapping vdex;

	oat_companion ( file.path.get ( ), companion );

	base::writer line;

	line.add ( L"Android OAT " ).number ( head.version ).add ( L" for " ).add ( head.isa < 9 ? dex_oat_isas [ head.isa ] : L"an unknown processor" ).add ( L" with compiled code for " ).number ( head.dex_count ).add ( head.dex_count == 1 ? L" dex file." : L" dex files." );
	file.notes.push ( base::text ( line.text ( ) ) );

	if ( !platform::map_file ( companion.text ( ), true, vdex ) ) {

		file.notes.push ( base::text ( L"Put the matching .vdex next to this file to name its compiled methods." ) );

		return 0;

	}

	base::list < oat_named > named;
	int32_t dex_used = 0;

	oat_collect ( file.data, file.size, oat, file.high ( ) > address ? file.high ( ) - address : 0, vdex.data, vdex.size, named, head, dex_used );
	platform::unmap_file ( vdex );

	int32_t added = 0;
	uint64_t last = ~0ull;

	for ( const oat_named& item : named ) {

		uint64_t target = address + item.address;
		int32_t place = file.section_at ( target );

		if ( target == last || place < 0 || !file.sections [ static_cast < size_t > ( place ) ].execute )
			continue;

		symbol& made = file.functions.emplace ( );

		made.name.set ( item.name.get ( ) );
		made.address = target;
		made.type = symbol_kind::DEBUG;
		last = target;
		added++;

		if ( item.thumb ) {

			mapping& mark = file.mappings.emplace ( );

			mark.address = target;
			mark.kind = 't';

		}

	}

	const wchar_t* tail = companion.text ( );

	for ( const wchar_t* at = companion.text ( ); *at; at++ ) {

		if ( *at == L'\\' || *at == L'/' )
			tail = at + 1;

	}

	line.clear ( );
	line.add ( L"Named " ).grouped ( static_cast < uint64_t > ( added ) ).add ( added == 1 ? L" compiled method" : L" compiled methods" ).add ( L" from " ).number ( dex_used ).add ( dex_used == 1 ? L" dex file in " : L" dex files in " ).add ( tail ).add ( L"." );
	file.notes.push ( base::text ( line.text ( ) ) );

	return added;

}