#include "base/expression/expression.h"

bool base::evaluate ( const wchar_t* text, double& out ) {

	if ( !text )
		return false;

	expression_reader reader;

	reader.at = text;

	double value = expression_sum ( reader );

	expression_space ( reader );

	if ( !reader.ok || *reader.at || value != value || value - value != 0.0 )
		return false;

	out = value;

	return true;

}

void base::expression_space ( expression_reader& reader ) {

	while ( *reader.at == L' ' || *reader.at == L'\t' )
		reader.at++;

}

double base::expression_sum ( expression_reader& reader ) {

	double value = expression_product ( reader );

	for ( ;; ) {

		expression_space ( reader );

		wchar_t sign = *reader.at;

		if ( !reader.ok || ( sign != L'+' && sign != L'-' ) )
			return value;

		reader.at++;

		double next = expression_product ( reader );

		value = sign == L'+' ? value + next : value - next;

	}

}

double base::expression_product ( expression_reader& reader ) {

	double value = expression_factor ( reader );

	for ( ;; ) {

		expression_space ( reader );

		wchar_t sign = *reader.at;

		if ( !reader.ok || ( sign != L'*' && sign != L'/' && sign != L'%' ) )
			return value;

		reader.at++;

		double next = expression_factor ( reader );

		if ( sign == L'*' )
			value *= next;
		else if ( next == 0.0 )
			reader.ok = false;
		else if ( sign == L'/' )
			value /= next;
		else
			value -= next * static_cast < double > ( static_cast < int64_t > ( value / next ) );

	}

}

double base::expression_factor ( expression_reader& reader ) {

	expression_space ( reader );

	if ( ++reader.depth > expression_depth_limit ) {

		reader.ok = false;

		return 0.0;

	}

	double value = 0.0;

	if ( *reader.at == L'-' || *reader.at == L'+' ) {

		bool negative = *reader.at == L'-';

		reader.at++;
		value = expression_factor ( reader );
		value = negative ? -value : value;

	} else if ( *reader.at == L'(' ) {

		reader.at++;
		value = expression_sum ( reader );
		expression_space ( reader );

		if ( *reader.at == L')' )
			reader.at++;
		else
			reader.ok = false;

	} else
		value = expression_number ( reader );

	reader.depth--;

	return value;

}

double base::expression_number ( expression_reader& reader ) {

	double value = 0.0;
	double scale = 1.0;
	bool digits = false;
	bool point = false;

	for ( ;; reader.at++ ) {

		wchar_t letter = *reader.at;

		if ( letter >= L'0' && letter <= L'9' ) {

			digits = true;

			if ( point ) {

				scale *= 0.1;
				value += static_cast < double > ( letter - L'0' ) * scale;

			} else
				value = value * 10.0 + static_cast < double > ( letter - L'0' );

		} else if ( letter == L'.' && !point )
			point = true;
		else
			break;

	}

	if ( !digits ) {

		reader.ok = false;

		return 0.0;

	}

	if ( *reader.at == L'e' || *reader.at == L'E' ) {

		const wchar_t* back = reader.at;
		bool negative = false;
		int32_t exponent = 0;
		bool any = false;

		reader.at++;

		if ( *reader.at == L'-' || *reader.at == L'+' )
			negative = *reader.at++ == L'-';

		while ( *reader.at >= L'0' && *reader.at <= L'9' && exponent < 400 ) {

			exponent = exponent * 10 + static_cast < int32_t > ( *reader.at++ - L'0' );
			any = true;

		}

		if ( !any )
			reader.at = back;

		for ( int32_t i = 0; any && i < exponent; i++ )
			value = negative ? value / 10.0 : value * 10.0;

	}

	return value;

}