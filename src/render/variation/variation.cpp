#include "render/variation/variation.h"
#include "base/math/math.h"

uint16_t render::variation_u16 ( const variation_source& source, uint64_t at ) {

	if ( !source.bytes || at + 2 > source.size )
		return 0;

	return static_cast < uint16_t > ( ( source.bytes [ at ] << 8 ) | source.bytes [ at + 1 ] );

}

uint32_t render::variation_u32 ( const variation_source& source, uint64_t at ) {

	return ( static_cast < uint32_t > ( variation_u16 ( source, at ) ) << 16 ) | variation_u16 ( source, at + 2 );

}

float render::variation_f2dot14 ( const variation_source& source, uint64_t at ) {

	return static_cast < float > ( static_cast < int16_t > ( variation_u16 ( source, at ) ) ) / 16384.0f;

}

bool render::variation_active ( const variation_source& source ) {

	if ( !source.gvar || source.axis_count <= 0 )
		return false;

	for ( int32_t a = 0; a < source.axis_count; a++ )
		if ( source.coords [ a ] != 0.0f )
			return true;

	return false;

}

bool render::variation_coords ( const uint8_t* bytes, uint64_t size, uint64_t fvar, uint64_t avar, uint32_t tag, float value, float* coords, int32_t& axis_count ) {

	variation_source source;

	source.bytes = bytes;
	source.size = size;
	axis_count = 0;

	if ( !fvar || variation_u16 ( source, fvar ) != 1 )
		return false;

	uint64_t axes = fvar + variation_u16 ( source, fvar + 4 );
	int32_t count = variation_u16 ( source, fvar + 8 );
	uint16_t record_size = variation_u16 ( source, fvar + 10 );

	if ( count <= 0 || count > variation_axis_room || record_size < 20 )
		return false;

	for ( int32_t a = 0; a < count; a++ ) {

		uint64_t record = axes + static_cast < uint64_t > ( a ) * record_size;
		float low = static_cast < float > ( static_cast < int32_t > ( variation_u32 ( source, record + 4 ) ) ) / 65536.0f;
		float middle = static_cast < float > ( static_cast < int32_t > ( variation_u32 ( source, record + 8 ) ) ) / 65536.0f;
		float high = static_cast < float > ( static_cast < int32_t > ( variation_u32 ( source, record + 12 ) ) ) / 65536.0f;
		float coord = 0.0f;

		if ( variation_u32 ( source, record ) == tag ) {

			float wanted = base::clamp ( value, low, high );

			if ( wanted < middle && middle > low )
				coord = ( wanted - middle ) / ( middle - low );
			else if ( wanted > middle && high > middle )
				coord = ( wanted - middle ) / ( high - middle );

		}

		coords [ a ] = base::clamp ( coord, -1.0f, 1.0f );

	}

	if ( avar && variation_u16 ( source, avar + 6 ) == count ) {

		uint64_t at = avar + 8;

		for ( int32_t a = 0; a < count; a++ ) {

			uint16_t pairs = variation_u16 ( source, at );
			float coord = coords [ a ];

			at += 2;

			for ( uint16_t p = 0; p + 1 < pairs; p++ ) {

				float from0 = variation_f2dot14 ( source, at + p * 4 );
				float to0 = variation_f2dot14 ( source, at + p * 4 + 2 );
				float from1 = variation_f2dot14 ( source, at + p * 4 + 4 );
				float to1 = variation_f2dot14 ( source, at + p * 4 + 6 );

				if ( coord >= from0 && coord <= from1 ) {

					coords [ a ] = from1 > from0 ? to0 + ( coord - from0 ) * ( to1 - to0 ) / ( from1 - from0 ) : to0;

					break;

				}

			}

			at += static_cast < uint64_t > ( pairs ) * 4;

		}

	}

	axis_count = count;

	return true;

}

float render::variation_scalar ( const variation_source& source, const float* peak, const float* start, const float* end ) {

	float scalar = 1.0f;

	for ( int32_t a = 0; a < source.axis_count; a++ ) {

		float top = peak [ a ];
		float low = start [ a ];
		float high = end [ a ];
		float coord = source.coords [ a ];

		if ( top == 0.0f || low > top || top > high || ( low < 0.0f && high > 0.0f ) )
			continue;

		if ( coord == 0.0f || coord < low || coord > high )
			return 0.0f;

		if ( coord == top )
			continue;

		if ( coord < top )
			scalar *= ( coord - low ) / ( top - low );
		else
			scalar *= ( high - coord ) / ( high - top );

	}

	return scalar;

}

