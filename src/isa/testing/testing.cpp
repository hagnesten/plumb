#include "isa/testing/testing.h"
#include "isa/matcher/matcher.h"
#include "base/strings/strings.h"
#include "base/random/random.h"

int32_t isa::parse_bytes ( const char* hex, uint8_t* out, int32_t room ) {

	int32_t count = 0;
	int32_t half = -1;

	for ( const char* at = hex; at && *at; at++ ) {

		char c = *at;
		int32_t digit = c >= '0' && c <= '9' ? c - '0' : ( c >= 'a' && c <= 'f' ? c - 'a' + 10 : ( c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1 ) );

		if ( digit < 0 )
			continue;

		if ( half < 0 ) {

			half = digit;

			continue;

		}

		if ( count < room )
			out [ count++ ] = static_cast < uint8_t > ( ( half << 4 ) | digit );

		half = -1;

	}

	return count;

}

void isa::report_failure ( test_report& report, const char* hex, const wchar_t* got, const wchar_t* want ) {

	report.failed++;
	report.line.put ( L"fail " );
	report.line.put ( hex );
	report.line.put ( L": got \"" );
	report.line.put ( got );
	report.line.put ( L"\" want \"" );
	report.line.put ( want ? want : L"(bad)" );
	report.line.put ( L"\"\n" );

}

void isa::run_text_cases ( const description& cpu, const text_case* cases, int32_t count, uint64_t base, test_report& report ) {

	for ( int32_t i = 0; i < count; i++ ) {

		const text_case& item = cases [ i ];
		uint8_t bytes [ 32 ];
		int32_t size = parse_bytes ( item.hex, bytes, 32 );
		instruction ins;
		wchar_t text [ 200 ];
		bool ok = decode ( cpu, bytes, static_cast < size_t > ( size ), base, ins );

		format_text ( ins, text, 200 );

		if ( !item.text ) {

			if ( !ok )
				report.passed++;
			else
				report_failure ( report, item.hex, text, nullptr );

			continue;

		}

		if ( ok && ins.length == size && base::same_text ( text, item.text ) ) {

			report.passed++;

			continue;

		}

		if ( ok && ins.length != size ) {

			wchar_t note [ 240 ];
			text_line extra = { note, 240, 0 };

			extra.put ( text );
			extra.put ( L" (length " );
			put_decimal ( extra, ins.length );
			extra.put ( L")" );
			report_failure ( report, item.hex, note, item.text );

			continue;

		}

		report_failure ( report, item.hex, ok ? text : L"(bad)", item.text );

	}

}

void isa::run_flow_cases ( const description& cpu, const flow_case* cases, int32_t count, uint64_t base, test_report& report ) {

	for ( int32_t i = 0; i < count; i++ ) {

		const flow_case& item = cases [ i ];
		uint8_t bytes [ 32 ];
		int32_t size = parse_bytes ( item.hex, bytes, 32 );
		instruction ins;
		bool ok = decode ( cpu, bytes, static_cast < size_t > ( size ), base, ins );

		if ( ok && ins.control == item.control && ins.conditional == item.conditional && ins.direct == ( item.target != 0 ) && ( !item.target || ins.target == item.target ) ) {

			report.passed++;

			continue;

		}

		wchar_t text [ 200 ];
		text_line line = { text, 200, 0 };

		line.put ( L"flow " );
		put_decimal ( line, static_cast < uint64_t > ( ins.control ) );
		line.put ( ins.conditional ? L" cond " : L" " );
		put_hex ( line, ins.direct ? ins.target : 0 );
		report_failure ( report, item.hex, ok ? text : L"(bad)", L"flow" );

	}

}

void isa::run_sweep ( const description& cpu, uint64_t seed, int32_t rounds, test_report& report ) {

	base::random random;
	int32_t problems = 0;

	random.seed ( seed );

	for ( int32_t round = 0; round < rounds; round++ ) {

		uint8_t bytes [ 24 ];
		uint64_t a = random.next ( );
		uint64_t b = random.next ( );
		uint64_t c = random.next ( );

		for ( int32_t i = 0; i < 8; i++ ) {

			bytes [ i ] = static_cast < uint8_t > ( a >> ( i * 8 ) );
			bytes [ i + 8 ] = static_cast < uint8_t > ( b >> ( i * 8 ) );
			bytes [ i + 16 ] = static_cast < uint8_t > ( c >> ( i * 8 ) );

		}

		size_t size = static_cast < size_t > ( 1 + random.next ( ) % 24 );
		uint64_t address = ( random.next ( ) & 0xFFFE ) + 0x1000;
		instruction ins;
		wchar_t text [ 200 ];

		bool ok = decode ( cpu, bytes, size, address, ins );

		format_text ( ins, text, 200 );

		if ( !ok )
			continue;

		bool bad = !ins.valid ( ) || !ins.length || ins.length > size || !text [ 0 ] || operand_count ( ins ) > 8;

		for ( int32_t k = 0; k < operand_count ( ins ) && !bad; k++ ) {

			wchar_t piece [ 120 ];
			bool label = false;
			uint64_t target = 0;

			operand_text ( ins, k, piece, 120, label, target );
			bad = !piece [ 0 ];

		}

		for ( int32_t k = 0; text [ k ] && !bad; k++ )
			bad = text [ k ] == L'?' || text [ k ] == L'%';

		if ( bad && problems++ < 8 ) {

			char hex [ 64 ];
			const char* digits = "0123456789abcdef";
			int32_t at = 0;

			for ( size_t k = 0; k < size && at < 60; k++ ) {

				hex [ at++ ] = digits [ bytes [ k ] >> 4 ];
				hex [ at++ ] = digits [ bytes [ k ] & 15 ];

			}

			hex [ at ] = 0;
			report_failure ( report, hex, text, L"(sane)" );

		} else if ( bad )
			report.failed++;

	}

	report.passed++;

}

