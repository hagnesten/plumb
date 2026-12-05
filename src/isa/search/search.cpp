#include "isa/search/search.h"
#include "isa/matcher/matcher.h"
#include "isa/printer/printer.h"
#include "base/sort/sort.h"

static isa::shape_cache shapes;

void isa::make_shape ( const char* text, text_shape& out ) {

	out = text_shape ( );

	uint64_t hash = 1469598103934665603ull;
	uint64_t loose = 1469598103934665603ull;
	char previous = 0;
	int32_t depth = 0;
	int32_t commas = 0;

	auto mix = [ & ] ( char c ) {

		hash = ( hash ^ static_cast < uint8_t > ( c ) ) * 1099511628211ull;
		previous = c;

		if ( out.length < 127 )
			out.text [ out.length++ ] = c;

		if ( c == '(' || c == '[' ) {

			depth++;
			commas = 0;

		} else if ( ( c == ')' || c == ']' ) && depth > 0 ) {

			depth--;
			commas = 0;

		} else if ( c == ',' && depth > 0 )
			commas++;

		if ( depth > 0 && commas >= 2 ) {

			if ( c == ',' && commas == 2 )
				loose = ( loose ^ static_cast < uint8_t > ( '*' ) ) * 1099511628211ull;

			return;

		}

		loose = ( loose ^ static_cast < uint8_t > ( c ) ) * 1099511628211ull;

	};

	for ( int32_t i = 0; text [ i ]; ) {

		char c = fold_char ( text [ i ] );

		if ( c == ' ' || c == '\t' ) {

			int32_t next = skip_spaces ( text, i );

			char after = text [ next ];
			bool signed_number = ( after == '-' || after == '+' ) && ( ( text [ next + 1 ] >= '0' && text [ next + 1 ] <= '9' ) || text [ next + 1 ] == '$' );

			if ( word_char ( previous ) && ( word_char ( after ) || signed_number ) )
				mix ( ' ' );
			else
				previous = ' ';

			i = next;

			continue;

		}

		bool sign = ( c == '-' || c == '+' ) && ( ( text [ i + 1 ] >= '0' && text [ i + 1 ] <= '9' ) || text [ i + 1 ] == '$' );
		bool digit = c >= '0' && c <= '9';
		bool dollar = c == '$' && word_char ( text [ i + 1 ] );

		if ( ( sign || digit || dollar ) && !word_char ( previous ) ) {

			int32_t at = i;
			int64_t value = 0;

			if ( parse_assembly_number ( text, at, value ) ) {

				if ( out.count < shape_numbers )
					out.numbers [ out.count++ ] = value;
				else
					out.broken = true;

				mix ( '#' );
				i = at;

				continue;

			}

		}

		mix ( c );
		i++;

	}

	out.hash = hash;
	out.loose = loose;

}

void isa::make_shape_wide ( const wchar_t* text, text_shape& out ) {

	char narrow [ 256 ];
	int32_t n = 0;

	for ( int32_t i = 0; text [ i ] && n < 255; i++ )
		narrow [ n++ ] = text [ i ] < 128 ? static_cast < char > ( text [ i ] ) : '?';

	narrow [ n ] = 0;
	make_shape ( narrow, out );

}

const isa::shape_index* isa::shape_index_for ( const description& cpu ) {

	if ( cpu.unit_bits > 16 || cpu.normalize || !prepare ( cpu ) )
		return nullptr;

	shapes.guard.enter ( );

	for ( int32_t i = 0; i < shapes.count; i++ ) {

		if ( shapes.items [ i ].cpu == &cpu ) {

			shapes.guard.leave ( );

			return &shapes.items [ i ];

		}

	}

	if ( shapes.count >= 32 ) {

		shapes.guard.leave ( );

		return nullptr;

	}

	int32_t total = 1 << cpu.unit_bits;
	shape_index& made = shapes.items [ shapes.count ];

	made.cpu = &cpu;
	made.rows = static_cast < shape_row* > ( runtime_allocate_zero ( sizeof ( shape_row ) * static_cast < size_t > ( total ) ) );
	made.count = 0;

	for ( int32_t unit = 0; unit < total && made.rows; unit++ ) {

		uint8_t bytes [ 24 ] = { };
		uint32_t word = static_cast < uint32_t > ( unit );
		instruction ins;
		text_shape shape;

		write_units ( cpu, &word, 1, bytes );

		if ( !shape_decode ( cpu, bytes, 24, 0x1000, ins, shape ) )
			continue;

		made.rows [ made.count ].hash = shape.loose;
		made.rows [ made.count ].unit = word;
		made.count++;

	}

	if ( made.rows )
		base::sort ( made.rows, made.count, [ ] ( const shape_row& a, const shape_row& b ) { return a.hash < b.hash || ( a.hash == b.hash && a.unit < b.unit ); } );

	shapes.count++;
	shapes.guard.leave ( );

	return &made;

}

