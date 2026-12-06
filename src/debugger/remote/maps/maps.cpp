#include "debugger/remote/maps/maps.h"
#include "debugger/remote/session/session.h"
#include "debugger/remote/target/target.h"
#include "debugger/remote/stops/stops.h"
#include "debugger/target/slots/slots.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"

bool debugger::remote::read_text_file ( const char* path, base::list < char >& out ) {

	base::list < char > body;
	base::list < char > reply;
	int32_t length = 0;

	while ( path [ length ] )
		length++;

	out.clear ( );
	add_text ( body, "vFile:open:" );
	add_bytes_hex ( body, path, length );
	add_text ( body, ",0,0" );

	if ( !exchange ( body, reply ) || reply.count ( ) < 2 || reply [ 0 ] != 'F' || reply [ 1 ] == '-' )
		return false;

	int32_t at = 1;
	uint64_t handle = field_hex ( reply, at );
	uint64_t offset = 0;

	for ( int32_t rounds = 0; rounds < 4096; rounds++ ) {

		body.clear ( );
		add_text ( body, "vFile:pread:" );
		add_hex ( body, handle );
		body.push ( ',' );
		add_hex ( body, 2048 );
		body.push ( ',' );
		add_hex ( body, offset );

		if ( !exchange ( body, reply ) || reply.count ( ) < 2 || reply [ 0 ] != 'F' || reply [ 1 ] == '-' )
			break;

		at = 1;

		uint64_t got = field_hex ( reply, at );

		if ( !got )
			break;

		if ( at < reply.count ( ) && reply [ static_cast < size_t > ( at ) ] == ';' )
			at++;

		for ( int32_t i = at; i < reply.count ( ); i++ )
			out.push ( reply [ static_cast < size_t > ( i ) ] );

		offset += got;

		if ( out.count ( ) > ( 1 << 22 ) )
			break;

	}

	body.clear ( );
	add_text ( body, "vFile:close:" );
	add_hex ( body, handle );
	exchange ( body, reply );
	terminate ( out );

	return out.count ( ) > 1;

}

uint64_t debugger::remote::maps_hex ( const char*& at ) {

	uint64_t value = 0;

	while ( hex_digit ( *at ) >= 0 )
		value = ( value << 4 ) | static_cast < uint64_t > ( hex_digit ( *at++ ) );

	return value;

}

bool debugger::remote::parse_maps_line ( const char*& at, maps_line& line ) {

	line = maps_line ( );

	if ( !*at )
		return false;

	line.start = maps_hex ( at );

	if ( *at == '-' )
		at++;

	line.end = maps_hex ( at );

	while ( *at == ' ' )
		at++;

	line.readable = at [ 0 ] == 'r';
	line.writable = at [ 0 ] && at [ 1 ] == 'w';
	line.executable = at [ 0 ] && at [ 1 ] && at [ 2 ] == 'x';

	for ( int32_t field = 0; field < 4 && *at && *at != '\n'; field++ ) {

		while ( *at && *at != ' ' && *at != '\n' )
			at++;

		while ( *at == ' ' )
			at++;

	}

	int32_t k = 0;

	while ( *at && *at != '\n' ) {

		if ( k < 299 )
			line.path [ k++ ] = *at;

		at++;

	}

	line.path [ k ] = 0;

	if ( *at == '\n' )
		at++;

	return true;

}

bool debugger::remote::same_leaf ( const char* path, const wchar_t* module ) {

	const char* leaf = path;

	for ( const char* p = path; *p; p++ ) {

		if ( *p == '/' )
			leaf = p + 1;

	}

	int32_t i = 0;

	for ( ; leaf [ i ] && module [ i ]; i++ ) {

		if ( static_cast < wchar_t > ( static_cast < uint8_t > ( leaf [ i ] ) ) != module [ i ] )
			return false;

	}

	return !leaf [ i ] && !module [ i ];

}

bool debugger::remote::same_bytes ( const char* a, const char* b ) {

	while ( *a && *a == *b )
		a++, b++;

	return *a == *b;

}

bool debugger::remote::contains_bytes ( const char* text, const char* needle ) {

	for ( const char* at = text; *at; at++ ) {

		if ( begins_bytes ( at, needle ) )
			return true;

	}

	return false;

}

bool debugger::remote::begins_bytes ( const char* text, const char* prefix ) {

	int32_t k = 0;

	while ( prefix [ k ] && text [ k ] == prefix [ k ] )
		k++;

	return !prefix [ k ];

}

