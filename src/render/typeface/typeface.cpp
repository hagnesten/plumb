#include "render/typeface/typeface.h"
#include "platform/files/files.h"
#include "base/sort/sort.h"
#include "base/math/math.h"

uint16_t render::typeface::u16 ( uint64_t at ) const {

	if ( at + 2 > static_cast < uint64_t > ( bytes.size ( ) ) )
		return 0;

	return static_cast < uint16_t > ( ( bytes [ at ] << 8 ) | bytes [ at + 1 ] );

}

int16_t render::typeface::s16 ( uint64_t at ) const {

	return static_cast < int16_t > ( u16 ( at ) );

}

uint32_t render::typeface::u32 ( uint64_t at ) const {

	return ( static_cast < uint32_t > ( u16 ( at ) ) << 16 ) | u16 ( at + 2 );

}

uint64_t render::typeface::table ( const char* tag ) const {

	uint16_t count = u16 ( 4 );

	for ( uint16_t i = 0; i < count; i++ ) {

		uint64_t record = 12 + static_cast < uint64_t > ( i ) * 16;

		if ( record + 16 > static_cast < uint64_t > ( bytes.size ( ) ) )
			break;

		if ( bytes [ record ] == static_cast < uint8_t > ( tag [ 0 ] ) && bytes [ record + 1 ] == static_cast < uint8_t > ( tag [ 1 ] ) && bytes [ record + 2 ] == static_cast < uint8_t > ( tag [ 2 ] ) && bytes [ record + 3 ] == static_cast < uint8_t > ( tag [ 3 ] ) )
			return u32 ( record + 8 );

	}

	return 0;

}

bool render::typeface::load ( const wchar_t* path ) {

	int64_t file = platform::open_read ( path );

	if ( file == platform::no_file )
		return false;

	int64_t size = platform::file_size ( file );

	if ( size < 64 || size > 64 * 1024 * 1024 ) {

		platform::close ( file );

		return false;

	}

	bytes.resize ( static_cast < size_t > ( size ) );

	int64_t got = platform::read ( file, bytes.data ( ), static_cast < uint64_t > ( size ) );

	platform::close ( file );

	if ( got != size )
		return false;

	uint32_t version = u32 ( 0 );

	if ( version != 0x00010000u && version != 0x74727565u )
		return false;

	uint64_t head = table ( "head" );
	uint64_t hhea = table ( "hhea" );
	uint64_t maxp = table ( "maxp" );
	uint64_t cmap = table ( "cmap" );
	uint64_t os2 = table ( "OS/2" );
	uint64_t kern = table ( "kern" );

	glyf = table ( "glyf" );
	loca = table ( "loca" );
	hmtx = table ( "hmtx" );
	fvar = table ( "fvar" );
	avar = table ( "avar" );
	gvar = table ( "gvar" );
	variation = variation_source ( );
	varied_advances.clear ( );

	if ( !head || !hhea || !maxp || !cmap || !glyf || !loca || !hmtx )
		return false;

	units = static_cast < float > ( u16 ( head + 18 ) ? u16 ( head + 18 ) : 2048 );
	index_format = s16 ( head + 50 );
	ascent = static_cast < float > ( s16 ( hhea + 4 ) );
	descent = static_cast < float > ( s16 ( hhea + 6 ) );
	gap = static_cast < float > ( s16 ( hhea + 8 ) );
	metric_count = u16 ( hhea + 34 );
	glyphs = u16 ( maxp + 4 );
	cap = ascent * 0.7f;

	if ( os2 && u16 ( os2 ) >= 2 )
		cap = static_cast < float > ( s16 ( os2 + 88 ) );

	uint16_t subtables = u16 ( cmap + 2 );
	uint64_t best = 0;
	int32_t rank = -1;

	for ( uint16_t i = 0; i < subtables; i++ ) {

		uint64_t record = cmap + 4 + static_cast < uint64_t > ( i ) * 8;
		uint16_t platform_id = u16 ( record );
		uint16_t encoding = u16 ( record + 2 );
		uint64_t offset = cmap + u32 ( record + 4 );
		uint16_t format = u16 ( offset );
		int32_t score = -1;

		if ( format == 12 && ( ( platform_id == 3 && encoding == 10 ) || platform_id == 0 ) )
			score = 3;
		else if ( format == 4 && ( ( platform_id == 3 && encoding == 1 ) || platform_id == 0 ) )
			score = 2;
		else if ( format == 4 || format == 12 )
			score = 1;

		if ( score > rank ) {

			rank = score;
			best = offset;

		}

	}

	map = best;
	map_format = best ? u16 ( best ) : 0;

	if ( kern && u16 ( kern ) == 0 ) {

		uint16_t count = u16 ( kern + 2 );
		uint64_t at = kern + 4;

		for ( uint16_t t = 0; t < count; t++ ) {

			uint16_t length = u16 ( at + 2 );
			uint16_t coverage = u16 ( at + 4 );

			if ( ( coverage >> 8 ) == 0 && ( coverage & 1 ) ) {

				uint16_t pairs = u16 ( at + 6 );

				for ( uint16_t p = 0; p < pairs; p++ ) {

					uint64_t pair = at + 14 + static_cast < uint64_t > ( p ) * 6;
					kern_pair& item = kerns.emplace ( );

					item.key = ( static_cast < uint32_t > ( u16 ( pair ) ) << 16 ) | u16 ( pair + 2 );
					item.value = s16 ( pair + 4 );

				}

			}

			if ( !length )
				break;

			at += length;

		}

		base::sort ( kerns.data ( ), kerns.count ( ), [ ] ( const kern_pair& a, const kern_pair& b ) { return a.key < b.key; } );

	}

	return map != 0;

}

