#include "inspect/report/report.h"

void inspect::add_heading ( info_report& out, const wchar_t* title ) {

	info_row& row = out.rows.emplace ( );

	row.kind = row_kind::HEADING;
	row.name.set ( title );

}

void inspect::add_text ( info_report& out, const wchar_t* text ) {

	info_row& row = out.rows.emplace ( );

	row.kind = row_kind::TEXT;
	row.name.set ( text );

}

inspect::info_row& inspect::add_field ( info_report& out, const wchar_t* name, const wchar_t* value, const wchar_t* meaning ) {

	info_row& row = out.rows.emplace ( );

	row.name.set ( name );
	row.value.set ( value ? value : L"" );
	row.meaning.set ( meaning ? meaning : L"" );

	return row;

}

inspect::info_row& inspect::add_number ( info_report& out, const wchar_t* name, uint64_t value, int32_t digits, const wchar_t* meaning ) {

	base::writer text;

	text.hex ( value, digits );

	return add_field ( out, name, text.text ( ), meaning );

}

inspect::info_row& inspect::add_raw ( info_report& out, const byte_view& view, const wchar_t* name, uint64_t offset, uint32_t size, const wchar_t* meaning ) {

	uint64_t value = size == 1 ? u8 ( view, offset ) : ( size == 2 ? u16 ( view, offset ) : ( size == 4 ? u32 ( view, offset ) : u64 ( view, offset ) ) );
	info_row& row = add_number ( out, name, value, static_cast < int32_t > ( size * 2 ), meaning );

	row.offset = offset;
	row.size = size;
	row.located = true;

	return row;

}

bool inspect::in_range ( const byte_view& view, uint64_t offset, uint64_t size ) {

	return offset <= view.size && size <= view.size - offset;

}

uint8_t inspect::u8 ( const byte_view& view, uint64_t offset ) {

	return in_range ( view, offset, 1 ) ? view.data [ offset ] : 0;

}

uint16_t inspect::u16 ( const byte_view& view, uint64_t offset, bool big ) {

	if ( !in_range ( view, offset, 2 ) )
		return 0;

	const uint8_t* at = view.data + offset;

	return static_cast < uint16_t > ( big ? ( at [ 0 ] << 8 ) | at [ 1 ] : at [ 0 ] | ( at [ 1 ] << 8 ) );

}

uint32_t inspect::u32 ( const byte_view& view, uint64_t offset, bool big ) {

	if ( !in_range ( view, offset, 4 ) )
		return 0;

	const uint8_t* at = view.data + offset;

	if ( big )
		return static_cast < uint32_t > ( ( at [ 0 ] << 24 ) | ( at [ 1 ] << 16 ) | ( at [ 2 ] << 8 ) | at [ 3 ] );

	return static_cast < uint32_t > ( at [ 0 ] | ( at [ 1 ] << 8 ) | ( at [ 2 ] << 16 ) | ( at [ 3 ] << 24 ) );

}

uint64_t inspect::u64 ( const byte_view& view, uint64_t offset, bool big ) {

	uint64_t low = u32 ( view, offset + ( big ? 4 : 0 ), big );
	uint64_t high = u32 ( view, offset + ( big ? 0 : 4 ), big );

	return low | ( high << 32 );

}

void inspect::ascii_at ( const byte_view& view, uint64_t offset, uint64_t room, base::writer& out ) {

	for ( uint64_t i = 0; i < room && in_range ( view, offset + i, 1 ); i++ ) {

		uint8_t c = view.data [ offset + i ];

		if ( !c )
			break;

		out.add ( c >= 32 && c < 127 ? static_cast < wchar_t > ( c ) : L'.' );

	}

}

void inspect::flag_names ( uint64_t value, const uint64_t* bits, const wchar_t* const* names, int32_t count, base::writer& out ) {

	bool any = false;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( !( value & bits [ i ] ) )
			continue;

		if ( any )
			out.add ( L" | " );

		out.add ( names [ i ] );
		any = true;

	}

	if ( !any )
		out.add ( L"none" );

}

void inspect::unix_time ( uint64_t seconds, base::writer& out ) {

	int64_t days = static_cast < int64_t > ( seconds / 86400 );
	int64_t rest = static_cast < int64_t > ( seconds % 86400 );
	int64_t z = days + 719468;
	int64_t era = z / 146097;
	int64_t doe = z - era * 146097;
	int64_t yoe = ( doe - doe / 1460 + doe / 36524 - doe / 146096 ) / 365;
	int64_t y = yoe + era * 400;
	int64_t doy = doe - ( 365 * yoe + yoe / 4 - yoe / 100 );
	int64_t mp = ( 5 * doy + 2 ) / 153;
	int64_t d = doy - ( 153 * mp + 2 ) / 5 + 1;
	int64_t m = mp < 10 ? mp + 3 : mp - 9;

	y += m <= 2 ? 1 : 0;

	auto two = [ & ] ( int64_t value ) {

		if ( value < 10 )
			out.add ( L"0" );

		out.number ( value );

	};

	out.number ( y ).add ( L"-" );
	two ( m );
	out.add ( L"-" );
	two ( d );
	out.add ( L" " );
	two ( rest / 3600 );
	out.add ( L":" );
	two ( rest / 60 % 60 );
	out.add ( L":" );
	two ( rest % 60 );
	out.add ( L" UTC" );

}