bool isa::shape_decode ( const description& cpu, const uint8_t* bytes, int32_t size, uint64_t address, instruction& ins, text_shape& shape ) {

	if ( !decode ( cpu, bytes, static_cast < size_t > ( size ), address, ins ) )
		return false;

	wchar_t text [ 200 ];

	format_text ( ins, text, 200 );

	for ( int32_t i = 0; text [ i ]; i++ ) {

		if ( text [ i ] == L'?' )
			return false;

	}

	make_shape_wide ( text, shape );

	return !shape.broken;

}

bool isa::solve_extension ( const description& cpu, uint8_t* bytes, int32_t first, int32_t length, uint64_t address, const text_shape& want ) {

	instruction ins;
	text_shape shape;

	auto matches = [ & ] ( ) {

		if ( !shape_decode ( cpu, bytes, length, address, ins, shape ) || ins.length != length || shape.hash != want.hash || shape.count != want.count )
			return false;

		for ( int32_t k = 0; k < shape.count; k++ ) {

			if ( wrap_delta ( cpu, shape.numbers [ k ] - want.numbers [ k ] ) )
				return false;

		}

		return true;

	};

	if ( first >= length )
		return matches ( );

	for ( int32_t i = first; i < length; i++ )
		bytes [ i ] = 0;

	int32_t bits = ( length - first ) * 8;

	if ( bits > 64 )
		return false;

	bool shaped = shape_decode ( cpu, bytes, length, address, ins, shape ) && ins.length == length && shape.hash == want.hash && shape.count == want.count;

	if ( !shaped ) {

		int32_t shaping [ 64 ];
		int32_t shaping_count = 0;

		for ( int32_t b = 0; b < bits; b++ ) {

			uint8_t mask = static_cast < uint8_t > ( 1u << ( b & 7 ) );
			int32_t at = first + b / 8;
			uint64_t before = shape.hash;

			bytes [ at ] ^= mask;

			bool changed = !shape_decode ( cpu, bytes, length, address, ins, shape ) || shape.hash != before;

			bytes [ at ] ^= mask;

			if ( changed && ins.length == length )
				shaping [ shaping_count++ ] = b;

			shape_decode ( cpu, bytes, length, address, ins, shape );

		}

		if ( shaping_count > 12 )
			return shape_by_units ( cpu, bytes, first, length, address, want, shaping, shaping_count ) && solve_numbers ( cpu, bytes, first, length, address, want );

		for ( uint32_t combo = 1; combo < ( 1u << shaping_count ); combo++ ) {

			for ( int32_t k = 0; k < shaping_count; k++ ) {

				int32_t b = shaping [ k ];
				uint8_t mask = static_cast < uint8_t > ( 1u << ( b & 7 ) );

				bytes [ first + b / 8 ] = ( combo >> k ) & 1 ? bytes [ first + b / 8 ] | mask : bytes [ first + b / 8 ] & static_cast < uint8_t > ( ~mask );

			}

			if ( !shape_decode ( cpu, bytes, length, address, ins, shape ) || ins.length != length || shape.hash != want.hash || shape.count != want.count )
				continue;

			uint8_t trial [ 24 ] = { };

			for ( int32_t i = 0; i < length; i++ )
				trial [ i ] = bytes [ i ];

			if ( solve_numbers ( cpu, trial, first, length, address, want ) ) {

				for ( int32_t i = 0; i < length; i++ )
					bytes [ i ] = trial [ i ];

				return true;

			}

		}

		return false;

	}

	return solve_numbers ( cpu, bytes, first, length, address, want );

}

int32_t isa::shape_prefix ( const text_shape& one, const text_shape& two ) {

	int32_t k = 0;

	while ( k < one.length && k < two.length && one.text [ k ] == two.text [ k ] )
		k++;

	return k;

}