bool render::typeface::loaded ( ) const {

	return map != 0;

}

uint16_t render::typeface::glyph_index ( uint32_t code ) const {

	if ( !map )
		return 0;

	if ( map_format == 12 ) {

		uint32_t groups = u32 ( map + 12 );
		uint32_t low = 0;
		uint32_t high = groups;

		while ( low < high ) {

			uint32_t middle = ( low + high ) / 2;
			uint64_t group = map + 16 + static_cast < uint64_t > ( middle ) * 12;
			uint32_t first = u32 ( group );
			uint32_t last = u32 ( group + 4 );

			if ( code < first )
				high = middle;
			else if ( code > last )
				low = middle + 1;
			else
				return static_cast < uint16_t > ( u32 ( group + 8 ) + ( code - first ) );

		}

		return 0;

	}

	if ( map_format != 4 || code > 0xFFFF )
		return 0;

	uint16_t segments = u16 ( map + 6 ) / 2;
	uint64_t ends = map + 14;
	uint64_t starts = ends + static_cast < uint64_t > ( segments ) * 2 + 2;
	uint64_t deltas = starts + static_cast < uint64_t > ( segments ) * 2;
	uint64_t offsets = deltas + static_cast < uint64_t > ( segments ) * 2;

	for ( uint16_t s = 0; s < segments; s++ ) {

		uint16_t end = u16 ( ends + static_cast < uint64_t > ( s ) * 2 );

		if ( code > end )
			continue;

		uint16_t start = u16 ( starts + static_cast < uint64_t > ( s ) * 2 );

		if ( code < start )
			return 0;

		uint16_t delta = u16 ( deltas + static_cast < uint64_t > ( s ) * 2 );
		uint64_t range_at = offsets + static_cast < uint64_t > ( s ) * 2;
		uint16_t range = u16 ( range_at );

		if ( !range )
			return static_cast < uint16_t > ( code + delta );

		uint16_t value = u16 ( range_at + range + ( code - start ) * 2 );

		return value ? static_cast < uint16_t > ( value + delta ) : 0;

	}

	return 0;

}

