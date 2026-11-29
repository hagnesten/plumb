#include "loader/hex/hex.h"
#include "loader/firmware/vectors/vectors.h"
#include "base/sort/sort.h"

const wchar_t* const loader::hex_vector_names [ 16 ] = { L"initial_sp", L"reset_handler", L"nmi_handler", L"hard_fault_handler", L"mem_manage_handler", L"bus_fault_handler", L"usage_fault_handler", L"secure_fault_handler", nullptr, nullptr, nullptr, L"svc_handler", L"debug_monitor_handler", nullptr, L"pendsv_handler", L"systick_handler" };

const loader::hex_case loader::hex_cases [ ] = {
	{ ":0400000001020304F2\n:00000001FF\n", true, 1, 0, 4, 0 },
	{ ":020000040800F2\n:0400000001020304F2\n:0400040005060708DE\n:04000005080001A945\n:00000001FF\n", true, 1, 0x08000000, 8, 0x080001A9 },
	{ ":0400000001020304F2\n:0400100005060708D2\n:00000001FF\n", true, 2, 0, 8, 0 },
	{ ":0400000001020304F3\n", false, 0, 0, 0, 0 },
	{ ":0400000001020304F2\n:00000001FF\n:0400000001020304F2\n", false, 0, 0, 0, 0 },
	{ ":02000002100CE0\n:0400000001020304F2\n", true, 1, 0x100C0, 4, 0 },
	{ "S00600004844521B\nS107000001020304EE\nS9030000FC\n", true, 1, 0, 4, 0 },
	{ "S30900001000AABBCCDDD8\nS70500001000EA\n", true, 1, 0x1000, 4, 0x1000 },
	{ "S1070000010203046F\n", false, 0, 0, 0, 0 },
	{ "hello world\n", false, 0, 0, 0, 0 },
	{ ":0400000001020304F2\n:0400020009090909D6\n", true, 1, 0, 6, 0 },
};

const int32_t loader::hex_case_count = static_cast < int32_t > ( sizeof ( hex_cases ) / sizeof ( hex_cases [ 0 ] ) );

int32_t loader::hex_nibble ( uint8_t value ) {

	if ( value >= '0' && value <= '9' )
		return value - '0';

	if ( value >= 'a' && value <= 'f' )
		return value - 'a' + 10;

	if ( value >= 'A' && value <= 'F' )
		return value - 'A' + 10;

	return -1;

}

bool loader::hex_lines::space ( uint8_t value ) const {

	return value == ' ' || value == '\t' || value == '\r' || value == '\n';

}

void loader::hex_lines::skip ( ) {

	while ( at < size && space ( data [ at ] ) )
		at++;

}

bool loader::hex_lines::pair ( uint8_t& value ) {

	if ( at + 2 > size )
		return false;

	int32_t high = hex_nibble ( data [ at ] );
	int32_t low = hex_nibble ( data [ at + 1 ] );

	if ( high < 0 || low < 0 )
		return false;

	value = static_cast < uint8_t > ( high * 16 + low );
	at += 2;

	return true;

}

bool loader::hex_lines::line_end ( ) {

	while ( at < size && ( data [ at ] == ' ' || data [ at ] == '\t' ) )
		at++;

	if ( at >= size )
		return true;

	if ( data [ at ] == '\r' || data [ at ] == '\n' ) {

		skip ( );

		return true;

	}

	return false;

}

bool loader::hex_push_record ( hex_image& out, base::list < hex_record >& records, uint64_t address, const uint8_t* bytes, int32_t count ) {

	if ( count <= 0 )
		return true;

	if ( out.bytes.size ( ) + static_cast < size_t > ( count ) > hex_span_limit )
		return false;

	hex_record& item = records.emplace ( );

	item.address = address;
	item.offset = out.bytes.size ( );
	item.size = static_cast < uint64_t > ( count );

	for ( int32_t i = 0; i < count; i++ )
		out.bytes.push ( bytes [ i ] );

	return true;

}

