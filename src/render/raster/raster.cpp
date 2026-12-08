#include "render/raster/raster.h"
#include "base/math/math.h"

float render::raster_clampf ( float value, float low, float high ) {

	return value < low ? low : ( value > high ? high : value );

}

float render::raster_rounded_box ( float px, float py, float hx, float hy, float radius ) {

	float qx = math::abs ( px ) - hx + radius;
	float qy = math::abs ( py ) - hy + radius;
	float ox = qx > 0.0f ? qx : 0.0f;
	float oy = qy > 0.0f ? qy : 0.0f;
	float outside = math::sqrt ( ox * ox + oy * oy );
	float inside = qx > qy ? qx : qy;

	return outside + ( inside < 0.0f ? inside : 0.0f ) - radius;

}

float render::raster_gaussian ( float x, float sigma ) {

	return math::exp ( -( x * x ) / ( 2.0f * sigma * sigma ) ) / ( 2.5066282746f * sigma );

}

float render::raster_erf_approx ( float x ) {

	float s = x < 0.0f ? -1.0f : 1.0f;
	float a = math::abs ( x );
	float t = 1.0f + ( 0.278393f + ( 0.230389f + 0.078108f * ( a * a ) ) * a ) * a;

	t *= t;

	return s - s / ( t * t );

}

float render::raster_shadow_x ( float x, float y, float sigma, float corner, float hx, float hy ) {

	float delta = hy - corner - math::abs ( y );

	delta = delta < 0.0f ? delta : 0.0f;

	float under = corner * corner - delta * delta;
	float curved = hx - corner + math::sqrt ( under > 0.0f ? under : 0.0f );
	float low = 0.5f + 0.5f * raster_erf_approx ( ( x - curved ) * ( 0.7071067f / sigma ) );
	float high = 0.5f + 0.5f * raster_erf_approx ( ( x + curved ) * ( 0.7071067f / sigma ) );

	return high - low;

}

float render::raster_rounded_box_shadow ( float px, float py, float hx, float hy, float sigma, float corner ) {

	float low = py - hy;
	float high = py + hy;
	float start = raster_clampf ( -3.0f * sigma, low, high );
	float end = raster_clampf ( 3.0f * sigma, low, high );
	float step = ( end - start ) / 6.0f;
	float y = start + step * 0.5f;
	float value = 0.0f;

	for ( int32_t i = 0; i < 6; i++ ) {

		value += raster_shadow_x ( px, py - y, sigma, corner, hx, hy ) * raster_gaussian ( y, sigma ) * step;
		y += step;

	}

	return value;

}

float render::raster_polygon_distance ( float px, float py, const float* vx, const float* vy ) {

	float d = ( px - vx [ 0 ] ) * ( px - vx [ 0 ] ) + ( py - vy [ 0 ] ) * ( py - vy [ 0 ] );
	float s = 1.0f;

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t j = ( i + 3 ) % 4;
		float ex = vx [ j ] - vx [ i ];
		float ey = vy [ j ] - vy [ i ];
		float wx = px - vx [ i ];
		float wy = py - vy [ i ];
		float ee = ex * ex + ey * ey;
		float t = raster_clampf ( ( wx * ex + wy * ey ) / ( ee > 1e-6f ? ee : 1e-6f ), 0.0f, 1.0f );
		float bx = wx - ex * t;
		float by = wy - ey * t;
		float dd = bx * bx + by * by;

		d = dd < d ? dd : d;

		bool c0 = py >= vy [ i ];
		bool c1 = py < vy [ j ];
		bool c2 = ex * wy > ey * wx;

		if ( ( c0 && c1 && c2 ) || ( !c0 && !c1 && !c2 ) )
			s = -s;

	}

	return s * math::sqrt ( d );

}

