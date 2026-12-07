#include "plugins/kit/kit.h"
#include "base/strings/strings.h"

bool plugin::words::next ( wchar_t* out, int32_t room ) {

	out [ 0 ] = 0;

	if ( !cursor )
		return false;

	while ( *cursor == L' ' || *cursor == L'\t' )
		cursor++;

	if ( !*cursor )
		return false;

	int32_t length = 0;

	while ( *cursor && *cursor != L' ' && *cursor != L'\t' && length < room - 1 )
		out [ length++ ] = *cursor++;

	out [ length ] = 0;

	return true;

}

double plugin::words::number ( ) {

	wchar_t token [ 64 ];
	double value = 0.0;

	if ( next ( token, 64 ) )
		base::parse_real ( token, value );

	return value;

}

int64_t plugin::words::whole ( ) {

	wchar_t token [ 64 ];
	int64_t value = 0;

	if ( next ( token, 64 ) )
		base::parse_integer ( token, value );

	return value;

}

void plugin::kit::bind ( host& owner_host, const char* salt ) {

	owner = &owner_host;
	gpu = &owner_host;
	salt_hash = 0xCBF29CE484222325ull;

	for ( const char* at = salt; at && *at; at++ ) {

		salt_hash ^= static_cast < uint8_t > ( *at );
		salt_hash *= 0x100000001B3ull;

	}

	sync ( );

}

void plugin::kit::sync ( ) {

	if ( !owner )
		return;

	const input& now = owner->now ( );

	mouse = now.mouse;
	press_at = now.press_at;
	mouse_down = now.mouse_down;
	press_event = now.press_event;
	mouse_inside = now.mouse_inside;
	key_shift = now.shift;
	key_control = now.control;
	key_alt = now.alt;
	clock = now.clock;
	dpi = now.dpi;
	keys_held = now.held;

}

uint64_t plugin::kit::make_id ( const char* name, int64_t index ) const {

	uint64_t hash = salt_hash;

	for ( ; name && *name; name++ ) {

		hash ^= static_cast < uint8_t > ( *name );
		hash *= 0x100000001B3ull;

	}

	hash ^= static_cast < uint64_t > ( index ) * 0x9E3779B97F4A7C15ull;
	hash *= 0x100000001B3ull;

	return hash ? hash : 1;

}