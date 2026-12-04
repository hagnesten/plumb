#include "fitting/guess/guess.h"

void fitting::prepare_guess ( guess_context& context, const gauge::source& from ) {

	context.from = &from;
	context.pointer_size = from.pointer_size;
	context.regions.clear ( );

	if ( from.regions )
		from.regions ( from.context, context.regions );

}

int32_t fitting::region_of ( const guess_context& context, uint64_t value ) {

	int32_t low = 0;
	int32_t high = context.regions.count ( );

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( context.regions [ static_cast < size_t > ( middle ) ].base <= value )
			low = middle + 1;
		else
			high = middle;

	}

	if ( !low )
		return -1;

	const gauge::region& area = context.regions [ static_cast < size_t > ( low - 1 ) ];

	return value - area.base < area.size ? low - 1 : -1;

}

bool fitting::plausible_float ( uint32_t bits ) {

	uint32_t exponent = ( bits >> 23 ) & 0xFF;

	return bits && exponent >= 127 - 12 && exponent <= 127 + 24;

}

bool fitting::plausible_double ( uint64_t bits ) {

	uint64_t exponent = ( bits >> 52 ) & 0x7FF;

	return bits && exponent >= 1023 - 12 && exponent <= 1023 + 40;

}

bool fitting::printable_run ( const uint8_t* bytes, int32_t size, int32_t& length ) {

	length = 0;

	while ( length < size && bytes [ length ] >= 0x20 && bytes [ length ] < 0x7F )
		length++;

	if ( length < 4 )
		return false;

	for ( int32_t i = length; i < size; i++ ) {

		if ( bytes [ i ] && ( bytes [ i ] < 0x20 || bytes [ i ] >= 0x7F ) )
			return false;

	}

	return true;

}

bool fitting::wide_run ( const uint8_t* bytes, int32_t size, int32_t& length ) {

	length = 0;

	while ( length * 2 + 1 < size && bytes [ length * 2 ] >= 0x20 && bytes [ length * 2 ] < 0x7F && !bytes [ length * 2 + 1 ] )
		length++;

	return length >= 4;

}

fitting::kind fitting::guess_pointer ( const guess_context& context, uint64_t value, bool first, int32_t& entries ) {

	entries = 0;

	int32_t area = region_of ( context, value );

	if ( area < 0 )
		return kind::HEX64;

	if ( context.regions [ static_cast < size_t > ( area ) ].executable )
		return kind::FUNCTION;

	int32_t width = context.pointer_size;
	uint8_t bytes [ 64 * 8 ] = { };
	bool readable = context.from->read && context.from->read ( context.from->context, value, bytes, 64 );

	if ( !readable )
		return kind::POINTER;

	if ( first ) {

		int32_t count = 0;
		int32_t limit = 64;

		if ( !context.from->read ( context.from->context, value, bytes, static_cast < size_t > ( limit * width ) ) ) {

			limit = 64 / width;
			context.from->read ( context.from->context, value, bytes, 64 );

		}

		for ( ; count < limit; count++ ) {

			uint64_t entry = 0;

			__builtin_memcpy ( &entry, bytes + count * width, static_cast < size_t > ( width ) );

			int32_t place = region_of ( context, entry );

			if ( place < 0 || !context.regions [ static_cast < size_t > ( place ) ].executable )
				break;

		}

		if ( count >= 2 ) {

			entries = count;

			return kind::VTABLE;

		}

	}

	int32_t length = 0;

	if ( printable_run ( bytes, 64, length ) && ( length < 64 ) )
		return kind::TEXT_POINTER;

	if ( wide_run ( bytes, 64, length ) )
		return kind::WTEXT_POINTER;

	return kind::POINTER;

}

