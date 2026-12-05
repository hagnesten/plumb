#include "ui/style/fit/fit.h"

int32_t ui::name_tail_start ( const wchar_t* text, int32_t length ) {

	int32_t limit = length;

	for ( int32_t i = 0; i < length; i++ ) {

		if ( text [ i ] == L'(' ) {

			limit = i;

			break;

		}

	}

	for ( int32_t i = limit - 1; i > 0; i-- ) {

		wchar_t here = text [ i ];
		wchar_t before = text [ i - 1 ];

		if ( ( here == L'>' && before == L'-' ) || ( here == L':' && before == L':' ) || ( here == L'$' && before == L'$' ) )
			return i - 1;

		if ( here == L'.' || here == L'/' || here == L';' || here == L'$' )
			return i;

	}

	return -1;

}

void ui::fit_compose ( const wchar_t* text, int32_t head, int32_t tail, const wchar_t* rest, int32_t rest_length, wchar_t* out ) {

	int32_t n = 0;

	for ( int32_t i = 0; i < head; i++ )
		out [ n++ ] = text [ i ];

	if ( head < tail )
		out [ n++ ] = 0x2026;

	for ( int32_t i = 0; i < rest_length; i++ )
		out [ n++ ] = rest [ i ];

	out [ n ] = 0;

}

int32_t ui::fit_head ( render::canvas& c, const wchar_t* text, int32_t tail, const wchar_t* rest, int32_t rest_length, render::font role, float room, wchar_t* out ) {

	fit_compose ( text, 0, tail, rest, rest_length, out );

	if ( c.measure ( out, role ) > room )
		return -1;

	int32_t low = 0;
	int32_t high = tail;

	while ( low < high ) {

		int32_t middle = ( low + high + 1 ) / 2;

		fit_compose ( text, middle, tail, rest, rest_length, out );

		if ( c.measure ( out, role ) <= room )
			low = middle;
		else
			high = middle - 1;

	}

	return low;

}

bool ui::fit_name_middle ( render::canvas& c, const wchar_t* text, render::font role, float room, wchar_t* out, int32_t capacity ) {

	int32_t length = 0;

	while ( text [ length ] )
		length++;

	if ( room <= 0.0f || length + 2 > capacity || length > 198 || c.measure ( text, role ) <= room )
		return false;

	int32_t tail = name_tail_start ( text, length );

	if ( tail <= 0 )
		return false;

	wchar_t full [ 200 ];
	wchar_t brief [ 200 ];
	int32_t full_length = 0;
	int32_t brief_length = 0;
	int32_t open = -1;

	for ( int32_t i = tail; i < length; i++ ) {

		if ( open < 0 && text [ i ] == L'(' )
			open = full_length;

		full [ full_length++ ] = text [ i ];

	}

	full [ full_length ] = 0;

	if ( open >= 0 && open + 3 < full_length ) {

		for ( int32_t i = 0; i <= open; i++ )
			brief [ brief_length++ ] = full [ i ];

		brief [ brief_length++ ] = 0x2026;
		brief [ brief_length++ ] = L')';

	}

	brief [ brief_length ] = 0;

	int32_t head_full = fit_head ( c, text, tail, full, full_length, role, room, out );
	int32_t head_brief = brief_length ? fit_head ( c, text, tail, brief, brief_length, role, room, out ) : -1;

	if ( head_full < 0 && head_brief < 0 )
		return false;

	bool use_brief = head_brief >= 0 && ( head_full < 0 || ( head_brief == tail && head_full < tail ) || head_full < 4 );

	if ( use_brief )
		fit_compose ( text, head_brief, tail, brief, brief_length, out );
	else
		fit_compose ( text, head_full, tail, full, full_length, out );

	return true;

}