float render::typeface::advance ( uint16_t glyph ) const {

	if ( glyph < varied_advances.count ( ) )
		return varied_advances [ glyph ];

	return base_advance ( glyph );

}

render::variation_source render::typeface::varied ( ) const {

	variation_source source = variation;

	source.bytes = bytes.data ( );
	source.size = static_cast < uint64_t > ( bytes.size ( ) );

	return source;

}

bool render::typeface::variable ( ) const {

	return variation_active ( varied ( ) );

}

int32_t render::typeface::glyph_points ( uint16_t glyph ) const {

	uint64_t start = 0;
	uint64_t end = 0;

	if ( !glyph_range ( glyph, start, end ) )
		return 0;

	int16_t contours = s16 ( start );

	if ( contours > 0 )
		return u16 ( start + 10 + static_cast < uint64_t > ( contours - 1 ) * 2 ) + 1;

	if ( contours == 0 )
		return 0;

	int32_t count = 0;
	uint64_t at = start + 10;

	while ( at + 4 <= end ) {

		uint16_t flags = u16 ( at );

		count++;
		at += 4 + ( ( flags & 1 ) ? 4 : 2 ) + ( ( flags & 8 ) ? 2 : ( flags & 0x40 ) ? 4 : ( flags & 0x80 ) ? 8 : 0 );

		if ( !( flags & 0x20 ) )
			break;

	}

	return count;

}

bool render::typeface::set_weight ( float weight ) {

	varied_advances.clear ( );
	variation = variation_source ( );

	if ( !fvar || !gvar || !variation_coords ( bytes.data ( ), static_cast < uint64_t > ( bytes.size ( ) ), fvar, avar, variation_weight_tag, weight, variation.coords, variation.axis_count ) )
		return false;

	variation.gvar = gvar;

	variation_source source = varied ( );

	if ( !variation_active ( source ) )
		return true;

	base::list < int32_t > no_ends;
	base::list < float > dx;
	base::list < float > dy;

	varied_advances.resize ( glyphs );

	for ( uint16_t g = 0; g < glyphs; g++ ) {

		int32_t count = glyph_points ( g ) + 4;

		dx.resize ( static_cast < size_t > ( count ) );
		dy.resize ( static_cast < size_t > ( count ) );
		variation_glyph ( source, g, count, nullptr, nullptr, no_ends, dx.data ( ), dy.data ( ) );
		varied_advances [ g ] = base_advance ( g ) + dx [ static_cast < size_t > ( count - 3 ) ] - dx [ static_cast < size_t > ( count - 4 ) ];

	}

	return true;

}

float render::typeface::base_advance ( uint16_t glyph ) const {

	if ( !metric_count )
		return 0.0f;

	uint16_t index = glyph < metric_count ? glyph : static_cast < uint16_t > ( metric_count - 1 );

	return static_cast < float > ( u16 ( hmtx + static_cast < uint64_t > ( index ) * 4 ) );

}

float render::typeface::kerning ( uint16_t left, uint16_t right ) const {

	uint32_t key = ( static_cast < uint32_t > ( left ) << 16 ) | right;
	int32_t low = 0;
	int32_t high = kerns.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		uint32_t value = kerns [ static_cast < size_t > ( middle ) ].key;

		if ( value == key )
			return static_cast < float > ( kerns [ static_cast < size_t > ( middle ) ].value );

		if ( value < key )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return 0.0f;

}

