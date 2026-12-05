#include "ui/core/status/status.h"
#include "base/clock/clock.h"

void ui::status_line::set ( const wchar_t* value ) {

	words.set ( value );
	at = base::seconds ( );

}

const wchar_t* ui::status_line::get ( ) const {

	return words.get ( );

}

bool ui::status_line::empty ( ) const {

	return words.empty ( ) || alpha ( base::seconds ( ) ) <= 0.0f;

}

float ui::status_line::alpha ( double now ) const {

	if ( words.empty ( ) )
		return 0.0f;

	double age = now - at;

	if ( age < status_life - status_fade )
		return 1.0f;

	if ( age >= status_life )
		return 0.0f;

	return static_cast < float > ( ( status_life - age ) / status_fade );

}

double ui::status_line::remaining ( double now ) const {

	if ( words.empty ( ) )
		return -1.0;

	double age = now - at;

	if ( age >= status_life )
		return -1.0;

	if ( age < status_life - status_fade )
		return status_life - status_fade - age + 0.01;

	return 0.05;

}