bool isa::shape_by_units ( const description& cpu, uint8_t* bytes, int32_t first, int32_t length, uint64_t address, const text_shape& want, const int32_t* shaping, int32_t count ) {

	instruction ins;
	text_shape shape;
	int32_t unit = unit_bytes ( cpu ) * 8;
	int32_t groups = ( length - first ) * 8 / unit;

	for ( int32_t g = 0; g < groups; g++ ) {

		int32_t members [ 32 ];
		int32_t size = 0;

		for ( int32_t k = 0; k < count && size < 32; k++ ) {

			if ( shaping [ k ] / unit == g )
				members [ size++ ] = shaping [ k ];

		}

		if ( !size || size > 12 )
			continue;

		uint32_t best = 0;
		int32_t best_score = shape_decode ( cpu, bytes, length, address, ins, shape ) && ins.length == length ? shape_prefix ( shape, want ) : -1;

		for ( uint32_t combo = 1; combo < ( 1u << size ); combo++ ) {

			for ( int32_t k = 0; k < size; k++ ) {

				int32_t b = members [ k ];
				uint8_t mask = static_cast < uint8_t > ( 1u << ( b & 7 ) );

				bytes [ first + b / 8 ] = ( combo >> k ) & 1 ? bytes [ first + b / 8 ] | mask : bytes [ first + b / 8 ] & static_cast < uint8_t > ( ~mask );

			}

			if ( !shape_decode ( cpu, bytes, length, address, ins, shape ) || ins.length != length )
				continue;

			int32_t score = shape_prefix ( shape, want );

			if ( score > best_score ) {

				best_score = score;
				best = combo;

			}

		}

		for ( int32_t k = 0; k < size; k++ ) {

			int32_t b = members [ k ];
			uint8_t mask = static_cast < uint8_t > ( 1u << ( b & 7 ) );

			bytes [ first + b / 8 ] = ( best >> k ) & 1 ? bytes [ first + b / 8 ] | mask : bytes [ first + b / 8 ] & static_cast < uint8_t > ( ~mask );

		}

	}

	return shape_decode ( cpu, bytes, length, address, ins, shape ) && ins.length == length && shape.hash == want.hash && shape.count == want.count;

}

bool isa::solve_numbers ( const description& cpu, uint8_t* bytes, int32_t first, int32_t length, uint64_t address, const text_shape& want ) {

	instruction ins;
	text_shape shape;
	int32_t bits = ( length - first ) * 8;

	if ( bits > 64 || !shape_decode ( cpu, bytes, length, address, ins, shape ) )
		return false;

	auto matches = [ & ] ( ) {

		if ( !shape_decode ( cpu, bytes, length, address, ins, shape ) || ins.length != length || shape.hash != want.hash || shape.count != want.count )
			return false;

		for ( int32_t k = 0; k < shape.count; k++ ) {

			if ( wrap_delta ( cpu, shape.numbers [ k ] - want.numbers [ k ] ) )
				return false;

		}

		return true;

	};

	text_shape origin = shape;
	int64_t effect [ 64 ] [ shape_numbers ] = { };
	bool usable [ 64 ] = { };

	for ( int32_t b = 0; b < bits; b++ ) {

		uint8_t mask = static_cast < uint8_t > ( 1u << ( b & 7 ) );
		int32_t at = first + b / 8;

		bytes [ at ] ^= mask;

		bool same = shape_decode ( cpu, bytes, length, address, ins, shape ) && ins.length == length && shape.hash == want.hash && shape.count == want.count;
		int32_t touched = 0;

		for ( int32_t k = 0; k < want.count && same; k++ ) {

			effect [ b ] [ k ] = wrap_delta ( cpu, shape.numbers [ k ] - origin.numbers [ k ] );
			touched += effect [ b ] [ k ] != 0;

		}

		usable [ b ] = same && touched == 1;
		bytes [ at ] ^= mask;

	}

	uint8_t start [ 24 ] = { };

	for ( int32_t i = 0; i < length && i < 24; i++ )
		start [ i ] = bytes [ i ];

	const int64_t wraps [ 7 ] = { 0, 0x10000ll, -0x10000ll, 0x100000ll, -0x100000ll, 0x100000000ll, -0x100000000ll };

	for ( int64_t adjust : wraps ) {

		for ( int32_t i = 0; i < length && i < 24; i++ )
			bytes [ i ] = start [ i ];

		if ( spread_numbers ( cpu, bytes, first, bits, want, origin, effect, usable, adjust ) && matches ( ) )
			return true;

	}

	return false;

}