bool render::typeface::glyph_range ( uint16_t glyph, uint64_t& start, uint64_t& end ) const {

	if ( glyph >= glyphs )
		return false;

	if ( index_format == 0 ) {

		start = glyf + static_cast < uint64_t > ( u16 ( loca + static_cast < uint64_t > ( glyph ) * 2 ) ) * 2;
		end = glyf + static_cast < uint64_t > ( u16 ( loca + static_cast < uint64_t > ( glyph ) * 2 + 2 ) ) * 2;

	} else {

		start = glyf + u32 ( loca + static_cast < uint64_t > ( glyph ) * 4 );
		end = glyf + u32 ( loca + static_cast < uint64_t > ( glyph ) * 4 + 4 );

	}

	return end > start && end <= static_cast < uint64_t > ( bytes.size ( ) );

}

bool render::typeface::append_outline ( uint16_t glyph, float a, float b, float c, float d, float dx, float dy, outline& out, int32_t depth ) const {

	uint64_t start = 0;
	uint64_t end = 0;

	if ( depth > 8 || !glyph_range ( glyph, start, end ) )
		return depth == 0 ? false : true;

	int16_t contours = s16 ( start );

	if ( contours >= 0 ) {

		uint64_t at = start + 10;
		int32_t first_point = out.points.count ( );
		base::list < int32_t > local_ends;

		for ( int16_t i = 0; i < contours; i++ )
			local_ends.push ( u16 ( at + static_cast < uint64_t > ( i ) * 2 ) );

		int32_t total = contours ? local_ends.back ( ) + 1 : 0;

		at += static_cast < uint64_t > ( contours ) * 2;
		at += 2 + u16 ( at );

		base::list < uint8_t > flags;

		while ( flags.count ( ) < total && at < end ) {

			uint8_t flag = bytes [ at++ ];

			flags.push ( flag );

			if ( flag & 8 ) {

				uint8_t repeat = at < end ? bytes [ at++ ] : 0;

				for ( uint8_t r = 0; r < repeat && flags.count ( ) < total; r++ )
					flags.push ( flag );

			}

		}

		if ( flags.count ( ) < total )
			return false;

		base::list < float > xs;
		base::list < float > ys;
		int32_t value = 0;

		for ( int32_t i = 0; i < total; i++ ) {

			uint8_t flag = flags [ static_cast < size_t > ( i ) ];

			if ( flag & 2 ) {

				int32_t step = at < end ? bytes [ at++ ] : 0;

				value += ( flag & 16 ) ? step : -step;

			} else if ( !( flag & 16 ) ) {

				value += s16 ( at );
				at += 2;

			}

			xs.push ( static_cast < float > ( value ) );

		}

		value = 0;

		for ( int32_t i = 0; i < total; i++ ) {

			uint8_t flag = flags [ static_cast < size_t > ( i ) ];

			if ( flag & 4 ) {

				int32_t step = at < end ? bytes [ at++ ] : 0;

				value += ( flag & 32 ) ? step : -step;

			} else if ( !( flag & 32 ) ) {

				value += s16 ( at );
				at += 2;

			}

			ys.push ( static_cast < float > ( value ) );

		}

		variation_source source = varied ( );

		if ( variation_active ( source ) && total > 0 ) {

			base::list < float > dx;
			base::list < float > dy;

			for ( int32_t k = 0; k < 4; k++ ) {

				xs.push ( 0.0f );
				ys.push ( 0.0f );

			}

			dx.resize ( static_cast < size_t > ( total + 4 ) );
			dy.resize ( static_cast < size_t > ( total + 4 ) );

			if ( variation_glyph ( source, glyph, total + 4, xs.data ( ), ys.data ( ), local_ends, dx.data ( ), dy.data ( ) ) ) {

				for ( int32_t i = 0; i < total; i++ ) {

					xs [ static_cast < size_t > ( i ) ] += dx [ static_cast < size_t > ( i ) ];
					ys [ static_cast < size_t > ( i ) ] += dy [ static_cast < size_t > ( i ) ];

				}

			}

		}

		for ( int32_t i = 0; i < total; i++ ) {

			float x = xs [ static_cast < size_t > ( i ) ];
			float y = ys [ static_cast < size_t > ( i ) ];
			outline_point& point = out.points.emplace ( );

			point.x = a * x + c * y + dx;
			point.y = b * x + d * y + dy;
			point.on = ( flags [ static_cast < size_t > ( i ) ] & 1 ) != 0;

		}

		for ( int32_t end_index : local_ends )
			out.ends.push ( first_point + end_index );

		return true;

	}

	uint64_t at = start + 10;
	variation_source source = varied ( );
	base::list < float > component_dx;
	base::list < float > component_dy;
	int32_t component_index = 0;

	if ( variation_active ( source ) ) {

		base::list < int32_t > no_ends;
		int32_t count = glyph_points ( glyph ) + 4;

		component_dx.resize ( static_cast < size_t > ( count ) );
		component_dy.resize ( static_cast < size_t > ( count ) );
		variation_glyph ( source, glyph, count, nullptr, nullptr, no_ends, component_dx.data ( ), component_dy.data ( ) );

	}

	while ( at + 4 <= end ) {

		uint16_t flags = u16 ( at );
		uint16_t component = u16 ( at + 2 );
		float offset_x = 0.0f;
		float offset_y = 0.0f;

		at += 4;

		if ( flags & 1 ) {

			offset_x = static_cast < float > ( s16 ( at ) );
			offset_y = static_cast < float > ( s16 ( at + 2 ) );
			at += 4;

		} else {

			offset_x = static_cast < float > ( static_cast < int8_t > ( bytes [ at ] ) );
			offset_y = static_cast < float > ( static_cast < int8_t > ( bytes [ at + 1 ] ) );
			at += 2;

		}

		float ma = 1.0f;
		float mb = 0.0f;
		float mc = 0.0f;
		float md = 1.0f;

		if ( flags & 8 ) {

			ma = md = static_cast < float > ( s16 ( at ) ) / 16384.0f;
			at += 2;

		} else if ( flags & 0x40 ) {

			ma = static_cast < float > ( s16 ( at ) ) / 16384.0f;
			md = static_cast < float > ( s16 ( at + 2 ) ) / 16384.0f;
			at += 4;

		} else if ( flags & 0x80 ) {

			ma = static_cast < float > ( s16 ( at ) ) / 16384.0f;
			mb = static_cast < float > ( s16 ( at + 2 ) ) / 16384.0f;
			mc = static_cast < float > ( s16 ( at + 4 ) ) / 16384.0f;
			md = static_cast < float > ( s16 ( at + 6 ) ) / 16384.0f;
			at += 8;

		}

		if ( component_index < component_dx.count ( ) ) {

			offset_x += component_dx [ static_cast < size_t > ( component_index ) ];
			offset_y += component_dy [ static_cast < size_t > ( component_index ) ];

		}

		component_index++;

		if ( !( flags & 2 ) ) {

			offset_x = 0.0f;
			offset_y = 0.0f;

		}

		float na = a * ma + c * mb;
		float nb = b * ma + d * mb;
		float nc = a * mc + c * md;
		float nd = b * mc + d * md;
		float ndx = a * offset_x + c * offset_y + dx;
		float ndy = b * offset_x + d * offset_y + dy;

		append_outline ( component, na, nb, nc, nd, ndx, ndy, out, depth + 1 );

		if ( !( flags & 0x20 ) )
			break;

	}

	return true;

}