void debugger::remote::refresh_maps ( ) {

	if ( !state.process_id )
		return;

	char path [ 64 ];
	base::list < char > text;
	const char* head = "/proc/";
	int32_t k = 0;

	for ( ; head [ k ]; k++ )
		path [ k ] = head [ k ];

	char digits [ 16 ];
	int32_t count = 0;
	uint32_t id = state.process_id;

	do {

		digits [ count++ ] = static_cast < char > ( '0' + id % 10 );
		id /= 10;

	} while ( id );

	while ( count )
		path [ k++ ] = digits [ --count ];

	const char* tail = "/maps";

	for ( int32_t t = 0; tail [ t ]; t++ )
		path [ k++ ] = tail [ t ];

	path [ k ] = 0;

	if ( !read_text_file ( path, text ) )
		return;

	base::list < memory_region > mapped;
	base::list < module_info > loaded;
	uint64_t base = 0;
	const char* at = text.data ( );
	maps_line line;

	while ( parse_maps_line ( at, line ) ) {

		if ( !line.readable || line.end <= line.start )
			continue;

		memory_region& region = mapped.emplace ( );

		region.base = line.start;
		region.size = line.end - line.start;
		region.writable = line.writable;
		region.executable = line.executable;
		region.image = line.path [ 0 ] == '/';

		const char* region_leaf = line.path [ 0 ] == '[' ? line.path + 1 : line.path;
		int32_t region_length = 0;

		for ( const char* c = line.path; *c; c++ ) {

			if ( *c == '/' )
				region_leaf = c + 1;

		}

		for ( ; region_leaf [ region_length ] && region_leaf [ region_length ] != ']' && region_length < 39; region_length++ )
			region.name [ region_length ] = static_cast < wchar_t > ( static_cast < uint8_t > ( region_leaf [ region_length ] == ':' ? ' ' : region_leaf [ region_length ] ) );

		region.name [ region_length ] = 0;

		if ( !region_length )
			base::copy_text ( L"anonymous", region.name, 40 );

		if ( line.path [ 0 ] != '/' )
			continue;

		bool main = state.module [ 0 ] ? same_leaf ( line.path, state.module ) : ( state.executable [ 0 ] && same_bytes ( line.path, state.executable ) );

		if ( main && ( !base || line.start < base ) )
			base = line.start;

		module_info* owner = nullptr;

		for ( module_info& item : loaded ) {

			bool match = true;
			int32_t i = 0;

			for ( ; line.path [ i ] && match; i++ )
				match = item.path [ i ] == static_cast < wchar_t > ( static_cast < uint8_t > ( line.path [ i ] ) );

			if ( match && !item.path [ i ] )
				owner = &item;

		}

		if ( !owner ) {

			owner = &loaded.emplace ( );
			owner->base = line.start;

			int32_t i = 0;

			for ( ; line.path [ i ] && i < 299; i++ )
				owner->path [ i ] = static_cast < wchar_t > ( static_cast < uint8_t > ( line.path [ i ] ) );

			owner->path [ i ] = 0;

		}

		if ( line.start < owner->base ) {

			owner->size += owner->base - line.start;
			owner->base = line.start;

		}

		if ( line.end > owner->base + owner->size )
			owner->size = line.end - owner->base;

	}

	state.guard.enter ( );
	state.mapped = base::move ( mapped );
	state.loaded = base::move ( loaded );

	if ( base )
		state.image_base = base;

	state.guard.leave ( );

}

uint64_t debugger::remote::base_from_auxv ( ) {

	base::list < char > reply;

	if ( !exchange ( "qXfer:auxv:read::0,1000", reply ) || reply.empty ( ) || ( reply [ 0 ] != 'l' && reply [ 0 ] != 'm' ) )
		return 0;

	int32_t width = state.wide ? 8 : 4;

	if ( state.layout.empty ( ) && reply.count ( ) > width ) {

		const uint8_t* first = reinterpret_cast < const uint8_t* > ( reply.data ( ) + 1 );

		if ( read_value ( first, width, state.big ) > 64 && read_value ( first, width, !state.big ) <= 64 )
			state.big = !state.big;

	}

	for ( int32_t at = 1; at + 2 * width <= reply.count ( ); at += 2 * width ) {

		uint64_t key = read_value ( reinterpret_cast < const uint8_t* > ( reply.data ( ) + at ), width, state.big );
		uint64_t value = read_value ( reinterpret_cast < const uint8_t* > ( reply.data ( ) + at + width ), width, state.big );

		if ( key == 9 && value > state.entry_rva )
			return ( value - state.entry_rva ) & ~0xFFFull;

		if ( key == 0 )
			break;

	}

	return 0;

}

void debugger::remote::read_executable ( char* out, int32_t room ) {

	base::list < char > reply;

	out [ 0 ] = 0;

	if ( !exchange ( "qXfer:exec-file:read::0,fff", reply ) || reply.count ( ) < 2 || ( reply [ 0 ] != 'l' && reply [ 0 ] != 'm' ) )
		return;

	int32_t k = 0;

	for ( int32_t i = 1; i < reply.count ( ) && k < room - 1; i++ )
		out [ k++ ] = reply [ static_cast < size_t > ( i ) ];

	out [ k ] = 0;

}

