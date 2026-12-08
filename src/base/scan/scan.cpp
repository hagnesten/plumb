#include "base/scan/scan.h"

void base::scan_spaces ( scanner& text ) {

	while ( text.at < text.end && ( *text.at == ' ' || *text.at == '\t' || *text.at == '\r' ) )
		text.at++;

}

void base::scan_line_end ( scanner& text ) {

	while ( text.at < text.end && *text.at != '\n' )
		text.at++;

	if ( text.at < text.end )
		text.at++;

}

bool base::scan_done ( const scanner& text ) {

	return text.at >= text.end;

}

bool base::scan_line_over ( const scanner& text ) {

	return text.at >= text.end || *text.at == '\n';

}

bool base::scan_word ( scanner& text, const char* word ) {

	scan_spaces ( text );

	const char* at = text.at;

	for ( ; *word; word++, at++ )
		if ( at >= text.end || *at != *word )
			return false;

	if ( at < text.end && *at != ' ' && *at != '\t' && *at != '\r' && *at != '\n' )
		return false;

	text.at = at;

	return true;

}

bool base::scan_real ( scanner& text, double& out ) {

	scan_spaces ( text );

	const char* at = text.at;
	bool negative = at < text.end && *at == '-';

	if ( at < text.end && ( *at == '-' || *at == '+' ) )
		at++;

	uint64_t digits = 0;
	int32_t power = 0;
	int32_t kept = 0;
	bool any = false;

	while ( at < text.end && *at >= '0' && *at <= '9' ) {

		if ( kept < 18 ) {

			digits = digits * 10 + static_cast < uint64_t > ( *at - '0' );
			kept += digits ? 1 : 0;

		}
		else
			power++;

		any = true;
		at++;

	}

	if ( at < text.end && *at == '.' ) {

		at++;

		while ( at < text.end && *at >= '0' && *at <= '9' ) {

			if ( kept < 18 ) {

				digits = digits * 10 + static_cast < uint64_t > ( *at - '0' );
				kept += digits ? 1 : 0;
				power--;

			}

			any = true;
			at++;

		}

	}

	if ( !any )
		return false;

	if ( at < text.end && ( *at == 'e' || *at == 'E' ) ) {

		const char* mark = at;
		bool down = false;
		int32_t exponent = 0;
		bool exponent_any = false;

		at++;

		if ( at < text.end && ( *at == '-' || *at == '+' ) )
			down = *at++ == '-';

		while ( at < text.end && *at >= '0' && *at <= '9' ) {

			exponent = exponent < 10000 ? exponent * 10 + ( *at - '0' ) : exponent;
			exponent_any = true;
			at++;

		}

		if ( exponent_any )
			power += down ? -exponent : exponent;
		else
			at = mark;

	}

	double value = static_cast < double > ( digits );
	double scale = 1.0;
	int32_t steps = power < 0 ? -power : power;

	for ( int32_t i = 0; i < steps && i < 400; i++ )
		scale *= 10.0;

	value = power < 0 ? value / scale : value * scale;
	out = negative ? -value : value;
	text.at = at;

	return true;

}

bool base::scan_float ( scanner& text, float& out ) {

	double value = 0.0;

	if ( !scan_real ( text, value ) )
		return false;

	out = static_cast < float > ( value );

	return true;

}

bool base::scan_int ( scanner& text, int32_t& out ) {

	scan_spaces ( text );

	const char* at = text.at;
	bool negative = at < text.end && *at == '-';
	int64_t value = 0;
	bool any = false;

	if ( at < text.end && ( *at == '-' || *at == '+' ) )
		at++;

	while ( at < text.end && *at >= '0' && *at <= '9' ) {

		value = value < 0x7FFFFFFF ? value * 10 + ( *at - '0' ) : value;
		any = true;
		at++;

	}

	if ( !any )
		return false;

	out = static_cast < int32_t > ( negative ? -value : value );
	text.at = at;

	return true;

}

int32_t base::scan_token ( scanner& text, char* out, int32_t room ) {

	scan_spaces ( text );

	int32_t length = 0;
	bool quoted = text.at < text.end && *text.at == '"';

	if ( quoted )
		text.at++;

	while ( text.at < text.end && *text.at != '\n' && *text.at != '\r' && ( quoted ? *text.at != '"' : ( *text.at != ' ' && *text.at != '\t' ) ) ) {

		if ( length < room - 1 )
			out [ length++ ] = *text.at;

		text.at++;

	}

	if ( quoted && text.at < text.end && *text.at == '"' )
		text.at++;

	if ( room > 0 )
		out [ length ] = 0;

	return length;

}