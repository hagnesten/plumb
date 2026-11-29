#include "base/clock/clock.h"
#include "platform/clock/clock.h"

double base::seconds ( ) {

	return static_cast < double > ( platform::counter ( ) ) / static_cast < double > ( platform::counter_rate ( ) );

}

uint64_t base::ticks ( ) {

	return platform::counter ( );

}

void base::pause ( int32_t milliseconds ) {

	platform::sleep ( milliseconds );

}