bool debugger::remote::read_feature ( const char* annex, base::list < char >& out ) {

	base::list < char > body;
	base::list < char > reply;
	uint64_t offset = 0;

	out.clear ( );

	for ( int32_t rounds = 0; rounds < 256; rounds++ ) {

		body.clear ( );
		add_text ( body, "qXfer:features:read:" );
		add_text ( body, annex );
		body.push ( ':' );
		add_hex ( body, offset );
		add_text ( body, ",ffb" );

		if ( !exchange ( body, reply ) || reply.empty ( ) || ( reply [ 0 ] != 'l' && reply [ 0 ] != 'm' ) ) {

			if ( out.empty ( ) )
				return false;

			terminate ( out );

			return true;

		}

		for ( int32_t i = 1; i < reply.count ( ); i++ )
			out.push ( reply [ static_cast < size_t > ( i ) ] );

		offset += static_cast < uint64_t > ( reply.count ( ) - 1 );

		if ( reply [ 0 ] == 'l' || reply.count ( ) <= 1 )
			break;

	}

	terminate ( out );

	return true;

}

bool debugger::remote::feature_attribute ( const char* tag, const char* end, const char* name, char* out, int32_t room ) {

	int32_t length = 0;

	while ( name [ length ] )
		length++;

	for ( const char* at = tag; at + length + 2 < end; at++ ) {

		if ( at [ -1 ] != ' ' && at [ -1 ] != '\t' && at [ -1 ] != '\n' && at [ -1 ] != '\r' )
			continue;

		bool same = true;

		for ( int32_t k = 0; k < length && same; k++ )
			same = at [ k ] == name [ k ];

		if ( !same || at [ length ] != '=' || ( at [ length + 1 ] != '"' && at [ length + 1 ] != '\'' ) )
			continue;

		char quote = at [ length + 1 ];
		const char* value = at + length + 2;
		int32_t k = 0;

		while ( value < end && *value != quote && k < room - 1 )
			out [ k++ ] = *value++;

		out [ k ] = 0;

		return true;

	}

	return false;

}

void debugger::remote::choose_set ( const char* architecture ) {

	if ( contains_bytes ( architecture, "aarch64" ) ) {

		state.set = register_set::ARM64;
		state.wide = true;

	} else if ( contains_bytes ( architecture, "x86-64" ) ) {

		state.set = register_set::X86;
		state.wide = true;

	} else if ( contains_bytes ( architecture, "i386" ) ) {

		state.set = register_set::X86;
		state.wide = false;

	} else if ( contains_bytes ( architecture, "riscv" ) ) {

		state.set = register_set::RISCV;
		state.wide = !contains_bytes ( architecture, "rv32" );

	} else if ( contains_bytes ( architecture, "mips" ) ) {

		state.set = register_set::MIPS;
		state.wide = contains_bytes ( architecture, "64" );

	} else if ( contains_bytes ( architecture, "powerpc" ) || contains_bytes ( architecture, "rs6000" ) ) {

		state.set = register_set::PPC;
		state.wide = contains_bytes ( architecture, "64" );

	} else if ( contains_bytes ( architecture, "arm" ) ) {

		state.set = register_set::ARM;
		state.wide = false;

	}

}

void debugger::remote::parse_features ( const char* text, int32_t depth, int32_t& next_number ) {

	for ( const char* at = text; *at; at++ ) {

		if ( *at != '<' )
			continue;

		const char* tag = at + 1;
		const char* end = tag;

		while ( *end && *end != '>' )
			end++;

		if ( !*end )
			return;

		if ( begins_bytes ( tag, "architecture>" ) ) {

			char architecture [ 64 ] = { };
			const char* value = end + 1;
			int32_t k = 0;

			while ( *value && *value != '<' && k < 63 )
				architecture [ k++ ] = *value++;

			architecture [ k ] = 0;
			choose_set ( architecture );

		} else if ( begins_bytes ( tag, "xi:include" ) && depth < 6 ) {

			char annex [ 128 ];

			if ( feature_attribute ( tag, end, "href", annex, 128 ) ) {

				base::list < char > included;

				if ( read_feature ( annex, included ) )
					parse_features ( included.data ( ), depth + 1, next_number );

			}

		} else if ( begins_bytes ( tag, "reg " ) || begins_bytes ( tag, "reg\t" ) ) {

			char name [ 32 ] = { };
			char bits [ 16 ] = { };
			char number [ 16 ] = { };

			if ( feature_attribute ( tag, end, "name", name, 32 ) && feature_attribute ( tag, end, "bitsize", bits, 16 ) ) {

				remote_register& item = state.layout.emplace ( );
				int32_t size = 0;

				for ( const char* p = bits; *p >= '0' && *p <= '9'; p++ )
					size = size * 10 + ( *p - '0' );

				if ( feature_attribute ( tag, end, "regnum", number, 16 ) ) {

					int32_t value = 0;

					for ( const char* p = number; *p >= '0' && *p <= '9'; p++ )
						value = value * 10 + ( *p - '0' );

					next_number = value;

				}

				for ( int32_t k = 0; k < 31 && name [ k ]; k++ )
					item.name [ k ] = name [ k ];

				item.bits = size;
				item.number = next_number++;

			}

		}

		at = end;

	}

}