bool loader::hex_read_intel ( hex_lines& r, hex_image& out, base::list < hex_record >& records ) {

	uint64_t upper = 0;
	bool ended = false;

	while ( true ) {

		r.skip ( );

		if ( r.at >= r.size )
			break;

		if ( ended || r.data [ r.at ] != ':' )
			return false;

		r.at++;

		uint8_t length = 0;
		uint8_t high = 0;
		uint8_t low = 0;
		uint8_t type = 0;
		uint8_t bytes [ 256 ];

		if ( !r.pair ( length ) || !r.pair ( high ) || !r.pair ( low ) || !r.pair ( type ) )
			return false;

		uint32_t sum = length + high + low + type;

		for ( int32_t i = 0; i < length; i++ ) {

			if ( !r.pair ( bytes [ i ] ) )
				return false;

			sum += bytes [ i ];

		}

		uint8_t check = 0;

		if ( !r.pair ( check ) || ( ( sum + check ) & 0xFF ) != 0 || !r.line_end ( ) )
			return false;

		uint64_t offset = ( static_cast < uint64_t > ( high ) << 8 ) | low;

		switch ( type ) {

			case 0:
				if ( !hex_push_record ( out, records, upper + offset, bytes, length ) )
					return false;
				break;

			case 1:
				ended = true;
				break;

			case 2:
				if ( length != 2 )
					return false;
				upper = ( ( static_cast < uint64_t > ( bytes [ 0 ] ) << 8 ) | bytes [ 1 ] ) << 4;
				break;

			case 3:
				if ( length != 4 )
					return false;
				out.entry = ( ( ( static_cast < uint64_t > ( bytes [ 0 ] ) << 8 ) | bytes [ 1 ] ) << 4 ) + ( ( static_cast < uint64_t > ( bytes [ 2 ] ) << 8 ) | bytes [ 3 ] );
				out.has_entry = true;
				break;

			case 4:
				if ( length != 2 )
					return false;
				upper = ( ( static_cast < uint64_t > ( bytes [ 0 ] ) << 8 ) | bytes [ 1 ] ) << 16;
				break;

			case 5:
				if ( length != 4 )
					return false;
				out.entry = ( static_cast < uint64_t > ( bytes [ 0 ] ) << 24 ) | ( static_cast < uint64_t > ( bytes [ 1 ] ) << 16 ) | ( static_cast < uint64_t > ( bytes [ 2 ] ) << 8 ) | bytes [ 3 ];
				out.has_entry = true;
				break;

			default:
				return false;

		}

		out.records++;

	}

	return out.records > 0;

}

bool loader::hex_read_motorola ( hex_lines& r, hex_image& out, base::list < hex_record >& records ) {

	while ( true ) {

		r.skip ( );

		if ( r.at >= r.size )
			break;

		if ( r.at + 2 > r.size || r.data [ r.at ] != 'S' || r.data [ r.at + 1 ] < '0' || r.data [ r.at + 1 ] > '9' )
			return false;

		int32_t type = r.data [ r.at + 1 ] - '0';

		r.at += 2;

		uint8_t count = 0;
		uint8_t bytes [ 256 ];

		if ( !r.pair ( count ) || count < 3 )
			return false;

		uint32_t sum = count;

		for ( int32_t i = 0; i < count; i++ ) {

			if ( !r.pair ( bytes [ i ] ) )
				return false;

			sum += bytes [ i ];

		}

		if ( ( sum & 0xFF ) != 0xFF || !r.line_end ( ) )
			return false;

		int32_t width = 0;

		switch ( type ) {

			case 0: case 1: case 5: case 9: width = 2; break;
			case 2: case 6: case 8: width = 3; break;
			case 3: case 7: width = 4; break;
			default: return false;

		}

		if ( count < width + 1 )
			return false;

		uint64_t address = 0;

		for ( int32_t i = 0; i < width; i++ )
			address = ( address << 8 ) | bytes [ i ];

		int32_t payload = count - width - 1;

		if ( type >= 1 && type <= 3 ) {

			if ( !hex_push_record ( out, records, address, bytes + width, payload ) )
				return false;

		} else if ( type >= 7 ) {

			out.entry = address;
			out.has_entry = true;

		}

		out.records++;

	}

	return out.records > 0;

}