uint64_t render::variation_points ( const variation_source& source, uint64_t at, uint64_t limit, int32_t point_count, base::list < int32_t >& out, bool& all ) {

	out.clear ( );
	all = false;

	if ( at >= limit )
		return at;

	int32_t count = source.bytes [ at++ ];

	if ( !count ) {

		all = true;

		return at;

	}

	if ( count & 0x80 ) {

		count = ( ( count & 0x7F ) << 8 ) | ( at < limit ? source.bytes [ at ] : 0 );
		at++;

	}

	int32_t value = 0;

	while ( out.count ( ) < count && at < limit ) {

		uint8_t control = source.bytes [ at++ ];
		int32_t run = ( control & 0x7F ) + 1;

		for ( int32_t r = 0; r < run && out.count ( ) < count; r++ ) {

			if ( control & 0x80 ) {

				value += variation_u16 ( source, at );
				at += 2;

			} else
				value += at < limit ? source.bytes [ at++ ] : 0;

			out.push ( value < point_count ? value : point_count );

		}

	}

	return at;

}

uint64_t render::variation_deltas ( const variation_source& source, uint64_t at, uint64_t limit, int32_t count, base::list < float >& out ) {

	out.clear ( );

	while ( out.count ( ) < count && at < limit ) {

		uint8_t control = source.bytes [ at++ ];
		int32_t run = ( control & 0x3F ) + 1;

		for ( int32_t r = 0; r < run && out.count ( ) < count; r++ ) {

			if ( control & 0x80 )
				out.push ( 0.0f );
			else if ( control & 0x40 ) {

				out.push ( static_cast < float > ( static_cast < int16_t > ( variation_u16 ( source, at ) ) ) );
				at += 2;

			} else {

				out.push ( static_cast < float > ( static_cast < int8_t > ( at < limit ? source.bytes [ at ] : 0 ) ) );
				at++;

			}

		}

	}

	while ( out.count ( ) < count )
		out.push ( 0.0f );

	return at;

}

void render::variation_infer ( const float* original, const base::list < int32_t >& ends, const bool* touched, float* deltas, int32_t point_count ) {

	int32_t first = 0;

	for ( int32_t end : ends ) {

		int32_t last = base::min ( end, point_count - 1 );
		int32_t size = last - first + 1;
		int32_t marked = 0;

		for ( int32_t i = first; i <= last; i++ )
			marked += touched [ i ] ? 1 : 0;

		if ( size > 0 && marked > 0 && marked < size ) {

			for ( int32_t i = first; i <= last; i++ ) {

				if ( !touched [ i ] )
					continue;

				int32_t j = i;

				do
					j = j == last ? first : j + 1;
				while ( !touched [ j ] );

				float c1 = original [ i ];
				float c2 = original [ j ];
				float d1 = deltas [ i ];
				float d2 = deltas [ j ];

				if ( c1 > c2 ) {

					float swap = c1;

					c1 = c2;
					c2 = swap;
					swap = d1;
					d1 = d2;
					d2 = swap;

				}

				for ( int32_t k = i == last ? first : i + 1; k != j; k = k == last ? first : k + 1 ) {

					float c = original [ k ];

					if ( c1 == c2 )
						deltas [ k ] = d1 == d2 ? d1 : 0.0f;
					else if ( c <= c1 )
						deltas [ k ] = d1;
					else if ( c >= c2 )
						deltas [ k ] = d2;
					else
						deltas [ k ] = d1 + ( c - c1 ) * ( d2 - d1 ) / ( c2 - c1 );

				}

			}

		}

		first = end + 1;

	}

}