void debugger::remote::finish_layout ( ) {

	base::sort ( state.layout.data ( ), state.layout.count ( ), [ ] ( const remote_register& a, const remote_register& b ) { return a.number < b.number; } );

	int32_t offset = 0;

	for ( remote_register& item : state.layout ) {

		wchar_t wide_name [ 32 ];
		int32_t k = 0;

		for ( ; item.name [ k ] && k < 31; k++ )
			wide_name [ k ] = static_cast < wchar_t > ( static_cast < uint8_t > ( item.name [ k ] ) );

		wide_name [ k ] = 0;
		item.offset = offset;
		item.slot = set_register_find ( state.set, state.wide, wide_name );

		if ( item.slot < 0 && state.set == register_set::X86 && base::compare_folded ( wide_name, L"eflags" ) == 0 )
			item.slot = set_register_find ( state.set, state.wide, state.wide ? L"RFLAGS" : L"EFLAGS" );

		offset += ( item.bits + 7 ) / 8;

	}

}

void debugger::remote::guess_from_image ( ) {

	if ( !state.layout.empty ( ) || !state.image_base )
		return;

	uint8_t header [ 64 ] = { };

	if ( !read_raw ( state.image_base, header, 64 ) || header [ 0 ] != 0x7F || header [ 1 ] != 'E' || header [ 2 ] != 'L' || header [ 3 ] != 'F' )
		return;

	bool wide = header [ 4 ] == 2;
	bool big = header [ 5 ] == 2;
	uint32_t machine = big ? ( static_cast < uint32_t > ( header [ 0x12 ] ) << 8 ) | header [ 0x13 ] : header [ 0x12 ] | ( static_cast < uint32_t > ( header [ 0x13 ] ) << 8 );

	if ( machine != 8 && machine != 10 )
		return;

	state.set = register_set::MIPS;
	state.wide = wide;
	state.big = big;

	const char* tail [ 6 ] = { "sr", "lo", "hi", "bad", "cause", "pc" };

	for ( int32_t i = 0; i < 38; i++ ) {

		remote_register& item = state.layout.emplace ( );
		int32_t k = 0;

		if ( i < 32 ) {

			item.name [ k++ ] = 'r';

			if ( i >= 10 )
				item.name [ k++ ] = static_cast < char > ( '0' + i / 10 );

			item.name [ k++ ] = static_cast < char > ( '0' + i % 10 );

		} else {

			for ( const char* at = tail [ i - 32 ]; *at; at++ )
				item.name [ k++ ] = *at;

		}

		item.number = i;
		item.bits = wide ? 64 : 32;

	}

	finish_layout ( );

}

void debugger::remote::detect_architecture ( ) {

	base::list < char > text;

	state.layout.clear ( );

	if ( !read_feature ( "target.xml", text ) )
		return;

	int32_t next_number = 0;

	parse_features ( text.data ( ), 0, next_number );
	finish_layout ( );

	bool any = false;

	for ( const remote_register& item : state.layout )
		any = any || item.slot == set_program_slot ( state.set, state.wide );

	if ( !any )
		state.layout.clear ( );

}

bool debugger::remote::handshake ( ) {

	base::list < char > reply;

	if ( !exchange ( "qSupported:multiprocess+;swbreak+;hwbreak+;vContSupported+;xmlRegisters=i386", reply ) )
		return false;

	terminate ( reply );

	bool no_ack = false;

	for ( const char* at = reply.data ( ); *at; at++ ) {

		if ( begins_bytes ( at, "PacketSize=" ) ) {

			uint64_t size = 0;

			for ( const char* p = at + 11; hex_digit ( *p ) >= 0; p++ )
				size = ( size << 4 ) | static_cast < uint64_t > ( hex_digit ( *p ) );

			if ( size >= 256 && size <= ( 1 << 20 ) )
				state.link.packet_size = static_cast < int32_t > ( size );

		}

		no_ack = no_ack || begins_bytes ( at, "QStartNoAckMode+" );

	}

	if ( no_ack && exchange ( "QStartNoAckMode", reply ) && reply_ok ( reply ) )
		state.link.disable_acks ( );

	return true;

}