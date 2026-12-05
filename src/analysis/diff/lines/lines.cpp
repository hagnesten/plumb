#include "analysis/diff/lines/lines.h"

uint64_t analysis::line_hash ( const wchar_t* text, int32_t length ) {

	uint64_t hash = 0xCBF29CE484222325ull;

	auto mix = [ & ] ( wchar_t ch ) {

		hash ^= static_cast < uint64_t > ( ch );
		hash *= 0x100000001B3ull;

	};

	auto hex_digit = [ ] ( wchar_t ch ) {

		return ( ch >= L'0' && ch <= L'9' ) || ( ch >= L'A' && ch <= L'F' ) || ( ch >= L'a' && ch <= L'f' );

	};

	auto word_char = [ ] ( wchar_t ch ) {

		return ( ch >= L'0' && ch <= L'9' ) || ( ch >= L'A' && ch <= L'Z' ) || ( ch >= L'a' && ch <= L'z' ) || ch == L'_';

	};

	int32_t i = 0;

	while ( i < length ) {

		wchar_t ch = text [ i ];

		if ( ch == L' ' || ch == L'\t' ) {

			i++;

			continue;

		}

		if ( !word_char ( ch ) ) {

			mix ( ch );
			i++;

			continue;

		}

		int32_t end = i;

		while ( end < length && word_char ( text [ end ] ) )
			end++;

		int32_t keep = end;

		if ( end - i > 2 && text [ i ] == L'0' && ( text [ i + 1 ] == L'x' || text [ i + 1 ] == L'X' ) ) {

			int32_t digits = end - i - 2;
			bool all = true;

			for ( int32_t k = i + 2; k < end && all; k++ )
				all = hex_digit ( text [ k ] ) || text [ k ] == L'u' || text [ k ] == L'i' || text [ k ] == L'L' || ( text [ k ] >= L'0' && text [ k ] <= L'9' );

			if ( all && digits >= 8 )
				keep = i + 2;

		} else {

			int32_t mark = end;

			while ( mark > i && hex_digit ( text [ mark - 1 ] ) )
				mark--;

			if ( mark > i && text [ mark - 1 ] == L'_' && end - mark >= 6 )
				keep = mark;

		}

		for ( int32_t k = i; k < keep; k++ )
			mix ( text [ k ] );

		if ( keep != end )
			mix ( L'#' );

		mix ( L' ' );
		i = end;

	}

	return hash;

}

void analysis::align_lines ( const base::list < uint64_t >& left, const base::list < uint64_t >& right, base::list < line_pair >& out ) {

	out.clear ( );

	int32_t n = left.count ( );
	int32_t m = right.count ( );
	int32_t head = 0;

	while ( head < n && head < m && left [ static_cast < size_t > ( head ) ] == right [ static_cast < size_t > ( head ) ] )
		head++;

	int32_t tail = 0;

	while ( tail < n - head && tail < m - head && left [ static_cast < size_t > ( n - 1 - tail ) ] == right [ static_cast < size_t > ( m - 1 - tail ) ] )
		tail++;

	int32_t a = n - head - tail;
	int32_t b = m - head - tail;
	base::list < uint8_t > steps;

	if ( static_cast < int64_t > ( a ) * static_cast < int64_t > ( b ) <= 4000000 ) {

		base::list < uint16_t > table;
		int32_t width = b + 1;

		table.fill ( static_cast < size_t > ( ( a + 1 ) * width ), 0 );

		for ( int32_t i = a - 1; i >= 0; i-- ) {

			for ( int32_t j = b - 1; j >= 0; j-- ) {

				uint16_t& cell = table [ static_cast < size_t > ( i * width + j ) ];

				if ( left [ static_cast < size_t > ( head + i ) ] == right [ static_cast < size_t > ( head + j ) ] )
					cell = static_cast < uint16_t > ( table [ static_cast < size_t > ( ( i + 1 ) * width + j + 1 ) ] + 1 );
				else {

					uint16_t down = table [ static_cast < size_t > ( ( i + 1 ) * width + j ) ];
					uint16_t across = table [ static_cast < size_t > ( i * width + j + 1 ) ];

					cell = down > across ? down : across;

				}

			}

		}

		int32_t i = 0;
		int32_t j = 0;

		while ( i < a || j < b ) {

			if ( i < a && j < b && left [ static_cast < size_t > ( head + i ) ] == right [ static_cast < size_t > ( head + j ) ] ) {

				steps.push ( 0 );
				i++;
				j++;

			} else if ( j >= b || ( i < a && table [ static_cast < size_t > ( ( i + 1 ) * width + j ) ] >= table [ static_cast < size_t > ( i * width + j + 1 ) ] ) ) {

				steps.push ( 1 );
				i++;

			} else {

				steps.push ( 2 );
				j++;

			}

		}

	} else {

		for ( int32_t i = 0; i < a; i++ )
			steps.push ( 1 );

		for ( int32_t j = 0; j < b; j++ )
			steps.push ( 2 );

	}

	for ( int32_t k = 0; k < head; k++ ) {

		line_pair& row = out.emplace ( );

		row.left = k;
		row.right = k;

	}

	int32_t li = head;
	int32_t ri = head;
	int32_t at = 0;
	int32_t total = steps.count ( );

	while ( at < total ) {

		if ( steps [ static_cast < size_t > ( at ) ] == 0 ) {

			line_pair& row = out.emplace ( );

			row.left = li++;
			row.right = ri++;
			at++;

			continue;

		}

		int32_t removed = 0;
		int32_t added = 0;

		while ( at < total && steps [ static_cast < size_t > ( at ) ] != 0 ) {

			if ( steps [ static_cast < size_t > ( at ) ] == 1 )
				removed++;
			else
				added++;

			at++;

		}

		int32_t both = removed < added ? removed : added;

		for ( int32_t k = 0; k < both; k++ ) {

			line_pair& row = out.emplace ( );

			row.left = li + k;
			row.right = ri + k;
			row.kind = line_change::CHANGED;

		}

		for ( int32_t k = both; k < removed; k++ ) {

			line_pair& row = out.emplace ( );

			row.left = li + k;
			row.kind = line_change::REMOVED;

		}

		for ( int32_t k = both; k < added; k++ ) {

			line_pair& row = out.emplace ( );

			row.right = ri + k;
			row.kind = line_change::ADDED;

		}

		li += removed;
		ri += added;

	}

	for ( int32_t k = 0; k < tail; k++ ) {

		line_pair& row = out.emplace ( );

		row.left = li++;
		row.right = ri++;

	}

}

analysis::line_counts analysis::count_changes ( const base::list < line_pair >& rows ) {

	line_counts counts;

	for ( const line_pair& row : rows ) {

		switch ( row.kind ) {

			case line_change::SAME: counts.same++; break;
			case line_change::CHANGED: counts.changed++; break;
			case line_change::REMOVED: counts.removed++; break;
			case line_change::ADDED: counts.added++; break;

		}

	}

	return counts;

}