bool render::typeface::glyph_outline ( uint16_t glyph, outline& out ) const {

	out.points.clear ( );
	out.ends.clear ( );

	return append_outline ( glyph, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, out, 0 );

}

void render::typeface_accumulator::line ( float x0, float y0, float x1, float y1 ) {

	if ( y0 == y1 )
		return;

	float direction = 1.0f;

	if ( y0 > y1 ) {

		float t = x0;

		x0 = x1;
		x1 = t;
		t = y0;
		y0 = y1;
		y1 = t;
		direction = -1.0f;

	}

	float slope = ( x1 - x0 ) / ( y1 - y0 );
	float x = x0;

	if ( y0 < 0.0f ) {

		x -= y0 * slope;
		y0 = 0.0f;

	}

	int32_t first = static_cast < int32_t > ( y0 );
	int32_t last = static_cast < int32_t > ( math::ceil ( y1 ) );

	if ( last > height )
		last = height;

	for ( int32_t y = first; y < last; y++ ) {

		float* row = cells.data ( ) + static_cast < size_t > ( y ) * static_cast < size_t > ( width );
		float top = static_cast < float > ( y ) > y0 ? static_cast < float > ( y ) : y0;
		float bottom = static_cast < float > ( y + 1 ) < y1 ? static_cast < float > ( y + 1 ) : y1;
		float dy = bottom - top;
		float next = x + slope * dy;
		float d = dy * direction;
		float left = x < next ? x : next;
		float right = x < next ? next : x;

		if ( left < 0.0f )
			left = 0.0f;

		if ( right < 0.0f )
			right = 0.0f;

		float left_floor = math::floor ( left );
		int32_t left_index = static_cast < int32_t > ( left_floor );
		float right_ceil = math::ceil ( right );
		int32_t right_index = static_cast < int32_t > ( right_ceil );

		if ( right_index > width - 2 )
			right_index = width - 2;

		if ( left_index > width - 2 )
			left_index = width - 2;

		if ( right_index <= left_index + 1 ) {

			float middle = 0.5f * ( x + next ) - left_floor;

			row [ left_index ] += d - d * middle;
			row [ left_index + 1 ] += d * middle;

		} else {

			float s = 1.0f / ( right - left );
			float left_frac = left - left_floor;
			float a0 = 0.5f * s * ( 1.0f - left_frac ) * ( 1.0f - left_frac );
			float right_frac = right - right_ceil + 1.0f;
			float am = 0.5f * s * right_frac * right_frac;

			row [ left_index ] += d * a0;

			if ( right_index == left_index + 2 )
				row [ left_index + 1 ] += d * ( 1.0f - a0 - am );
			else {

				float a1 = s * ( 1.5f - left_frac );

				row [ left_index + 1 ] += d * ( a1 - a0 );

				for ( int32_t xi = left_index + 2; xi < right_index - 1; xi++ )
					row [ xi ] += d * s;

				float a2 = a1 + static_cast < float > ( right_index - left_index - 3 ) * s;

				row [ right_index - 1 ] += d * ( 1.0f - a2 - am );

			}

			row [ right_index ] += d * am;

		}

		x = next;

	}

}