int32_t fitting::guess_class ( model& m, int32_t index, const guess_context& context, uint64_t base ) {

	if ( index < 0 || index >= m.classes.count ( ) || !context.from || !context.from->read )
		return 0;

	int32_t width = context.pointer_size;
	int32_t changed = 0;
	int32_t offset = 0;

	for ( int32_t i = 0; i < m.classes [ static_cast < size_t > ( index ) ].nodes.count ( ); ) {

		node& item = m.classes [ static_cast < size_t > ( index ) ].nodes [ static_cast < size_t > ( i ) ];
		int32_t size = node_size ( m, item, width );
		bool candidate = ( item.type == kind::HEX64 && !( offset & 7 ) ) || ( width == 4 && item.type == kind::HEX32 && !( offset & 3 ) );
		uint8_t bytes [ 8 ] = { };

		if ( !candidate || !context.from->read ( context.from->context, base + static_cast < uint64_t > ( offset ), bytes, static_cast < size_t > ( size ) ) ) {

			offset += size;
			i++;

			continue;

		}

		uint64_t value = 0;

		__builtin_memcpy ( &value, bytes, static_cast < size_t > ( width ) );

		if ( value && region_of ( context, value ) >= 0 ) {

			int32_t entries = 0;
			kind type = guess_pointer ( context, value, offset == 0, entries );

			if ( type != kind::HEX64 ) {

				retype ( m, index, i, type, width );

				if ( type == kind::VTABLE )
					m.classes [ static_cast < size_t > ( index ) ].nodes [ static_cast < size_t > ( i ) ].length = entries;

				changed++;
				offset += width;
				i++;

				continue;

			}

		}

		int32_t length = 0;

		if ( size == 8 && printable_run ( bytes, 8, length ) ) {

			retype ( m, index, i, kind::TEXT, width );

			int32_t total = 8;
			bool open_end = length == 8;

			while ( open_end && i + 1 < m.classes [ static_cast < size_t > ( index ) ].nodes.count ( ) && m.classes [ static_cast < size_t > ( index ) ].nodes [ static_cast < size_t > ( i + 1 ) ].type == kind::HEX64 && total < 256 ) {

				uint8_t more [ 8 ] = { };

				if ( !context.from->read ( context.from->context, base + static_cast < uint64_t > ( offset + total ), more, 8 ) || more [ 0 ] < 0x20 || more [ 0 ] >= 0x7F )
					break;

				int32_t run = 0;

				while ( run < 8 && more [ run ] >= 0x20 && more [ run ] < 0x7F )
					run++;

				m.classes [ static_cast < size_t > ( index ) ].nodes.remove_at ( static_cast < size_t > ( i + 1 ) );
				total += 8;
				open_end = run == 8;

			}

			m.classes [ static_cast < size_t > ( index ) ].nodes [ static_cast < size_t > ( i ) ].length = total;
			changed++;
			offset += total;
			i++;

			continue;

		}

		uint64_t whole = 0;

		__builtin_memcpy ( &whole, bytes, static_cast < size_t > ( size ) );

		uint32_t low = static_cast < uint32_t > ( whole );
		uint32_t high = static_cast < uint32_t > ( whole >> 32 );

		if ( size == 8 && !low && high && plausible_double ( whole ) ) {

			retype ( m, index, i, kind::DOUBLE, width );
			changed++;
			offset += 8;
			i++;

			continue;

		}

		auto half = [ ] ( uint32_t bits ) {

			if ( !bits )
				return kind::HEX8;

			if ( plausible_float ( bits ) )
				return kind::FLOAT;

			int32_t number = static_cast < int32_t > ( bits );

			if ( number > -0x100000 && number < 0x100000 )
				return kind::INT32;

			return kind::HEX32;

		};

		kind a = half ( low );
		kind b = size == 8 ? half ( high ) : kind::HEX32;

		if ( a == kind::HEX8 && b == kind::HEX8 ) {

			offset += size;
			i++;

			continue;

		}

		if ( a == kind::HEX8 )
			a = b == kind::FLOAT || b == kind::INT32 ? b : kind::HEX32;

		if ( b == kind::HEX8 )
			b = a == kind::FLOAT || a == kind::INT32 ? a : kind::HEX32;

		if ( a == kind::HEX32 && b == kind::HEX32 ) {

			offset += size;
			i++;

			continue;

		}

		if ( a != kind::HEX32 ) {

			retype ( m, index, i, a, width );
			changed++;

		} else if ( size == 8 ) {

			retype ( m, index, i, kind::HEX32, width );

		}

		offset += 4;
		i++;

		if ( size == 8 ) {

			if ( b != kind::HEX32 ) {

				retype ( m, index, i, b, width );
				changed++;

			}

			offset += 4;
			i++;

		}

	}

	return changed;

}