bool render::variation_glyph ( const variation_source& source, uint16_t glyph, int32_t point_count, const float* xs, const float* ys, const base::list < int32_t >& ends, float* dx, float* dy ) {

	for ( int32_t i = 0; i < point_count; i++ ) {

		dx [ i ] = 0.0f;
		dy [ i ] = 0.0f;

	}

	if ( !variation_active ( source ) || point_count <= 0 )
		return false;

	uint64_t gvar = source.gvar;
	int32_t axes = variation_u16 ( source, gvar + 4 );
	uint64_t shared_tuples = gvar + variation_u32 ( source, gvar + 8 );
	uint16_t glyph_count = variation_u16 ( source, gvar + 12 );
	bool long_offsets = ( variation_u16 ( source, gvar + 14 ) & 1 ) != 0;
	uint64_t array = gvar + variation_u32 ( source, gvar + 16 );

	if ( axes != source.axis_count || glyph >= glyph_count )
		return false;

	uint64_t from = long_offsets ? variation_u32 ( source, gvar + 20 + static_cast < uint64_t > ( glyph ) * 4 ) : static_cast < uint64_t > ( variation_u16 ( source, gvar + 20 + static_cast < uint64_t > ( glyph ) * 2 ) ) * 2;
	uint64_t to = long_offsets ? variation_u32 ( source, gvar + 24 + static_cast < uint64_t > ( glyph ) * 4 ) : static_cast < uint64_t > ( variation_u16 ( source, gvar + 22 + static_cast < uint64_t > ( glyph ) * 2 ) ) * 2;

	if ( to <= from || array + to > source.size )
		return false;

	uint64_t data = array + from;
	uint64_t limit = array + to;
	uint16_t count_word = variation_u16 ( source, data );
	int32_t tuples = count_word & 0x0FFF;
	uint64_t serial = data + variation_u16 ( source, data + 2 );
	uint64_t header = data + 4;
	base::list < int32_t > shared_points;
	base::list < int32_t > private_points;
	base::list < float > delta_x;
	base::list < float > delta_y;
	base::list < float > step_x;
	base::list < float > step_y;
	base::list < uint8_t > touched;
	bool shared_all = true;
	bool applied = false;

	if ( count_word & 0x8000 )
		serial = variation_points ( source, serial, limit, point_count, shared_points, shared_all );

	step_x.resize ( static_cast < size_t > ( point_count ) );
	step_y.resize ( static_cast < size_t > ( point_count ) );
	touched.resize ( static_cast < size_t > ( point_count ) );

	for ( int32_t t = 0; t < tuples && header + 4 <= limit; t++ ) {

		uint16_t size = variation_u16 ( source, header );
		uint16_t index = variation_u16 ( source, header + 2 );
		float peak [ variation_axis_room ] = { };
		float start [ variation_axis_room ] = { };
		float end [ variation_axis_room ] = { };
		uint64_t tuple_data = serial;

		header += 4;
		serial += size;

		uint64_t peaks = ( index & 0x8000 ) ? header : shared_tuples + static_cast < uint64_t > ( index & 0x0FFF ) * static_cast < uint64_t > ( axes ) * 2;

		for ( int32_t a = 0; a < axes; a++ )
			peak [ a ] = variation_f2dot14 ( source, peaks + static_cast < uint64_t > ( a ) * 2 );

		if ( index & 0x8000 )
			header += static_cast < uint64_t > ( axes ) * 2;

		if ( index & 0x4000 ) {

			for ( int32_t a = 0; a < axes; a++ ) {

				start [ a ] = variation_f2dot14 ( source, header + static_cast < uint64_t > ( a ) * 2 );
				end [ a ] = variation_f2dot14 ( source, header + static_cast < uint64_t > ( axes + a ) * 2 );

			}

			header += static_cast < uint64_t > ( axes ) * 4;

		} else {

			for ( int32_t a = 0; a < axes; a++ ) {

				start [ a ] = base::min ( peak [ a ], 0.0f );
				end [ a ] = base::max ( peak [ a ], 0.0f );

			}

		}

		float scalar = variation_scalar ( source, peak, start, end );

		if ( scalar == 0.0f || tuple_data + size > limit )
			continue;

		uint64_t at = tuple_data;
		uint64_t tuple_limit = tuple_data + size;
		bool all = shared_all;
		const base::list < int32_t >* points = &shared_points;

		if ( index & 0x2000 ) {

			at = variation_points ( source, at, tuple_limit, point_count, private_points, all );
			points = &private_points;

		}

		int32_t listed = all ? point_count : points->count ( );

		at = variation_deltas ( source, at, tuple_limit, listed, delta_x );
		variation_deltas ( source, at, tuple_limit, listed, delta_y );

		if ( all ) {

			for ( int32_t i = 0; i < point_count; i++ ) {

				dx [ i ] += delta_x [ static_cast < size_t > ( i ) ] * scalar;
				dy [ i ] += delta_y [ static_cast < size_t > ( i ) ] * scalar;

			}

			applied = true;

			continue;

		}

		for ( int32_t i = 0; i < point_count; i++ ) {

			step_x [ static_cast < size_t > ( i ) ] = 0.0f;
			step_y [ static_cast < size_t > ( i ) ] = 0.0f;
			touched [ static_cast < size_t > ( i ) ] = 0;

		}

		for ( int32_t k = 0; k < listed; k++ ) {

			int32_t p = ( *points ) [ static_cast < size_t > ( k ) ];

			if ( p < 0 || p >= point_count )
				continue;

			step_x [ static_cast < size_t > ( p ) ] = delta_x [ static_cast < size_t > ( k ) ];
			step_y [ static_cast < size_t > ( p ) ] = delta_y [ static_cast < size_t > ( k ) ];
			touched [ static_cast < size_t > ( p ) ] = 1;

		}

		if ( xs && ys ) {

			const bool* marks = reinterpret_cast < const bool* > ( touched.data ( ) );

			variation_infer ( xs, ends, marks, step_x.data ( ), point_count );
			variation_infer ( ys, ends, marks, step_y.data ( ), point_count );

		}

		for ( int32_t i = 0; i < point_count; i++ ) {

			dx [ i ] += step_x [ static_cast < size_t > ( i ) ] * scalar;
			dy [ i ] += step_y [ static_cast < size_t > ( i ) ] * scalar;

		}

		applied = true;

	}

	return applied;

}