void isa::check_table ( const description& cpu, test_report& report ) {

	if ( prepare ( cpu ) ) {

		report.passed++;

		return;

	}

	report.failed++;
	report.line.put ( L"table " );
	report.line.put ( cpu.name );
	report.line.put ( L" broken at entry " );
	put_decimal ( report.line, cpu.cache ? static_cast < uint64_t > ( cpu.cache->broken ) : 0 );

	if ( cpu.cache && cpu.cache->broken >= 0 && cpu.cache->broken < cpu.count ) {

		report.line.put ( L" " );
		report.line.put ( cpu.entries [ cpu.cache->broken ].pattern );
		report.line.put ( L" " );
		report.line.put ( cpu.entries [ cpu.cache->broken ].name );

	}

	report.line.put ( L"\n" );

}

int32_t isa::count_opcodes ( const description& cpu, const char* prefix ) {

	uint8_t bytes [ 32 ] = { };
	int32_t lead = parse_bytes ( prefix, bytes, 8 );
	int32_t valid = 0;

	for ( int32_t op = 0; op < 256; op++ ) {

		instruction ins;

		for ( int32_t k = lead; k < 32; k++ )
			bytes [ k ] = 0;

		bytes [ lead ] = static_cast < uint8_t > ( op );

		if ( decode ( cpu, bytes, 32, 0x1000, ins ) )
			valid++;

	}

	return valid;

}

void isa::cover_opcodes ( const description& cpu, const case_list* lists, int32_t list_count, const char* prefix, int32_t expected, test_report& report ) {

	bool seen [ 256 ] = { };
	uint8_t head [ 8 ] = { };
	int32_t lead = parse_bytes ( prefix, head, 8 );

	for ( int32_t l = 0; l < list_count; l++ ) {

		for ( int32_t i = 0; i < lists [ l ].count; i++ ) {

			const text_case& item = lists [ l ].cases [ i ];
			uint8_t bytes [ 32 ];
			int32_t size = parse_bytes ( item.hex, bytes, 32 );
			bool match = size > lead && item.text;

			for ( int32_t k = 0; k < lead && match; k++ )
				match = bytes [ k ] == head [ k ];

			if ( match )
				seen [ bytes [ lead ] ] = true;

		}

	}

	int32_t valid = 0;

	for ( int32_t op = 0; op < 256; op++ ) {

		uint8_t bytes [ 32 ] = { };
		instruction ins;

		for ( int32_t k = 0; k < lead; k++ )
			bytes [ k ] = head [ k ];

		bytes [ lead ] = static_cast < uint8_t > ( op );

		if ( !decode ( cpu, bytes, 32, 0x1000, ins ) )
			continue;

		valid++;

		if ( seen [ op ] )
			continue;

		report.failed++;
		report.line.put ( L"uncovered opcode " );
		report.line.put ( prefix );
		put_hex ( report.line, static_cast < uint64_t > ( op ) );
		report.line.put ( L"\n" );

	}

	if ( valid == expected ) {

		report.passed++;

		return;

	}

	report.failed++;
	report.line.put ( L"opcode count " );
	report.line.put ( prefix );
	report.line.put ( L" " );
	put_decimal ( report.line, static_cast < uint64_t > ( valid ) );
	report.line.put ( L" want " );
	put_decimal ( report.line, static_cast < uint64_t > ( expected ) );
	report.line.put ( L"\n" );

}

void isa::finish ( test_report& report, const wchar_t* label ) {

	report.line.put ( label );
	report.line.put ( L": " );
	put_decimal ( report.line, static_cast < uint64_t > ( report.passed ) );
	report.line.put ( L" passed, " );
	put_decimal ( report.line, static_cast < uint64_t > ( report.failed ) );
	report.line.put ( L" failed\n" );

}
