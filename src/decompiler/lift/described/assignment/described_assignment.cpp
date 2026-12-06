#include "decompiler/lift/described/assignment/described_assignment.h"
#include "base/strings/strings.h"

bool decompiler::described_assignment ( const char* text, int32_t length, char* key, int32_t key_room, char* body, int32_t body_room ) {

	char clean [ 192 ];
	int32_t n = 0;

	for ( int32_t i = 0; i < length && n < 191; i++ ) {

		if ( text [ i ] == ';' )
			return false;

		if ( base::starts_with ( text + i, length - i, ".new" ) ) {

			i += 3;

			continue;

		}

		if ( base::starts_with ( text + i, length - i, ":nt" ) && ( i + 3 >= length || text [ i + 3 ] == ' ' ) ) {

			i += 2;

			continue;

		}

		if ( base::starts_with ( text + i, length - i, ":t" ) && ( i + 2 >= length || text [ i + 2 ] == ' ' ) ) {

			i += 1;

			continue;

		}

		clean [ n++ ] = text [ i ];

	}

	clean [ n ] = 0;

	int32_t key_used = 0;
	int32_t body_used = 0;

	key [ 0 ] = 0;
	body [ 0 ] = 0;

	if ( base::starts_with ( clean, n, "if (" ) ) {

		int32_t close = base::closing_paren ( clean, n, 3 );

		if ( close < 0 || !base::starts_with ( clean + close + 1, n - close - 1, " jump " ) )
			return false;

		int32_t from = 4;
		bool negate = clean [ from ] == '!';

		if ( negate )
			from++;

		int32_t open = from;

		while ( open < close && clean [ open ] != '(' )
			open++;

		if ( !base::append_text ( key, key_room, key_used, negate ? "ifnot." : "if." ) )
			return false;

		if ( open < close ) {

			int32_t inner = base::closing_paren ( clean, n, open );

			if ( inner != close - 1 )
				return false;

			return base::append_text ( key, key_room, key_used, clean + from, open - from ) && base::append_text ( body, body_room, body_used, clean + open + 1, inner - open - 1 );

		}

		return base::append_text ( key, key_room, key_used, "jump" ) && base::append_text ( body, body_room, body_used, clean + from, close - from );

	}

	int32_t equals = 0;

	while ( equals + 2 < n && !( clean [ equals ] == ' ' && clean [ equals + 1 ] == '=' && clean [ equals + 2 ] == ' ' ) )
		equals++;

	if ( equals + 2 >= n )
		return false;

	const char* right = clean + equals + 3;
	int32_t right_length = n - equals - 3;

	if ( base::starts_with ( clean, n, "mem" ) ) {

		int32_t open = 0;

		while ( open < equals && clean [ open ] != '(' )
			open++;

		int32_t close = open < equals ? base::closing_paren ( clean, n, open ) : -1;

		if ( close != equals - 1 )
			return false;

		return base::append_text ( key, key_room, key_used, clean, open ) && base::append_text ( key, key_room, key_used, "=" ) && base::append_text ( body, body_room, body_used, clean + open, close - open + 1 ) && base::append_text ( body, body_room, body_used, ", " ) && base::append_text ( body, body_room, body_used, right, right_length );

	}

	int32_t open = 0;

	while ( open < right_length && right [ open ] != '(' )
		open++;

	if ( open == right_length ) {

		for ( int32_t i = 0; i < right_length; i++ ) {

			if ( right [ i ] == ' ' )
				return false;

		}

		return base::append_text ( key, key_room, key_used, "=" ) && base::append_text ( body, body_room, body_used, clean, equals ) && base::append_text ( body, body_room, body_used, ", " ) && base::append_text ( body, body_room, body_used, right, right_length );

	}

	int32_t close = base::closing_paren ( right, right_length, open );

	if ( close != right_length - 1 || open == 0 )
		return false;

	if ( !base::append_text ( key, key_room, key_used, right, open ) || !base::append_text ( body, body_room, body_used, clean, equals ) || !base::append_text ( body, body_room, body_used, ", " ) )
		return false;

	if ( base::starts_with ( right, right_length, "mem" ) )
		return base::append_text ( body, body_room, body_used, right + open, close - open + 1 );

	return base::append_text ( body, body_room, body_used, right + open + 1, close - open - 1 );

}