bool isa::spread_numbers ( const description& cpu, uint8_t* bytes, int32_t first, int32_t bits, const text_shape& want, const text_shape& origin, const int64_t ( *effect ) [ shape_numbers ], const bool* usable, int64_t adjust ) {

	for ( int32_t k = 0; k < want.count; k++ ) {

		int64_t remain = wrap_delta ( cpu, want.numbers [ k ] - origin.numbers [ k ] ) + adjust;
		bool used [ 64 ] = { };

		if ( remain < 0 ) {

			int32_t pick = -1;

			for ( int32_t b = 0; b < bits; b++ ) {

				if ( usable [ b ] && effect [ b ] [ k ] < 0 && effect [ b ] [ k ] <= remain && ( pick < 0 || effect [ b ] [ k ] > effect [ pick ] [ k ] ) )
					pick = b;

			}

			if ( pick >= 0 ) {

				used [ pick ] = true;
				remain -= effect [ pick ] [ k ];
				bytes [ first + pick / 8 ] |= static_cast < uint8_t > ( 1u << ( pick & 7 ) );

			}

		}

		while ( remain > 0 ) {

			int32_t pick = -1;

			for ( int32_t b = 0; b < bits; b++ ) {

				if ( usable [ b ] && !used [ b ] && effect [ b ] [ k ] > 0 && effect [ b ] [ k ] <= remain && ( pick < 0 || effect [ b ] [ k ] > effect [ pick ] [ k ] ) )
					pick = b;

			}

			if ( pick < 0 )
				break;

			used [ pick ] = true;
			remain -= effect [ pick ] [ k ];
			bytes [ first + pick / 8 ] |= static_cast < uint8_t > ( 1u << ( pick & 7 ) );

		}

	}

	return true;

}

bool isa::assemble_search ( const description& cpu, const char* text, uint64_t address, assembled& out ) {

	const shape_index* index = shape_index_for ( cpu );

	if ( !index || !index->rows )
		return false;

	text_shape want;

	make_shape ( text, want );

	if ( want.broken )
		return false;

	int32_t low = 0;
	int32_t high = index->count;

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( index->rows [ middle ].hash < want.loose )
			low = middle + 1;
		else
			high = middle;

	}

	int32_t first = unit_bytes ( cpu );
	char wanted [ 200 ];
	bool fallback = false;

	normal_text ( text, wanted, 200 );

	for ( int32_t i = low; i < index->count && index->rows [ i ].hash == want.loose; i++ ) {

		uint8_t bytes [ 24 ] = { };
		uint32_t word = index->rows [ i ].unit;
		instruction ins;

		write_units ( cpu, &word, 1, bytes );

		if ( !decode ( cpu, bytes, 24, address, ins ) || ins.length > 16 )
			continue;

		if ( !solve_extension ( cpu, bytes, first, ins.length, address, want ) )
			continue;

		wchar_t shown [ 200 ];
		char narrow [ 200 ];
		char got [ 200 ];
		int32_t n = 0;

		decode ( cpu, bytes, static_cast < size_t > ( ins.length ), address, ins );
		format_text ( ins, shown, 200 );

		for ( ; shown [ n ] && n < 199; n++ )
			narrow [ n ] = shown [ n ] < 128 ? static_cast < char > ( shown [ n ] ) : '?';

		narrow [ n ] = 0;
		normal_text ( narrow, got, 200 );

		bool exact = true;

		for ( int32_t k = 0; exact && ( got [ k ] || wanted [ k ] ); k++ )
			exact = got [ k ] == wanted [ k ];

		if ( !exact && fallback )
			continue;

		for ( int32_t k = 0; k < ins.length; k++ )
			out.bytes [ k ] = bytes [ k ];

		out.length = ins.length;
		out.row = ins.row;
		fallback = true;

		if ( exact )
			return true;

	}

	return fallback;

}

void isa::normal_text ( const char* text, char* out, int32_t room ) {

	int32_t n = 0;
	char previous = 0;

	for ( int32_t i = 0; text [ i ] && n < room - 1; ) {

		if ( text [ i ] == ' ' || text [ i ] == '\t' ) {

			int32_t next = skip_spaces ( text, i );

			if ( word_char ( previous ) && word_char ( text [ next ] ) && n < room - 1 )
				out [ n++ ] = ' ';

			previous = ' ';
			i = next;

			continue;

		}

		previous = fold_char ( text [ i ] );
		out [ n++ ] = previous;
		i++;

	}

	out [ n ] = 0;

}