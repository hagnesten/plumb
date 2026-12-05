#ifdef PLUMB_HARNESS

#include "host/wire_test/wire_test.h"
#include "host/headless/capture.h"
#include "debugger/control/session/session.h"
#include "debugger/wire/queue/queue.h"
#include "debugger/wire/replay/replay.h"
#include "debugger/core/log/log.h"
#include "wire/decode/guess/guess.h"
#include "wire/schema/descriptors/descriptors.h"
#include "wire/schema/printer/printer.h"
#include "wire/capture/store/store.h"
#include "base/files/files.h"
#include "base/clock/clock.h"
#include "base/strings/strings.h"

uint64_t host::file_entry ( const wchar_t* path, bool& wide ) {

	base::list < char > image;

	wide = true;

	if ( !files::read ( path, image ) || image.count ( ) < 0x200 )
		return 0;

	const uint8_t* bytes = reinterpret_cast < const uint8_t* > ( image.data ( ) );

	if ( bytes [ 0 ] == 0x7F && bytes [ 1 ] == 'E' && bytes [ 2 ] == 'L' && bytes [ 3 ] == 'F' && bytes [ 4 ] == 2 ) {

		uint64_t start = 0;
		uint64_t headers = 0;
		uint16_t size = 0;
		uint16_t count = 0;
		uint64_t lowest = ~0ull;

		__builtin_memcpy ( &start, bytes + 0x18, 8 );
		__builtin_memcpy ( &headers, bytes + 0x20, 8 );
		__builtin_memcpy ( &size, bytes + 0x36, 2 );
		__builtin_memcpy ( &count, bytes + 0x38, 2 );

		for ( uint16_t i = 0; i < count; i++ ) {

			uint64_t at = headers + static_cast < uint64_t > ( i ) * size;
			uint32_t type = 0;
			uint64_t address = 0;

			if ( at + 0x18 > static_cast < uint64_t > ( image.count ( ) ) )
				break;

			__builtin_memcpy ( &type, bytes + at, 4 );
			__builtin_memcpy ( &address, bytes + at + 0x10, 8 );

			if ( type == 1 && address < lowest )
				lowest = address;

		}

		return lowest != ~0ull && start > lowest ? start - lowest : start;

	}

	uint32_t pe = 0;

	__builtin_memcpy ( &pe, image.data ( ) + 0x3C, 4 );

	if ( pe + 0x30 > static_cast < uint32_t > ( image.count ( ) ) )
		return 0;

	uint16_t magic = 0;
	uint32_t entry = 0;

	__builtin_memcpy ( &magic, image.data ( ) + pe + 0x18, 2 );
	__builtin_memcpy ( &entry, image.data ( ) + pe + 0x28, 4 );
	wide = magic == 0x20B;

	return entry;

}

uint64_t host::elf_symbol_rva ( const wchar_t* path, const char* name ) {

	base::list < char > image;

	if ( !files::read ( path, image ) || image.count ( ) < 0x40 )
		return 0;

	const uint8_t* bytes = reinterpret_cast < const uint8_t* > ( image.data ( ) );
	uint64_t size = static_cast < uint64_t > ( image.count ( ) );

	if ( bytes [ 0 ] != 0x7F || bytes [ 1 ] != 'E' || bytes [ 4 ] != 2 )
		return 0;

	uint64_t sections = 0;
	uint16_t entry_size = 0;
	uint16_t count = 0;
	uint64_t headers = 0;
	uint16_t program_size = 0;
	uint16_t programs = 0;
	uint64_t lowest = ~0ull;

	__builtin_memcpy ( &headers, bytes + 0x20, 8 );
	__builtin_memcpy ( &sections, bytes + 0x28, 8 );
	__builtin_memcpy ( &program_size, bytes + 0x36, 2 );
	__builtin_memcpy ( &programs, bytes + 0x38, 2 );
	__builtin_memcpy ( &entry_size, bytes + 0x3A, 2 );
	__builtin_memcpy ( &count, bytes + 0x3C, 2 );

	for ( uint16_t i = 0; i < programs; i++ ) {

		uint64_t at = headers + static_cast < uint64_t > ( i ) * program_size;
		uint32_t type = 0;
		uint64_t address = 0;

		if ( at + 0x18 > size )
			break;

		__builtin_memcpy ( &type, bytes + at, 4 );
		__builtin_memcpy ( &address, bytes + at + 0x10, 8 );

		if ( type == 1 && address < lowest )
			lowest = address;

	}

	int32_t want = base::text_length ( name );

	for ( uint16_t i = 0; i < count; i++ ) {

		uint64_t at = sections + static_cast < uint64_t > ( i ) * entry_size;
		uint32_t type = 0;
		uint32_t link = 0;
		uint64_t offset = 0;
		uint64_t length = 0;

		if ( at + 0x40 > size )
			break;

		__builtin_memcpy ( &type, bytes + at + 4, 4 );

		if ( type != 2 )
			continue;

		__builtin_memcpy ( &offset, bytes + at + 0x18, 8 );
		__builtin_memcpy ( &length, bytes + at + 0x20, 8 );
		__builtin_memcpy ( &link, bytes + at + 0x28, 4 );

		uint64_t strings_at = sections + static_cast < uint64_t > ( link ) * entry_size;
		uint64_t strings = 0;

		if ( strings_at + 0x40 > size )
			continue;

		__builtin_memcpy ( &strings, bytes + strings_at + 0x18, 8 );

		for ( uint64_t s = offset; s + 24 <= offset + length && s + 24 <= size; s += 24 ) {

			uint32_t name_at = 0;
			uint64_t value = 0;

			__builtin_memcpy ( &name_at, bytes + s, 4 );
			__builtin_memcpy ( &value, bytes + s + 8, 8 );

			uint64_t text = strings + name_at;

			if ( !value || text + static_cast < uint64_t > ( want ) >= size )
				continue;

			bool same = bytes [ text + static_cast < uint64_t > ( want ) ] == 0;

			for ( int32_t k = 0; k < want && same; k++ )
				same = bytes [ text + static_cast < uint64_t > ( k ) ] == static_cast < uint8_t > ( name [ k ] );

			if ( same )
				return lowest != ~0ull && value >= lowest ? value - lowest : value;

		}

	}

	return 0;

}