void render::raster_blend ( float* p, float r, float g, float b, float a ) {

	float keep = 1.0f - a;

	p [ 0 ] = r + p [ 0 ] * keep;
	p [ 1 ] = g + p [ 1 ] * keep;
	p [ 2 ] = b + p [ 2 ] * keep;
	p [ 3 ] = a + p [ 3 ] * keep;

}

void render::raster_clear ( pixel_target& target, color fill ) {

	float r = fill.r * fill.a;
	float g = fill.g * fill.a;
	float b = fill.b * fill.a;
	size_t total = static_cast < size_t > ( target.width ) * static_cast < size_t > ( target.height );

	for ( size_t i = 0; i < total; i++ ) {

		float* p = target.pixels + i * 4;

		p [ 0 ] = r;
		p [ 1 ] = g;
		p [ 2 ] = b;
		p [ 3 ] = fill.a;

	}

}

void render::raster_quad ( pixel_target& target, const quad& shape ) {

	int32_t type = static_cast < int32_t > ( shape.shape [ 3 ] );
	float pad = type == static_cast < int32_t > ( kind::SHADOW ) ? shape.shape [ 1 ] * 3.0f + 2.0f : 1.5f;
	float low_x = base::max ( shape.rect [ 0 ] - pad, shape.clip [ 0 ] - 1.0f );
	float low_y = base::max ( shape.rect [ 1 ] - pad, shape.clip [ 1 ] - 1.0f );
	float high_x = base::min ( shape.rect [ 0 ] + shape.rect [ 2 ] + pad, shape.clip [ 2 ] + 1.0f );
	float high_y = base::min ( shape.rect [ 1 ] + shape.rect [ 3 ] + pad, shape.clip [ 3 ] + 1.0f );
	int32_t x0 = base::max ( static_cast < int32_t > ( math::floor ( low_x ) ), 0 );
	int32_t y0 = base::max ( static_cast < int32_t > ( math::floor ( low_y ) ), 0 );
	int32_t x1 = base::min ( static_cast < int32_t > ( math::ceil ( high_x ) ), target.width );
	int32_t y1 = base::min ( static_cast < int32_t > ( math::ceil ( high_y ) ), target.height );

	if ( x0 >= x1 || y0 >= y1 )
		return;

	float hx = shape.rect [ 2 ] * 0.5f;
	float hy = shape.rect [ 3 ] * 0.5f;
	float cx = shape.rect [ 0 ] + hx;
	float cy = shape.rect [ 1 ] + hy;
	float radius = base::min ( shape.shape [ 0 ], base::min ( hx, hy ) );
	const float* fill = shape.fill;
	const float* stroke = shape.stroke;
	float soft = base::max ( shape.shape [ 1 ], 1.0f );
	bool plain = type == static_cast < int32_t > ( kind::FILL ) && radius <= 0.0f && shape.shape [ 2 ] <= 0.0f && soft <= 1.0f;
	float vx [ 4 ] = { shape.data [ 0 ], shape.data [ 2 ], shape.extra [ 0 ], shape.extra [ 2 ] };
	float vy [ 4 ] = { shape.data [ 1 ], shape.data [ 3 ], shape.extra [ 1 ], shape.extra [ 3 ] };

	for ( int32_t y = y0; y < y1; y++ ) {

		float py = static_cast < float > ( y ) + 0.5f;
		float* row = target.pixels + ( static_cast < size_t > ( y ) * static_cast < size_t > ( target.width ) ) * 4;
		float clip_y = base::min ( py - shape.clip [ 1 ], shape.clip [ 3 ] - py );

		for ( int32_t x = x0; x < x1; x++ ) {

			float px = static_cast < float > ( x ) + 0.5f;
			float inside = base::min ( base::min ( px - shape.clip [ 0 ], shape.clip [ 2 ] - px ), clip_y );
			float mask = math::saturate ( inside + 0.5f );

			if ( mask <= 0.0f )
				continue;

			float lx = px - cx;
			float ly = py - cy;
			float out [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

			if ( plain ) {

				float coverage = math::saturate ( 0.5f - raster_rounded_box ( lx, ly, hx, hy, 0.0f ) ) * mask;

				if ( coverage <= 0.0f )
					continue;

				raster_blend ( row + x * 4, fill [ 0 ] * coverage, fill [ 1 ] * coverage, fill [ 2 ] * coverage, fill [ 3 ] * coverage );

				continue;

			}

			if ( type == static_cast < int32_t > ( kind::FILL ) ) {

				float d = raster_rounded_box ( lx, ly, hx, hy, radius );
				float coverage = math::saturate ( 0.5f - d / soft );

				for ( int32_t c = 0; c < 4; c++ )
					out [ c ] = fill [ c ] * coverage;

				if ( shape.shape [ 2 ] > 0.0f ) {

					float inner = math::saturate ( 0.5f - ( d + shape.shape [ 2 ] ) / soft );
					float edge = coverage - inner > 0.0f ? coverage - inner : 0.0f;

					for ( int32_t c = 0; c < 4; c++ )
						out [ c ] = fill [ c ] * inner + stroke [ c ] * edge;

				}

			} else if ( type == static_cast < int32_t > ( kind::SHADOW ) ) {

				float sigma = base::max ( shape.shape [ 1 ], 0.5f );
				float value = math::saturate ( raster_rounded_box_shadow ( lx, ly, hx, hy, sigma, radius ) );

				for ( int32_t c = 0; c < 4; c++ )
					out [ c ] = fill [ c ] * value;

			} else if ( type == static_cast < int32_t > ( kind::GRADIENT ) ) {

				float coverage = math::saturate ( 0.5f - raster_rounded_box ( lx, ly, hx, hy, radius ) );
				float abx = shape.data [ 2 ] - shape.data [ 0 ];
				float aby = shape.data [ 3 ] - shape.data [ 1 ];
				float ab = abx * abx + aby * aby;
				float t = math::saturate ( ( ( px - shape.data [ 0 ] ) * abx + ( py - shape.data [ 1 ] ) * aby ) / ( ab > 1e-4f ? ab : 1e-4f ) );

				t = t * t * ( 3.0f - 2.0f * t );

				for ( int32_t c = 0; c < 4; c++ )
					out [ c ] = ( fill [ c ] + ( stroke [ c ] - fill [ c ] ) * t ) * coverage;

			} else if ( type == static_cast < int32_t > ( kind::POLYGON ) ) {

				float coverage = math::saturate ( 0.5f - ( raster_polygon_distance ( px, py, vx, vy ) - shape.shape [ 0 ] ) );

				for ( int32_t c = 0; c < 4; c++ )
					out [ c ] = fill [ c ] * coverage;

			} else if ( type == static_cast < int32_t > ( kind::RING ) ) {

				float width = shape.shape [ 2 ];
				float d = math::sqrt ( lx * lx + ly * ly ) - ( hx - width * 0.5f );
				float coverage = math::saturate ( 0.5f - ( math::abs ( d ) - width * 0.5f ) );
				float sweep = shape.data [ 1 ];

				if ( sweep < 0.999f && coverage > 0.0f ) {

					float angle = math::atan2 ( lx, -ly ) / 6.2831853f + 1.0f;

					angle -= math::floor ( angle );

					float along = angle - shape.data [ 0 ] + 1.0f;

					along -= math::floor ( along );

					float circumference = 6.2831853f * base::max ( hx - width * 0.5f, 1.0f );
					float head = ( sweep - along ) * circumference;
					float tail = ( along > 0.5f + sweep * 0.5f ? along - 1.0f : along ) * circumference;

					coverage *= math::saturate ( head + 0.5f ) * math::saturate ( tail + 0.5f );

				}

				for ( int32_t c = 0; c < 4; c++ )
					out [ c ] = fill [ c ] * coverage;

			} else if ( type != static_cast < int32_t > ( kind::TEXTURE ) ) {

				float coverage = math::saturate ( 0.5f - raster_rounded_box ( lx, ly, hx, hy, radius ) );

				for ( int32_t c = 0; c < 4; c++ )
					out [ c ] = fill [ c ] * coverage;

			}

			if ( out [ 3 ] <= 0.0f && out [ 0 ] <= 0.0f && out [ 1 ] <= 0.0f && out [ 2 ] <= 0.0f )
				continue;

			raster_blend ( row + x * 4, out [ 0 ] * mask, out [ 1 ] * mask, out [ 2 ] * mask, out [ 3 ] * mask );

		}

	}

}

void render::raster_image ( pixel_target& target, const quad& shape, const uint8_t* bgra, int32_t width, int32_t height ) {

	if ( !bgra || width <= 0 || height <= 0 || shape.rect [ 2 ] <= 0.0f || shape.rect [ 3 ] <= 0.0f )
		return;

	int32_t x0 = base::max ( static_cast < int32_t > ( math::floor ( base::max ( shape.rect [ 0 ], shape.clip [ 0 ] ) ) ), 0 );
	int32_t y0 = base::max ( static_cast < int32_t > ( math::floor ( base::max ( shape.rect [ 1 ], shape.clip [ 1 ] ) ) ), 0 );
	int32_t x1 = base::min ( static_cast < int32_t > ( math::ceil ( base::min ( shape.rect [ 0 ] + shape.rect [ 2 ], shape.clip [ 2 ] ) ) ), target.width );
	int32_t y1 = base::min ( static_cast < int32_t > ( math::ceil ( base::min ( shape.rect [ 1 ] + shape.rect [ 3 ], shape.clip [ 3 ] ) ) ), target.height );
	float alpha = shape.fill [ 3 ];
	float step_x = static_cast < float > ( width ) / shape.rect [ 2 ];
	float step_y = static_cast < float > ( height ) / shape.rect [ 3 ];

	for ( int32_t y = y0; y < y1; y++ ) {

		float* row = target.pixels + static_cast < size_t > ( y ) * static_cast < size_t > ( target.width ) * 4;
		float from_y = ( static_cast < float > ( y ) - shape.rect [ 1 ] ) * step_y;
		float to_y = from_y + step_y;

		for ( int32_t x = x0; x < x1; x++ ) {

			float from_x = ( static_cast < float > ( x ) - shape.rect [ 0 ] ) * step_x;
			float to_x = from_x + step_x;
			int32_t sx0 = base::max ( static_cast < int32_t > ( math::floor ( from_x ) ), 0 );
			int32_t sy0 = base::max ( static_cast < int32_t > ( math::floor ( from_y ) ), 0 );
			int32_t sx1 = base::min ( base::max ( static_cast < int32_t > ( math::ceil ( to_x ) ), sx0 + 1 ), width );
			int32_t sy1 = base::min ( base::max ( static_cast < int32_t > ( math::ceil ( to_y ) ), sy0 + 1 ), height );
			float sum [ 4 ] = { };
			float weight = 0.0f;

			for ( int32_t sy = sy0; sy < sy1; sy++ ) {

				float wy = base::min ( static_cast < float > ( sy + 1 ), to_y ) - base::max ( static_cast < float > ( sy ), from_y );

				for ( int32_t sx = sx0; sx < sx1; sx++ ) {

					float wx = base::min ( static_cast < float > ( sx + 1 ), to_x ) - base::max ( static_cast < float > ( sx ), from_x );
					float w = base::max ( wx, 0.0f ) * base::max ( wy, 0.0f );
					const uint8_t* px = bgra + ( static_cast < size_t > ( sy ) * static_cast < size_t > ( width ) + static_cast < size_t > ( sx ) ) * 4;

					sum [ 0 ] += px [ 2 ] * w;
					sum [ 1 ] += px [ 1 ] * w;
					sum [ 2 ] += px [ 0 ] * w;
					sum [ 3 ] += px [ 3 ] * w;
					weight += w;

				}

			}

			if ( weight <= 0.0f )
				continue;

			float scale = alpha / ( weight * 255.0f );

			if ( sum [ 3 ] * scale > 0.0f )
				raster_blend ( row + x * 4, sum [ 0 ] * scale, sum [ 1 ] * scale, sum [ 2 ] * scale, sum [ 3 ] * scale );

		}

	}

}

void render::raster_mask ( pixel_target& target, const glyph_bitmap& mask, int32_t x, int32_t y, color tint, const float* clip ) {

	int32_t clip_x0 = base::max ( static_cast < int32_t > ( math::ceil ( clip [ 0 ] - 0.5f ) ), 0 );
	int32_t clip_y0 = base::max ( static_cast < int32_t > ( math::ceil ( clip [ 1 ] - 0.5f ) ), 0 );
	int32_t clip_x1 = base::min ( static_cast < int32_t > ( math::ceil ( clip [ 2 ] - 0.5f ) ), target.width );
	int32_t clip_y1 = base::min ( static_cast < int32_t > ( math::ceil ( clip [ 3 ] - 0.5f ) ), target.height );
	float r = tint.r * tint.a;
	float g = tint.g * tint.a;
	float b = tint.b * tint.a;

	for ( int32_t row = 0; row < mask.height; row++ ) {

		int32_t ty = y + row;

		if ( ty < clip_y0 || ty >= clip_y1 )
			continue;

		const uint8_t* source = mask.alpha.data ( ) + static_cast < size_t > ( row ) * static_cast < size_t > ( mask.width );
		float* line = target.pixels + static_cast < size_t > ( ty ) * static_cast < size_t > ( target.width ) * 4;

		for ( int32_t column = 0; column < mask.width; column++ ) {

			int32_t tx = x + column;

			if ( tx < clip_x0 || tx >= clip_x1 || !source [ column ] )
				continue;

			float coverage = static_cast < float > ( source [ column ] ) * ( 1.0f / 255.0f );

			coverage *= raster_text_contrast - ( raster_text_contrast - 1.0f ) * coverage;

			raster_blend ( line + tx * 4, r * coverage, g * coverage, b * coverage, tint.a * coverage );

		}

	}

}

void render::raster_bgra ( const pixel_target& target, uint8_t* out, int32_t stride, int32_t width, int32_t height, color underlay, bool straight ) {

	width = base::min ( width, target.width );
	height = base::min ( height, target.height );

	for ( int32_t y = 0; y < height; y++ ) {

		const float* row = target.pixels + static_cast < size_t > ( y ) * static_cast < size_t > ( target.width ) * 4;
		uint8_t* line = out + static_cast < size_t > ( y ) * static_cast < size_t > ( stride );

		for ( int32_t x = 0; x < width; x++ ) {

			float r = row [ x * 4 + 0 ];
			float g = row [ x * 4 + 1 ];
			float b = row [ x * 4 + 2 ];
			float a = row [ x * 4 + 3 ];

			if ( underlay.a > 0.0f ) {

				r += underlay.r * ( 1.0f - a );
				g += underlay.g * ( 1.0f - a );
				b += underlay.b * ( 1.0f - a );
				a = 1.0f;

			} else if ( straight && a > 0.0f ) {

				r /= a;
				g /= a;
				b /= a;

			}

			line [ x * 4 + 0 ] = static_cast < uint8_t > ( math::saturate ( b ) * 255.0f + 0.5f );
			line [ x * 4 + 1 ] = static_cast < uint8_t > ( math::saturate ( g ) * 255.0f + 0.5f );
			line [ x * 4 + 2 ] = static_cast < uint8_t > ( math::saturate ( r ) * 255.0f + 0.5f );
			line [ x * 4 + 3 ] = static_cast < uint8_t > ( math::saturate ( a ) * 255.0f + 0.5f );

		}

	}

}