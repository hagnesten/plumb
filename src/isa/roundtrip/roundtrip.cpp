#include "isa/roundtrip/roundtrip.h"
#include "isa/matcher/matcher.h"
#include "base/strings/strings.h"
#include "base/random/random.h"

void isa::narrow_text ( const wchar_t* text, char* out, int32_t room ) {

	int32_t n = 0;

	for ( int32_t i = 0; text [ i ] && n < room - 1; i++ )
		out [ n++ ] = text [ i ] < 128 ? static_cast < char > ( text [ i ] ) : '?';

	out [ n ] = 0;

}

bool isa::roundtrip_one ( const description& cpu, const uint8_t* bytes, size_t size, uint64_t address, roundtrip_result& result, test_report& report ) {

	instruction ins;

	if ( !decode ( cpu, bytes, size, address, ins ) )
		return false;

	if ( ins.row >= 0 && ins.syntax [ 0 ] && cpu.entries [ ins.row ].syntax && !cpu.entries [ ins.row ].syntax [ 0 ] && !ins.fields )
		return false;

	wchar_t text [ 200 ];
	char narrow [ 200 ];

	format_text ( ins, text, 200 );
	narrow_text ( text, narrow, 200 );

	for ( int32_t i = 0; narrow [ i ]; i++ ) {

		if ( narrow [ i ] == '?' )
			return false;

	}

	result.decoded++;

	assembled made;

	if ( !assemble ( cpu, narrow, address, made ) ) {

		if ( result.unassembled++ < 6 ) {

			report.line.put ( L"  no assembly: " );
			report.line.put ( text );
			report.line.put ( L"\n" );

		}

		return true;

	}

	instruction again;
	wchar_t second [ 200 ];

	decode ( cpu, made.bytes, static_cast < size_t > ( made.length ), address, again );
	format_text ( again, second, 200 );

	if ( !base::same_text ( text, second ) ) {

		if ( result.mismatched++ < 6 ) {

			report.line.put ( L"  round trip: " );
			report.line.put ( text );
			report.line.put ( L" -> " );
			report.line.put ( second );
			report.line.put ( L"\n" );

		}

		return true;

	}

	result.assembled++;

	return true;

}

void isa::run_roundtrip ( const description& cpu, uint64_t seed, int32_t rounds, test_report& report, roundtrip_result& result ) {

	base::random random;

	random.seed ( seed );

	for ( int32_t round = 0; round < rounds; round++ ) {

		uint8_t bytes [ 24 ];

		for ( int32_t i = 0; i < 24; i += 8 ) {

			uint64_t word = random.next ( );

			for ( int32_t k = 0; k < 8; k++ )
				bytes [ i + k ] = static_cast < uint8_t > ( word >> ( k * 8 ) );

		}

		uint64_t address = ( random.next ( ) & 0xFFF0 ) + 0x1000;

		roundtrip_one ( cpu, bytes, 24, address, result, report );

	}

	if ( !prepare ( cpu ) || cpu.normalize )
		return;

	int32_t step = unit_bytes ( cpu );

	for ( int32_t row = 0; row < cpu.count; row++ ) {

		const compiled_entry& form = cpu.cache->entries [ row ];

		for ( int32_t sample = 0; sample < 6; sample++ ) {

			uint32_t units [ entry_units + 4 ] = { };
			uint8_t bytes [ 48 ] = { };

			for ( int32_t u = 0; u < entry_units + 4; u++ ) {

				uint32_t noise = static_cast < uint32_t > ( random.next ( ) );

				units [ u ] = u < form.units ? ( noise & ~form.mask [ u ] ) | form.match [ u ] : noise;

			}

			write_units ( cpu, units, entry_units + 4, bytes );

			uint64_t address = ( random.next ( ) & 0xFFF0 ) + 0x1000;

			roundtrip_one ( cpu, bytes, static_cast < size_t > ( step * ( entry_units + 4 ) ) < sizeof ( bytes ) ? static_cast < size_t > ( step * ( entry_units + 4 ) ) : sizeof ( bytes ), address, result, report );

		}

	}

}