bool loader::hex_assemble ( hex_image& out, base::list < hex_record >& records ) {

	if ( records.empty ( ) )
		return false;

	base::sort ( records.data ( ), records.count ( ), [ ] ( const hex_record& a, const hex_record& b ) { return a.address < b.address || ( a.address == b.address && a.offset < b.offset ); } );

	base::list < uint8_t > image;

	for ( const hex_record& item : records ) {

		if ( !out.runs.empty ( ) ) {

			hex_run& last = out.runs.back ( );
			uint64_t end = last.address + last.size;

			if ( item.address <= end ) {

				uint64_t overlap = end - item.address;

				for ( uint64_t i = 0; i < item.size; i++ ) {

					uint8_t value = out.bytes [ static_cast < size_t > ( item.offset + i ) ];

					if ( i < overlap )
						image [ static_cast < size_t > ( last.offset + ( item.address - last.address ) + i ) ] = value;
					else
						image.push ( value );

				}

				if ( item.size > overlap )
					last.size += item.size - overlap;

				continue;

			}

		}

		hex_run& run = out.runs.emplace ( );

		run.address = item.address;
		run.offset = image.size ( );
		run.size = item.size;

		for ( uint64_t i = 0; i < item.size; i++ )
			image.push ( out.bytes [ static_cast < size_t > ( item.offset + i ) ] );

	}

	out.bytes = base::move ( image );

	return true;

}