void host::place_address ( const base::list < debugger::module_info >& modules, uint64_t address, base::writer& out ) {

	for ( const debugger::module_info& item : modules ) {

		if ( address < item.base || address >= item.base + item.size )
			continue;

		const wchar_t* leaf = item.path;

		for ( const wchar_t* at = item.path; *at; at++ ) {

			if ( *at == L'\\' || *at == L'/' )
				leaf = at + 1;

		}

		out.add ( leaf ).add ( L"+" ).hex ( address - item.base );

		return;

	}

	out.add ( L"0x" ).hex ( address );

}

bool host::wire_test_mode ( ) {

	const wchar_t* target = argument ( L"--wire-test" );

	if ( !target )
		return false;

	const wchar_t* program = argument ( L"--wire-target" );
	const wchar_t* trace = argument ( L"--wire-trace" );
	const wchar_t* saved = argument ( L"--wire-save" );
	const wchar_t* extra = argument ( L"--wire-args" );
	base::list < char > out;
	bool wide = true;
	uint64_t entry = program ? file_entry ( program, wide ) : 0;

	if ( !entry ) {

		append ( out, base::writer ( ).add ( L"FAIL no target" ) );
		write_text ( target, out );

		return true;

	}

	const wchar_t* leaf = program;

	for ( const wchar_t* at = program; *at; at++ ) {

		if ( *at == L'\\' || *at == L'/' )
			leaf = at + 1;

	}

	debugger::wire_extra extras [ 2 ];
	int32_t extra_count = 0;
	uint64_t ssl_write = elf_symbol_rva ( program, "SSL_write" );
	uint64_t ssl_read = elf_symbol_rva ( program, "SSL_read" );

	if ( ssl_write ) {

		extras [ extra_count ].rva = ssl_write;
		extras [ extra_count++ ].call = wire::api::SSL_WRITE;

	}

	if ( ssl_read ) {

		extras [ extra_count ].rva = ssl_read;
		extras [ extra_count++ ].call = wire::api::SSL_READ;

	}

	debugger::set_wire ( true, extras, extra_count );

	if ( !debugger::start ( program, extra ? extra : L"", L"", entry, wide ) ) {

		append ( out, base::writer ( ).add ( L"FAIL start" ) );
		write_text ( target, out );

		return true;

	}

	base::list < wire::packet > packets;
	base::list < debugger::module_info > modules;
	double started = base::seconds ( );
	uint32_t seen = 0;
	bool traced = false;
	bool replayed = false;
	int32_t pauses = 0;

	while ( base::seconds ( ) - started < 60.0 ) {

		base::pause ( 30 );
		debugger::take_packets ( packets );

		debugger::snapshot now = debugger::read ( );

		if ( now.state == debugger::status::RUNNING || now.state == debugger::status::PAUSED ) {

			base::list < debugger::module_info > fresh;

			if ( debugger::modules ( fresh ) > modules.count ( ) )
				modules = base::move ( fresh );

		}

		if ( !replayed ) {

			for ( const wire::packet& item : packets ) {

				if ( item.outgoing && item.bytes.count ( ) == 40 && item.bytes [ 0 ] == 'S' && item.bytes [ 1 ] == 'P' ) {

					base::writer problem;
					static const uint8_t again [ 9 ] = { 'R', 'E', 'P', 'L', 'A', 'Y', 'E', 'D', '!' };
					bool sent = debugger::wire_replay ( item.socket, item.call, again, 9, problem );

					append ( out, base::writer ( ).add ( L"replay " ).add ( sent ? L"started " : L"failed " ).add ( problem.text ( ) ) );

					replayed = true;

					break;

				}

			}

		}

		if ( now.state == debugger::status::EXITED || now.state == debugger::status::FAILED )
			break;

		if ( now.state != debugger::status::PAUSED || now.serial == seen )
			continue;

		seen = now.serial;
		pauses++;
		append ( out, base::writer ( ).add ( L"pause: " ).add ( now.note ) );

		if ( base::same_text ( now.note, L"Paused" ) && !traced && trace ) {

			traced = debugger::start_trace ( 30000, trace );

			continue;

		}

		debugger::send ( debugger::order::CONTINUE );

	}

	debugger::snapshot last = debugger::read ( );

	append ( out, base::writer ( ).add ( L"end state " ).number ( static_cast < int32_t > ( last.state ) ).add ( L" after " ).fixed ( base::seconds ( ) - started, 1 ).add ( L"s, " ).number ( pauses ).add ( L" pauses, note " ).add ( last.note ) );

	if ( debugger::active ( ) ) {

		debugger::send ( debugger::order::STOP );
		base::pause ( 300 );

	}

	debugger::take_packets ( packets );
	debugger::set_wire ( false, nullptr, 0 );

	{

		wchar_t message [ 600 ];
		int32_t shown = 0;

		while ( debugger::take_log ( message, 600 ) && shown < 400 ) {

			append ( out, base::writer ( ).add ( L"log " ).add ( message ) );
			shown++;

		}

	}

	int32_t counts [ static_cast < int32_t > ( wire::api::COUNT ) ] = { };

	for ( const wire::packet& item : packets ) {

		wire::decode_options options;
		wire::decoded tree;
		base::writer line;

		counts [ static_cast < int32_t > ( item.call ) ]++;
		wire::decode_any ( item.bytes.data ( ), item.bytes.count ( ), options, tree );
		line.add ( L"#" ).number ( item.serial ).add ( L" " ).add ( item.outgoing ? L"out " : L"in  " ).add ( wire::api_name ( item.call ) ).add ( L" socket " ).hex ( item.socket ).add ( L" " ).number ( item.bytes.count ( ) ).add ( L" bytes " ).add ( wire::format_name ( tree.kind ) ).add ( item.replayed ? L" replayed" : L"" ).add ( L" from " );

		if ( item.depth > 0 )
			place_address ( modules, item.stack [ 0 ], line );
		else
			line.add ( L"?" );

		for ( int32_t i = 0; i < item.places.count ( ) && i < 3; i++ ) {

			if ( !item.places [ static_cast < size_t > ( i ) ].empty ( ) )
				line.add ( L" | " ).add ( item.places [ static_cast < size_t > ( i ) ].get ( ) );

		}

		if ( !item.writers.empty ( ) ) {

			int32_t known = 0;

			for ( uint64_t writer : item.writers )
				known += writer ? 1 : 0;

			line.add ( L" writers " ).number ( known ).add ( L"/" ).number ( item.writers.count ( ) ).add ( L" first " );
			place_address ( modules, item.writers [ static_cast < size_t > ( item.writers.count ( ) > 2 ? 2 : 0 ) ], line );

		}

		append ( out, line );

	}

	base::writer summary;

	summary.add ( L"packets " ).number ( packets.count ( ) ).add ( L":" );

	for ( int32_t i = 0; i < static_cast < int32_t > ( wire::api::COUNT ); i++ ) {

		if ( counts [ i ] )
			summary.add ( L" " ).add ( wire::api_name ( static_cast < wire::api > ( i ) ) ).add ( L"=" ).number ( counts [ i ] );

	}

	append ( out, summary );

	base::list < char > image;
	wire::proto_schema schema;

	if ( files::read ( program, image ) && wire::find_descriptors ( reinterpret_cast < const uint8_t* > ( image.data ( ) ), static_cast < uint64_t > ( image.count ( ) ), schema ) > 0 ) {

		base::text proto;

		wire::write_proto ( schema, 0, proto );
		append ( out, base::writer ( ).add ( L"descriptor " ).add ( schema.files [ 0 ].name.get ( ) ) );

		base::list < char > narrow;

		for ( const wchar_t* c = proto.get ( ); *c; c++ )
			narrow.push ( static_cast < char > ( *c ) );

		for ( char c : narrow )
			out.push ( c );

		for ( const wire::packet& item : packets ) {

			if ( item.bytes.count ( ) > 4 && item.bytes [ 0 ] == 0 && item.bytes [ 1 ] == 0 && item.outgoing ) {

				wire::decode_options options;
				wire::decoded tree;

				options.schema = &schema;
				wire::decode_any ( item.bytes.data ( ), item.bytes.count ( ), options, tree );

				for ( const wire::node& row : tree.nodes ) {

					base::writer line;

					for ( int32_t d = 0; d < row.depth; d++ )
						line.add ( L"  " );

					line.add ( row.label.get ( ) ).add ( L" = " ).add ( row.value.get ( ) );
					append ( out, line );

				}

				break;

			}

		}

	}

	if ( saved ) {

		wire::capture made;

		made.name.set ( leaf );
		made.packets = base::move ( packets );
		append ( out, base::writer ( ).add ( wire::save_capture ( made, saved ) ? L"saved" : L"save failed" ) );

	}

	write_text ( target, out );

	return true;

}

#endif