void render::typeface_accumulator::curve ( float x0, float y0, float cx, float cy, float x1, float y1 ) {

	float ddx = x0 - 2.0f * cx + x1;
	float ddy = y0 - 2.0f * cy + y1;
	float deviation = math::sqrt ( ddx * ddx + ddy * ddy );
	int32_t steps = 1 + static_cast < int32_t > ( math::sqrt ( deviation * 3.0f ) );

	if ( steps > 16 )
		steps = 16;

	float px = x0;
	float py = y0;

	for ( int32_t i = 1; i <= steps; i++ ) {

		float t = static_cast < float > ( i ) / static_cast < float > ( steps );
		float u = 1.0f - t;
		float nx = u * u * x0 + 2.0f * u * t * cx + t * t * x1;
		float ny = u * u * y0 + 2.0f * u * t * cy + t * t * y1;

		line ( px, py, nx, ny );
		px = nx;
		py = ny;

	}

}

void render::rasterize ( const outline& shape, float scale, float shift_x, glyph_bitmap& out ) {

	out.width = 0;
	out.height = 0;
	out.alpha.clear ( );

	if ( shape.points.empty ( ) )
		return;

	float min_x = 1e30f;
	float min_y = 1e30f;
	float max_x = -1e30f;
	float max_y = -1e30f;

	for ( const outline_point& p : shape.points ) {

		float x = p.x * scale + shift_x;
		float y = -p.y * scale;

		min_x = x < min_x ? x : min_x;
		max_x = x > max_x ? x : max_x;
		min_y = y < min_y ? y : min_y;
		max_y = y > max_y ? y : max_y;

	}

	int32_t left = static_cast < int32_t > ( math::floor ( min_x ) );
	int32_t top = static_cast < int32_t > ( math::floor ( min_y ) );
	int32_t width = static_cast < int32_t > ( math::ceil ( max_x ) ) - left + 1;
	int32_t height = static_cast < int32_t > ( math::ceil ( max_y ) ) - top + 1;

	if ( width <= 0 || height <= 0 || width > 2048 || height > 2048 )
		return;

	typeface_accumulator acc;

	acc.width = width + 2;
	acc.height = height;
	acc.cells.fill ( static_cast < size_t > ( acc.width ) * static_cast < size_t > ( height ) + 1, 0.0f );

	auto point_x = [ & ] ( const outline_point& p ) { return p.x * scale + shift_x - static_cast < float > ( left ); };
	auto point_y = [ & ] ( const outline_point& p ) { return -p.y * scale - static_cast < float > ( top ); };
	int32_t first = 0;

	for ( int32_t end : shape.ends ) {

		int32_t count = end - first + 1;

		if ( count < 2 || end >= shape.points.count ( ) ) {

			first = end + 1;

			continue;

		}

		int32_t start = first;

		for ( int32_t k = 0; k < count; k++ ) {

			if ( shape.points [ static_cast < size_t > ( first + k ) ].on ) {

				start = first + k;

				break;

			}

		}

		const outline_point& origin = shape.points [ static_cast < size_t > ( start ) ];
		float sx = point_x ( origin );
		float sy = point_y ( origin );

		if ( !origin.on ) {

			const outline_point& next = shape.points [ static_cast < size_t > ( first + ( start - first + 1 ) % count ) ];

			sx = ( sx + point_x ( next ) ) * 0.5f;
			sy = ( sy + point_y ( next ) ) * 0.5f;

		}

		float px = sx;
		float py = sy;
		bool pending = false;
		float cx = 0.0f;
		float cy = 0.0f;

		for ( int32_t k = 1; k <= count; k++ ) {

			const outline_point& p = shape.points [ static_cast < size_t > ( first + ( start - first + k ) % count ) ];
			float x = point_x ( p );
			float y = point_y ( p );

			if ( k == count && origin.on ) {

				x = sx;
				y = sy;

			}

			if ( p.on || k == count ) {

				if ( pending )
					acc.curve ( px, py, cx, cy, x, y );
				else
					acc.line ( px, py, x, y );

				px = x;
				py = y;
				pending = false;

			} else if ( pending ) {

				float mx = ( cx + x ) * 0.5f;
				float my = ( cy + y ) * 0.5f;

				acc.curve ( px, py, cx, cy, mx, my );
				px = mx;
				py = my;
				cx = x;
				cy = y;

			} else {

				cx = x;
				cy = y;
				pending = true;

			}

		}

		if ( pending )
			acc.curve ( px, py, cx, cy, sx, sy );
		else if ( px != sx || py != sy )
			acc.line ( px, py, sx, sy );

		first = end + 1;

	}

	out.width = acc.width;
	out.height = height;
	out.left = left;
	out.top = top;
	out.alpha.resize ( static_cast < size_t > ( acc.width ) * static_cast < size_t > ( height ) );

	float sum = 0.0f;

	for ( size_t i = 0; i < out.alpha.size ( ); i++ ) {

		sum += acc.cells [ i ];

		float value = sum < 0.0f ? -sum : sum;

		if ( value > 1.0f )
			value = 1.0f;

		out.alpha [ i ] = static_cast < uint8_t > ( value * 255.0f + 0.5f );

	}

}