uint32_t loader::hex_read_le32 ( const hex_image& image, uint64_t address, bool& ok ) {

	for ( const hex_run& run : image.runs ) {

		if ( address >= run.address && address + 4 <= run.address + run.size ) {

			const uint8_t* p = image.bytes.data ( ) + run.offset + ( address - run.address );

			ok = true;

			return static_cast < uint32_t > ( p [ 0 ] ) | ( static_cast < uint32_t > ( p [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( p [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( p [ 3 ] ) << 24 );

		}

	}

	ok = false;

	return 0;

}

bool loader::hex_inside ( const hex_image& image, uint64_t address ) {

	for ( const hex_run& run : image.runs ) {

		if ( address >= run.address && address < run.address + run.size )
			return true;

	}

	return false;

}

int32_t loader::hex_cortex_vectors ( const hex_image& image ) {

	if ( image.runs.empty ( ) )
		return 0;

	uint64_t low = image.runs [ 0 ].address;
	bool ok = false;
	uint32_t stack = hex_read_le32 ( image, low, ok );

	if ( !ok || ( stack & 3 ) || stack < 0x10000000u || stack > 0x40000000u )
		return 0;

	uint32_t reset = hex_read_le32 ( image, low + 4, ok );

	if ( !ok || !( reset & 1 ) || !hex_inside ( image, reset & ~1u ) )
		return 0;

	int32_t count = 2;

	for ( ; count < 256; count++ ) {

		uint32_t value = hex_read_le32 ( image, low + static_cast < uint64_t > ( count ) * 4, ok );

		if ( !ok || ( value && ( !( value & 1 ) || !hex_inside ( image, value & ~1u ) ) ) )
			break;

	}

	return count >= 4 ? count : 0;

}

const wchar_t* loader::hex_vector_name ( int32_t index, wchar_t* scratch ) {

	if ( index < 16 )
		return hex_vector_names [ index ];

	const wchar_t* head = L"irq";
	int32_t k = 0;

	for ( ; head [ k ]; k++ )
		scratch [ k ] = head [ k ];

	int32_t number = index - 16;
	wchar_t digits [ 8 ];
	int32_t count = 0;

	do {

		digits [ count++ ] = static_cast < wchar_t > ( L'0' + number % 10 );
		number /= 10;

	} while ( number );

	while ( count )
		scratch [ k++ ] = digits [ --count ];

	const wchar_t* tail = L"_handler";

	for ( int32_t t = 0; tail [ t ]; t++ )
		scratch [ k++ ] = tail [ t ];

	scratch [ k ] = 0;

	return scratch;

}

void loader::hex_section_name ( section& item, const wchar_t* text, int32_t number ) {

	int32_t k = 0;

	for ( ; text [ k ] && k < 20; k++ )
		item.name [ k ] = text [ k ];

	if ( number >= 0 ) {

		wchar_t digits [ 8 ];
		int32_t count = 0;

		do {

			digits [ count++ ] = static_cast < wchar_t > ( L'0' + number % 10 );
			number /= 10;

		} while ( number && count < 7 );

		while ( count && k < 31 )
			item.name [ k++ ] = digits [ --count ];

	}

	item.name [ k ] = 0;

}

bool loader::hex_decode ( const uint8_t* data, uint64_t size, hex_image& out ) {

	out = hex_image ( );

	if ( !data || size < 4 )
		return false;

	hex_lines r;

	r.data = data;
	r.size = size;
	r.skip ( );

	if ( r.at >= size )
		return false;

	base::list < hex_record > records;
	bool ok = false;

	if ( data [ r.at ] == ':' ) {

		ok = hex_read_intel ( r, out, records );

	} else if ( data [ r.at ] == 'S' && r.at + 1 < size && data [ r.at + 1 ] >= '0' && data [ r.at + 1 ] <= '9' ) {

		out.srec = true;
		ok = hex_read_motorola ( r, out, records );

	}

	if ( !ok || !hex_assemble ( out, records ) ) {

		out = hex_image ( );

		return false;

	}

	return true;

}

bool loader::hex_parse ( binary& file ) {

	hex_image image;

	if ( !hex_decode ( file.data, file.size, image ) )
		return false;

	int32_t vectors = hex_cortex_vectors ( image );
	bool ok = false;

	file.type = image.srec ? format::SREC : format::INTEL_HEX;
	file.arch = machine::UNKNOWN;
	file.base = image.runs [ 0 ].address;
	file.owned = base::move ( image.bytes );
	file.data = file.owned.data ( );
	file.size = file.owned.size ( );

	section& head = file.sections.emplace ( );

	hex_section_name ( head, image.srec ? L"SREC" : L"HEX", -1 );
	head.address = file.base;
	head.type = kind::HEADER;
	head.read = true;

	for ( int32_t i = 0; i < image.runs.count ( ); i++ ) {

		const hex_run& run = image.runs [ static_cast < size_t > ( i ) ];
		section& item = file.sections.emplace ( );

		hex_section_name ( item, L"segment", i );
		item.address = run.address;
		item.offset = run.offset;
		item.size = run.size;
		item.raw = run.size;
		item.type = vectors ? kind::CODE : kind::DATA;
		item.read = true;
		item.write = true;
		item.execute = vectors > 0;

	}

	if ( vectors ) {

		uint64_t low = image.runs [ 0 ].address;
		wchar_t scratch [ 32 ];
		hex_image view;

		view.runs = base::move ( image.runs );
		view.bytes = file.owned;

		file.arch = machine::ARM;
		file.entry = hex_read_le32 ( view, low + 4, ok ) & ~1u;
		file.thumb_entry = true;

		mapping& table = file.mappings.emplace ( );

		table.address = low;
		table.kind = 'd';

		mapping& code = file.mappings.emplace ( );

		code.address = low + static_cast < uint64_t > ( vectors ) * 4;
		code.kind = 't';

		for ( int32_t v = 1; v < vectors; v++ ) {

			uint32_t target = hex_read_le32 ( view, low + static_cast < uint64_t > ( v ) * 4, ok );
			const wchar_t* label = hex_vector_name ( v, scratch );

			if ( !ok || !target || !label )
				continue;

			bool seen = false;

			for ( const symbol& existing : file.functions )
				seen = seen || existing.address == ( target & ~1u );

			if ( seen )
				continue;

			symbol& item = file.functions.emplace ( );

			item.name.set ( label );
			item.address = target & ~1u;
			item.type = v == 1 ? symbol_kind::ENTRY : symbol_kind::EXPORT;

		}

		file.notes.emplace ( ).set ( L"Cortex-M vector table found. Loaded as Thumb code with named exception handlers." );

	} else if ( hex_avr_vectors ( file ) ) {

		file.arch = machine::AVR;

		for ( int32_t i = 1; i < file.sections.count ( ); i++ ) {

			section& item = file.sections [ static_cast < size_t > ( i ) ];

			item.type = kind::CODE;
			item.execute = true;
			item.write = false;

		}

		int32_t named = raw_vectors ( file );

		if ( image.has_entry && !named )
			file.entry = image.entry;

		file.notes.emplace ( ).set ( L"AVR interrupt vector table found. Loaded as AVR code with the reset and interrupt vectors named." );

	} else {

		if ( image.has_entry )
			file.entry = image.entry;

		file.notes.emplace ( ).set ( L"No processor is recorded in this file and none was recognized from its vector table, so the bytes show as data. Choose one with Load as raw." );

	}

	return true;

}

int32_t loader::hex_avr_vectors ( const binary& file ) {

	if ( file.sections.count ( ) < 2 || file.sections [ 1 ].address != 0 || file.sections [ 1 ].raw < 32 )
		return 0;

	const section& first = file.sections [ 1 ];
	uint64_t limit = base::min ( first.raw, static_cast < uint64_t > ( 512 ) );
	int32_t far_count = 0;
	int32_t near_count = 0;

	for ( uint64_t at = 0; at + 4 <= limit; at += 4 ) {

		uint32_t word = file.read16 ( first.offset + at );

		if ( ( word & 0xFE0E ) != 0x940C )
			break;

		far_count++;

	}

	for ( uint64_t at = 0; at + 2 <= limit; at += 2 ) {

		uint32_t word = file.read16 ( first.offset + at );

		if ( ( word & 0xF000 ) != 0xC000 )
			break;

		near_count++;

	}

	if ( far_count >= 8 )
		return far_count;

	return near_count >= 8 ? near_count : 0;

}

void loader::hex_append ( wchar_t* report, int32_t room, int32_t& used, const char* text ) {

	for ( ; text && *text && used < room - 1; text++ )
		report [ used++ ] = static_cast < wchar_t > ( *text );

	if ( room > 0 )
		report [ used < room ? used : room - 1 ] = 0;

}

int32_t loader::hex_self_test ( wchar_t* report, int32_t room ) {

	int32_t used = 0;
	int32_t failures = 0;

	if ( report && room > 0 )
		report [ 0 ] = 0;

	for ( int32_t i = 0; i < hex_case_count; i++ ) {

		const hex_case& item = hex_cases [ i ];
		uint64_t length = 0;

		while ( item.text [ length ] )
			length++;

		hex_image image;
		bool decoded = hex_decode ( reinterpret_cast < const uint8_t* > ( item.text ), length, image );
		bool ok = decoded == item.valid;

		if ( ok && decoded )
			ok = image.runs.count ( ) == item.runs && image.runs [ 0 ].address == item.first && image.bytes.size ( ) == item.bytes && ( !item.entry || image.entry == item.entry );

		if ( ok && i == 10 )
			ok = image.bytes [ 1 ] == 2 && image.bytes [ 2 ] == 9 && image.bytes [ 5 ] == 9;

		for ( uint64_t cut = 0; cut < length; cut++ ) {

			hex_image partial;

			hex_decode ( reinterpret_cast < const uint8_t* > ( item.text ), cut, partial );

		}

		if ( ok )
			continue;

		failures++;
		hex_append ( report, room, used, "FAIL hex case: " );
		hex_append ( report, room, used, item.text );

	}

	char digits [ 16 ];
	int32_t passed = hex_case_count - failures;
	int32_t count = 0;

	do {

		digits [ count++ ] = static_cast < char > ( '0' + passed % 10 );
		passed /= 10;

	} while ( passed );

	char line [ 64 ];
	int32_t k = 0;
	const char* head = "hex: ";

	for ( ; head [ k ]; k++ )
		line [ k ] = head [ k ];

	while ( count )
		line [ k++ ] = digits [ --count ];

	const char* tail = failures ? " passed, some failed" : " passed, 0 failed";

	for ( int32_t t = 0; tail [ t ]; t++ )
		line [ k++ ] = tail [ t ];

	line [ k ] = 0;
	hex_append ( report, room, used, line );

	return failures;

}
