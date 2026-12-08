#include "assets/quickhull/quickhull.h"
#include "base/math/math.h"

double assets::hull_epsilon ( const float* points, int32_t count ) {

	double extent = 0.0;

	for ( int32_t i = 0; i < count * 3; i++ )
		extent = base::max ( extent, static_cast < double > ( math::abs ( points [ i ] ) ) );

	return base::max ( extent, 1.0 ) * 2e-6;

}

bool assets::plane_from ( const float* points, int32_t a, int32_t b, int32_t c, double* normal, double& offset ) {

	double u [ 3 ];
	double v [ 3 ];

	for ( int32_t k = 0; k < 3; k++ ) {

		u [ k ] = static_cast < double > ( points [ b * 3 + k ] ) - points [ a * 3 + k ];
		v [ k ] = static_cast < double > ( points [ c * 3 + k ] ) - points [ a * 3 + k ];

	}

	normal [ 0 ] = u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ];
	normal [ 1 ] = u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ];
	normal [ 2 ] = u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ];

	double length = normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ];

	if ( length <= 1e-30 )
		return false;

	length = static_cast < double > ( math::sqrt ( static_cast < float > ( length ) ) );

	double refined = length;

	for ( int32_t step = 0; step < 3; step++ )
		refined = 0.5 * ( refined + ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] ) / refined );

	for ( int32_t k = 0; k < 3; k++ )
		normal [ k ] /= refined;

	offset = normal [ 0 ] * points [ a * 3 ] + normal [ 1 ] * points [ a * 3 + 1 ] + normal [ 2 ] * points [ a * 3 + 2 ];

	return true;

}

double assets::plane_distance ( const float* points, int32_t point, const double* normal, double offset ) {

	return normal [ 0 ] * points [ point * 3 ] + normal [ 1 ] * points [ point * 3 + 1 ] + normal [ 2 ] * points [ point * 3 + 2 ] - offset;

}

bool assets::build_quickhull ( const float* points, int32_t count, hull_result& out ) {

	out.used.clear ( );
	out.faces.clear ( );

	if ( count < 4 )
		return false;

	double epsilon = hull_epsilon ( points, count );
	int32_t extremes [ 6 ] = { };

	for ( int32_t i = 1; i < count; i++ )
		for ( int32_t k = 0; k < 3; k++ ) {

			if ( points [ i * 3 + k ] < points [ extremes [ k * 2 ] * 3 + k ] )
				extremes [ k * 2 ] = i;

			if ( points [ i * 3 + k ] > points [ extremes [ k * 2 + 1 ] * 3 + k ] )
				extremes [ k * 2 + 1 ] = i;

		}

	auto distance2 = [ & ] ( int32_t a, int32_t b ) {

		double sum = 0.0;

		for ( int32_t k = 0; k < 3; k++ ) {

			double d = static_cast < double > ( points [ a * 3 + k ] ) - points [ b * 3 + k ];

			sum += d * d;

		}

		return sum;

	};

	int32_t a = extremes [ 0 ];
	int32_t b = extremes [ 1 ];

	for ( int32_t i = 0; i < 6; i++ )
		for ( int32_t j = i + 1; j < 6; j++ )
			if ( distance2 ( extremes [ i ], extremes [ j ] ) > distance2 ( a, b ) ) {

				a = extremes [ i ];
				b = extremes [ j ];

			}

	if ( distance2 ( a, b ) <= epsilon * epsilon )
		return false;

	int32_t c = -1;
	double best = 0.0;

	for ( int32_t i = 0; i < count; i++ ) {

		double normal [ 3 ];
		double offset = 0.0;

		if ( i == a || i == b || !plane_from ( points, a, b, i, normal, offset ) )
			continue;

		double u [ 3 ];
		double v [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			u [ k ] = static_cast < double > ( points [ b * 3 + k ] ) - points [ a * 3 + k ];
			v [ k ] = static_cast < double > ( points [ i * 3 + k ] ) - points [ a * 3 + k ];

		}

		double cross [ 3 ] = { u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ], u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ], u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ] };
		double area = cross [ 0 ] * cross [ 0 ] + cross [ 1 ] * cross [ 1 ] + cross [ 2 ] * cross [ 2 ];

		if ( area > best ) {

			best = area;
			c = i;

		}

	}

	if ( c < 0 )
		return false;

	double base_normal [ 3 ];
	double base_offset = 0.0;
	int32_t d = -1;

	plane_from ( points, a, b, c, base_normal, base_offset );
	best = epsilon;

	for ( int32_t i = 0; i < count; i++ ) {

		double distance = math::abs ( static_cast < float > ( plane_distance ( points, i, base_normal, base_offset ) ) );

		if ( distance > best ) {

			best = distance;
			d = i;

		}

	}

	if ( d < 0 )
		return false;

	base::list < hull_triangle > triangles;
	double inside [ 3 ] = { };

	for ( int32_t k = 0; k < 3; k++ )
		inside [ k ] = ( static_cast < double > ( points [ a * 3 + k ] ) + points [ b * 3 + k ] + points [ c * 3 + k ] + points [ d * 3 + k ] ) * 0.25;

	const int32_t simplex [ 4 ] [ 3 ] = { { a, b, c }, { a, b, d }, { a, c, d }, { b, c, d } };

	auto add_triangle = [ & ] ( int32_t x, int32_t y, int32_t z ) {

		hull_triangle& made = triangles.emplace ( );

		made.corners [ 0 ] = x;
		made.corners [ 1 ] = y;
		made.corners [ 2 ] = z;
		plane_from ( points, x, y, z, made.normal, made.offset );

		return triangles.count ( ) - 1;

	};

	for ( const auto& face : simplex ) {

		int32_t made = add_triangle ( face [ 0 ], face [ 1 ], face [ 2 ] );
		hull_triangle& tri = triangles [ static_cast < size_t > ( made ) ];
		double side = tri.normal [ 0 ] * inside [ 0 ] + tri.normal [ 1 ] * inside [ 1 ] + tri.normal [ 2 ] * inside [ 2 ] - tri.offset;

		if ( side > 0.0 ) {

			int32_t swap = tri.corners [ 1 ];

			tri.corners [ 1 ] = tri.corners [ 2 ];
			tri.corners [ 2 ] = swap;
			plane_from ( points, tri.corners [ 0 ], tri.corners [ 1 ], tri.corners [ 2 ], tri.normal, tri.offset );

		}

	}

	auto assign = [ & ] ( int32_t point, int32_t first ) {

		int32_t target = -1;
		double far = epsilon;

		for ( int32_t t = first; t < triangles.count ( ); t++ ) {

			const hull_triangle& tri = triangles [ static_cast < size_t > ( t ) ];

			if ( !tri.alive )
				continue;

			double distance = plane_distance ( points, point, tri.normal, tri.offset );

			if ( distance > far ) {

				far = distance;
				target = t;

			}

		}

		if ( target >= 0 )
			triangles [ static_cast < size_t > ( target ) ].outside.push ( point );

	};

	for ( int32_t i = 0; i < count; i++ )
		if ( i != a && i != b && i != c && i != d )
			assign ( i, 0 );

	for ( int32_t guard = 0; guard < count * 8 + 64; guard++ ) {

		int32_t face = -1;

		for ( int32_t t = 0; t < triangles.count ( ) && face < 0; t++ )
			if ( triangles [ static_cast < size_t > ( t ) ].alive && !triangles [ static_cast < size_t > ( t ) ].outside.empty ( ) )
				face = t;

		if ( face < 0 )
			break;

		int32_t apex = -1;
		double far = -1.0;

		for ( int32_t point : triangles [ static_cast < size_t > ( face ) ].outside ) {

			double distance = plane_distance ( points, point, triangles [ static_cast < size_t > ( face ) ].normal, triangles [ static_cast < size_t > ( face ) ].offset );

			if ( distance > far ) {

				far = distance;
				apex = point;

			}

		}

		base::list < int32_t > visible;

		for ( int32_t t = 0; t < triangles.count ( ); t++ )
			if ( triangles [ static_cast < size_t > ( t ) ].alive && plane_distance ( points, apex, triangles [ static_cast < size_t > ( t ) ].normal, triangles [ static_cast < size_t > ( t ) ].offset ) > epsilon )
				visible.push ( t );

		base::list < int32_t > horizon;

		for ( int32_t t : visible ) {

			const hull_triangle& tri = triangles [ static_cast < size_t > ( t ) ];

			for ( int32_t e = 0; e < 3; e++ ) {

				int32_t u = tri.corners [ e ];
				int32_t v = tri.corners [ ( e + 1 ) % 3 ];
				bool shared = false;

				for ( int32_t other : visible ) {

					const hull_triangle& next = triangles [ static_cast < size_t > ( other ) ];

					for ( int32_t f = 0; f < 3 && !shared; f++ )
						shared = next.corners [ f ] == v && next.corners [ ( f + 1 ) % 3 ] == u;

				}

				if ( !shared ) {

					horizon.push ( u );
					horizon.push ( v );

				}

			}

		}

		base::list < int32_t > orphans;

		for ( int32_t t : visible ) {

			hull_triangle& tri = triangles [ static_cast < size_t > ( t ) ];

			for ( int32_t point : tri.outside )
				if ( point != apex )
					orphans.push ( point );

			tri.outside.clear ( );
			tri.alive = false;

		}

		int32_t first_new = triangles.count ( );

		for ( int32_t h = 0; h + 1 < horizon.count ( ); h += 2 )
			add_triangle ( horizon [ static_cast < size_t > ( h ) ], horizon [ static_cast < size_t > ( h + 1 ) ], apex );

		for ( int32_t point : orphans )
			assign ( point, first_new );

	}

	merge_coplanar ( points, triangles, epsilon, out );

	return !out.faces.empty ( );

}

void assets::merge_coplanar ( const float* points, const base::list < hull_triangle >& triangles, double epsilon, hull_result& out ) {

	base::list < int32_t > alive;
	base::list < int32_t > group;

	for ( int32_t t = 0; t < triangles.count ( ); t++ )
		if ( triangles [ static_cast < size_t > ( t ) ].alive )
			alive.push ( t );

	for ( int32_t i = 0; i < alive.count ( ); i++ )
		group.push ( i );

	auto root = [ & ] ( int32_t i ) {

		while ( group [ static_cast < size_t > ( i ) ] != i )
			i = group [ static_cast < size_t > ( i ) ] = group [ static_cast < size_t > ( group [ static_cast < size_t > ( i ) ] ) ];

		return i;

	};

	for ( int32_t i = 0; i < alive.count ( ); i++ )
		for ( int32_t j = i + 1; j < alive.count ( ); j++ ) {

			const hull_triangle& x = triangles [ static_cast < size_t > ( alive [ static_cast < size_t > ( i ) ] ) ];
			const hull_triangle& y = triangles [ static_cast < size_t > ( alive [ static_cast < size_t > ( j ) ] ) ];
			bool adjacent = false;

			for ( int32_t e = 0; e < 3 && !adjacent; e++ )
				for ( int32_t f = 0; f < 3 && !adjacent; f++ )
					adjacent = x.corners [ e ] == y.corners [ ( f + 1 ) % 3 ] && x.corners [ ( e + 1 ) % 3 ] == y.corners [ f ];

			if ( !adjacent )
				continue;

			double dot = x.normal [ 0 ] * y.normal [ 0 ] + x.normal [ 1 ] * y.normal [ 1 ] + x.normal [ 2 ] * y.normal [ 2 ];
			bool flat = dot > 1.0 - 1e-6;

			for ( int32_t k = 0; k < 3 && flat; k++ )
				flat = math::abs ( static_cast < float > ( plane_distance ( points, y.corners [ k ], x.normal, x.offset ) ) ) <= epsilon * 4.0;

			if ( flat )
				group [ static_cast < size_t > ( root ( i ) ) ] = root ( j );

		}

	base::list < bool > seen;

	for ( int32_t i = 0; i < alive.count ( ); i++ )
		seen.push ( false );

	for ( int32_t i = 0; i < alive.count ( ); i++ ) {

		int32_t top = root ( i );

		if ( seen [ static_cast < size_t > ( top ) ] )
			continue;

		seen [ static_cast < size_t > ( top ) ] = true;

		base::list < int32_t > edges;
		double normal [ 3 ] = { };
		double weight = 0.0;

		for ( int32_t j = 0; j < alive.count ( ); j++ ) {

			if ( root ( j ) != top )
				continue;

			const hull_triangle& tri = triangles [ static_cast < size_t > ( alive [ static_cast < size_t > ( j ) ] ) ];

			for ( int32_t e = 0; e < 3; e++ ) {

				edges.push ( tri.corners [ e ] );
				edges.push ( tri.corners [ ( e + 1 ) % 3 ] );

			}

			for ( int32_t k = 0; k < 3; k++ )
				normal [ k ] += tri.normal [ k ];

			weight += 1.0;

		}

		base::list < int32_t > boundary;

		for ( int32_t e = 0; e + 1 < edges.count ( ); e += 2 ) {

			bool inner = false;

			for ( int32_t f = 0; f + 1 < edges.count ( ) && !inner; f += 2 )
				inner = edges [ static_cast < size_t > ( f ) ] == edges [ static_cast < size_t > ( e + 1 ) ] && edges [ static_cast < size_t > ( f + 1 ) ] == edges [ static_cast < size_t > ( e ) ];

			if ( !inner ) {

				boundary.push ( edges [ static_cast < size_t > ( e ) ] );
				boundary.push ( edges [ static_cast < size_t > ( e + 1 ) ] );

			}

		}

		if ( boundary.count ( ) < 6 )
			continue;

		hull_face& face = out.faces.emplace ( );
		int32_t start = boundary [ 0 ];
		int32_t at = start;

		for ( int32_t steps = 0; steps < boundary.count ( ) / 2; steps++ ) {

			face.corners.push ( at );

			int32_t next = -1;

			for ( int32_t e = 0; e + 1 < boundary.count ( ) && next < 0; e += 2 )
				if ( boundary [ static_cast < size_t > ( e ) ] == at )
					next = boundary [ static_cast < size_t > ( e + 1 ) ];

			if ( next < 0 || next == start )
				break;

			at = next;

		}

		double length = math::sqrt ( static_cast < float > ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] ) );

		for ( int32_t k = 0; k < 3; k++ )
			face.normal [ k ] = length > 0.0 ? normal [ k ] / length : 0.0;

		double offset = 0.0;

		for ( int32_t corner : face.corners )
			offset += face.normal [ 0 ] * points [ corner * 3 ] + face.normal [ 1 ] * points [ corner * 3 + 1 ] + face.normal [ 2 ] * points [ corner * 3 + 2 ];

		face.offset = offset / static_cast < double > ( face.corners.count ( ) );

	}

	for ( const hull_face& face : out.faces )
		for ( int32_t corner : face.corners ) {

			bool known = false;

			for ( int32_t used : out.used )
				known = known || used == corner;

			if ( !known )
				out.used.push ( corner );

		}

	for ( int32_t i = 1; i < out.used.count ( ); i++ )
		for ( int32_t j = i; j > 0 && out.used [ static_cast < size_t > ( j - 1 ) ] > out.used [ static_cast < size_t > ( j ) ]; j-- ) {

			int32_t swap = out.used [ static_cast < size_t > ( j ) ];

			out.used [ static_cast < size_t > ( j ) ] = out.used [ static_cast < size_t > ( j - 1 ) ];
			out.used [ static_cast < size_t > ( j - 1 ) ] = swap;

		}

}

bool assets::hull_is_convex ( const float* points, int32_t count, const hull_result& hull, double epsilon ) {

	if ( hull.faces.count ( ) < 4 )
		return false;

	for ( const hull_face& face : hull.faces ) {

		if ( face.corners.count ( ) < 3 )
			return false;

		double length = face.normal [ 0 ] * face.normal [ 0 ] + face.normal [ 1 ] * face.normal [ 1 ] + face.normal [ 2 ] * face.normal [ 2 ];

		if ( length < 0.99 || length > 1.01 )
			return false;

		for ( int32_t i = 0; i < count; i++ )
			if ( plane_distance ( points, i, face.normal, face.offset ) > epsilon * 16.0 )
				return false;

		for ( int32_t corner : face.corners )
			if ( math::abs ( static_cast < float > ( plane_distance ( points, corner, face.normal, face.offset ) ) ) > epsilon * 16.0 )
				return false;

	}

	base::list < int32_t > edges;

	for ( const hull_face& face : hull.faces )
		for ( int32_t i = 0; i < face.corners.count ( ); i++ ) {

			edges.push ( face.corners [ static_cast < size_t > ( i ) ] );
			edges.push ( face.corners [ static_cast < size_t > ( ( i + 1 ) % face.corners.count ( ) ) ] );

		}

	for ( int32_t e = 0; e + 1 < edges.count ( ); e += 2 ) {

		int32_t twins = 0;

		for ( int32_t f = 0; f + 1 < edges.count ( ); f += 2 )
			twins += edges [ static_cast < size_t > ( f ) ] == edges [ static_cast < size_t > ( e + 1 ) ] && edges [ static_cast < size_t > ( f + 1 ) ] == edges [ static_cast < size_t > ( e ) ] ? 1 : 0;

		if ( twins != 1 )
			return false;

	}

	return true;

}

bool assets::build_plane_hull ( const float* points, int32_t count, hull_result& out ) {

	out.used.clear ( );
	out.faces.clear ( );

	if ( count < 4 )
		return false;

	double epsilon = hull_epsilon ( points, count ) * 4.0;

	for ( int32_t a = 0; a < count; a++ )
		for ( int32_t b = a + 1; b < count; b++ )
			for ( int32_t c = b + 1; c < count; c++ ) {

				double normal [ 3 ];
				double offset = 0.0;

				if ( !plane_from ( points, a, b, c, normal, offset ) )
					continue;

				int32_t above = 0;
				int32_t below = 0;

				for ( int32_t i = 0; i < count && ( above == 0 || below == 0 ); i++ ) {

					double distance = plane_distance ( points, i, normal, offset );

					above += distance > epsilon ? 1 : 0;
					below += distance < -epsilon ? 1 : 0;

				}

				if ( above > 0 && below > 0 )
					continue;

				if ( above > 0 ) {

					for ( int32_t k = 0; k < 3; k++ )
						normal [ k ] = -normal [ k ];

					offset = -offset;

				}

				bool known = false;

				for ( const hull_face& face : out.faces )
					known = known || ( face.normal [ 0 ] * normal [ 0 ] + face.normal [ 1 ] * normal [ 1 ] + face.normal [ 2 ] * normal [ 2 ] > 1.0 - 1e-7 && math::abs ( static_cast < float > ( face.offset - offset ) ) <= epsilon );

				if ( known )
					continue;

				hull_face& face = out.faces.emplace ( );
				double center [ 3 ] = { };

				for ( int32_t k = 0; k < 3; k++ )
					face.normal [ k ] = normal [ k ];

				face.offset = offset;

				for ( int32_t i = 0; i < count; i++ )
					if ( math::abs ( static_cast < float > ( plane_distance ( points, i, normal, offset ) ) ) <= epsilon ) {

						bool duplicate = false;

						for ( int32_t corner : face.corners ) {

							double d = 0.0;

							for ( int32_t k = 0; k < 3; k++ )
								d += ( static_cast < double > ( points [ corner * 3 + k ] ) - points [ i * 3 + k ] ) * ( static_cast < double > ( points [ corner * 3 + k ] ) - points [ i * 3 + k ] );

							duplicate = duplicate || d <= epsilon * epsilon;

						}

						if ( duplicate )
							continue;

						face.corners.push ( i );

						for ( int32_t k = 0; k < 3; k++ )
							center [ k ] += points [ i * 3 + k ];

					}

				for ( int32_t k = 0; k < 3; k++ )
					center [ k ] /= static_cast < double > ( face.corners.count ( ) );

				double axis_u [ 3 ] = { static_cast < double > ( points [ face.corners [ 0 ] * 3 ] ) - center [ 0 ], static_cast < double > ( points [ face.corners [ 0 ] * 3 + 1 ] ) - center [ 1 ], static_cast < double > ( points [ face.corners [ 0 ] * 3 + 2 ] ) - center [ 2 ] };
				double axis_v [ 3 ] = { normal [ 1 ] * axis_u [ 2 ] - normal [ 2 ] * axis_u [ 1 ], normal [ 2 ] * axis_u [ 0 ] - normal [ 0 ] * axis_u [ 2 ], normal [ 0 ] * axis_u [ 1 ] - normal [ 1 ] * axis_u [ 0 ] };
				base::list < double > angles;

				for ( int32_t corner : face.corners ) {

					double d [ 3 ] = { points [ corner * 3 ] - center [ 0 ], points [ corner * 3 + 1 ] - center [ 1 ], points [ corner * 3 + 2 ] - center [ 2 ] };

					angles.push ( static_cast < double > ( math::atan2 ( static_cast < float > ( d [ 0 ] * axis_v [ 0 ] + d [ 1 ] * axis_v [ 1 ] + d [ 2 ] * axis_v [ 2 ] ), static_cast < float > ( d [ 0 ] * axis_u [ 0 ] + d [ 1 ] * axis_u [ 1 ] + d [ 2 ] * axis_u [ 2 ] ) ) ) );

				}

				for ( int32_t i = 1; i < face.corners.count ( ); i++ )
					for ( int32_t j = i; j > 0 && angles [ static_cast < size_t > ( j - 1 ) ] > angles [ static_cast < size_t > ( j ) ]; j-- ) {

						double angle = angles [ static_cast < size_t > ( j ) ];
						int32_t corner = face.corners [ static_cast < size_t > ( j ) ];

						angles [ static_cast < size_t > ( j ) ] = angles [ static_cast < size_t > ( j - 1 ) ];
						face.corners [ static_cast < size_t > ( j ) ] = face.corners [ static_cast < size_t > ( j - 1 ) ];
						angles [ static_cast < size_t > ( j - 1 ) ] = angle;
						face.corners [ static_cast < size_t > ( j - 1 ) ] = corner;

					}

			}

	for ( const hull_face& face : out.faces )
		for ( int32_t corner : face.corners ) {

			bool known = false;

			for ( int32_t used : out.used )
				known = known || used == corner;

			if ( !known )
				out.used.push ( corner );

		}

	for ( int32_t i = 1; i < out.used.count ( ); i++ )
		for ( int32_t j = i; j > 0 && out.used [ static_cast < size_t > ( j - 1 ) ] > out.used [ static_cast < size_t > ( j ) ]; j-- ) {

			int32_t swap = out.used [ static_cast < size_t > ( j ) ];

			out.used [ static_cast < size_t > ( j ) ] = out.used [ static_cast < size_t > ( j - 1 ) ];
			out.used [ static_cast < size_t > ( j - 1 ) ] = swap;

		}

	return out.faces.count ( ) >= 4;

}

bool assets::build_flat_hull ( const float* points, int32_t count, hull_result& out ) {

	out.used.clear ( );
	out.faces.clear ( );

	if ( count < 3 )
		return false;

	double normal [ 3 ] = { };
	double offset = 0.0;
	double best = 0.0;

	for ( int32_t a = 0; a < count; a++ )
		for ( int32_t b = a + 1; b < count; b++ )
			for ( int32_t c = b + 1; c < count; c++ ) {

				double candidate [ 3 ];
				double candidate_offset = 0.0;

				if ( !plane_from ( points, a, b, c, candidate, candidate_offset ) )
					continue;

				double u [ 3 ];
				double v [ 3 ];

				for ( int32_t k = 0; k < 3; k++ ) {

					u [ k ] = static_cast < double > ( points [ b * 3 + k ] ) - points [ a * 3 + k ];
					v [ k ] = static_cast < double > ( points [ c * 3 + k ] ) - points [ a * 3 + k ];

				}

				double cross [ 3 ] = { u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ], u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ], u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ] };
				double area = cross [ 0 ] * cross [ 0 ] + cross [ 1 ] * cross [ 1 ] + cross [ 2 ] * cross [ 2 ];

				if ( area > best ) {

					best = area;
					offset = candidate_offset;

					for ( int32_t k = 0; k < 3; k++ )
						normal [ k ] = candidate [ k ];

				}

			}

	if ( best <= 0.0 )
		return false;

	int32_t major = 0;

	for ( int32_t k = 1; k < 3; k++ )
		if ( math::abs ( static_cast < float > ( normal [ k ] ) ) > math::abs ( static_cast < float > ( normal [ major ] ) ) )
			major = k;

	int32_t ax = ( major + 1 ) % 3;
	int32_t ay = ( major + 2 ) % 3;
	base::list < int32_t > order;

	for ( int32_t i = 0; i < count; i++ )
		order.push ( i );

	for ( int32_t i = 1; i < count; i++ )
		for ( int32_t j = i; j > 0; j-- ) {

			int32_t p = order [ static_cast < size_t > ( j - 1 ) ];
			int32_t q = order [ static_cast < size_t > ( j ) ];

			if ( points [ p * 3 + ax ] < points [ q * 3 + ax ] || ( points [ p * 3 + ax ] == points [ q * 3 + ax ] && points [ p * 3 + ay ] <= points [ q * 3 + ay ] ) )
				break;

			order [ static_cast < size_t > ( j - 1 ) ] = q;
			order [ static_cast < size_t > ( j ) ] = p;

		}

	auto turn = [ & ] ( int32_t o, int32_t a, int32_t b ) {

		return ( static_cast < double > ( points [ a * 3 + ax ] ) - points [ o * 3 + ax ] ) * ( static_cast < double > ( points [ b * 3 + ay ] ) - points [ o * 3 + ay ] ) - ( static_cast < double > ( points [ a * 3 + ay ] ) - points [ o * 3 + ay ] ) * ( static_cast < double > ( points [ b * 3 + ax ] ) - points [ o * 3 + ax ] );

	};

	base::list < int32_t > ring;

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		int32_t floor = ring.count ( );

		for ( int32_t step = 0; step < count; step++ ) {

			int32_t p = order [ static_cast < size_t > ( pass == 0 ? step : count - 1 - step ) ];

			while ( ring.count ( ) >= floor + 2 && turn ( ring [ static_cast < size_t > ( ring.count ( ) - 2 ) ], ring [ static_cast < size_t > ( ring.count ( ) - 1 ) ], p ) <= 0.0 )
				ring.resize ( ring.count ( ) - 1 );

			ring.push ( p );

		}

		ring.resize ( ring.count ( ) - 1 );

	}

	if ( ring.count ( ) < 3 )
		return false;

	bool flip = normal [ major ] < 0.0;
	out.faces.emplace ( );
	out.faces.emplace ( );

	for ( int32_t i = 0; i < ring.count ( ); i++ ) {

		out.faces [ 0 ].corners.push ( ring [ static_cast < size_t > ( flip ? ring.count ( ) - 1 - i : i ) ] );
		out.faces [ 1 ].corners.push ( ring [ static_cast < size_t > ( flip ? i : ring.count ( ) - 1 - i ) ] );

	}

	for ( int32_t k = 0; k < 3; k++ ) {

		out.faces [ 0 ].normal [ k ] = normal [ k ];
		out.faces [ 1 ].normal [ k ] = -normal [ k ];

	}

	out.faces [ 0 ].offset = offset;
	out.faces [ 1 ].offset = -offset;

	for ( int32_t corner : out.faces [ 0 ].corners )
		out.used.push ( corner );

	for ( int32_t i = 1; i < out.used.count ( ); i++ )
		for ( int32_t j = i; j > 0 && out.used [ static_cast < size_t > ( j - 1 ) ] > out.used [ static_cast < size_t > ( j ) ]; j-- ) {

			int32_t swap = out.used [ static_cast < size_t > ( j ) ];

			out.used [ static_cast < size_t > ( j ) ] = out.used [ static_cast < size_t > ( j - 1 ) ];
			out.used [ static_cast < size_t > ( j - 1 ) ] = swap;

		}

	return true;

}

bool assets::build_hull ( const float* points, int32_t count, hull_result& out ) {

	bool built = build_quickhull ( points, count, out ) && hull_is_convex ( points, count, out, hull_epsilon ( points, count ) );

	if ( !built && count <= plane_hull_limit )
		built = build_plane_hull ( points, count, out ) || build_flat_hull ( points, count, out );

	if ( built )
		merge_flush_faces ( points, out );

	if ( built && !hull_is_closed ( out ) ) {

		hull_result exact;

		if ( build_exact_hull ( points, count, exact ) )
			out = exact;

	}

	return built;

}

bool assets::hull_is_closed ( const hull_result& hull ) {

	base::list < int32_t > from;
	base::list < int32_t > to;

	for ( const hull_face& face : hull.faces ) {

		int32_t n = face.corners.count ( );

		if ( n < 3 )
			return false;

		for ( int32_t i = 0; i < n; i++ ) {

			from.push ( face.corners [ static_cast < size_t > ( i ) ] );
			to.push ( face.corners [ static_cast < size_t > ( ( i + 1 ) % n ) ] );

		}

	}

	for ( int32_t p = 0; p < from.count ( ); p++ ) {

		int32_t twins = 0;
		int32_t same = 0;

		for ( int32_t q = 0; q < from.count ( ); q++ ) {

			twins += from [ static_cast < size_t > ( q ) ] == to [ static_cast < size_t > ( p ) ] && to [ static_cast < size_t > ( q ) ] == from [ static_cast < size_t > ( p ) ] ? 1 : 0;
			same += from [ static_cast < size_t > ( q ) ] == from [ static_cast < size_t > ( p ) ] && to [ static_cast < size_t > ( q ) ] == to [ static_cast < size_t > ( p ) ] ? 1 : 0;

		}

		if ( twins != 1 || same != 1 )
			return false;

	}

	return true;

}

bool assets::build_exact_hull ( const float* points, int32_t count, hull_result& out ) {

	out = hull_result ( );

	base::list < int64_t > grid;
	base::list < int32_t > source;

	for ( int32_t i = 0; i < count; i++ ) {

		int64_t q [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			double value = static_cast < double > ( points [ i * 3 + k ] ) * exact_hull_grid;

			q [ k ] = static_cast < int64_t > ( value < 0.0 ? value - 0.5 : value + 0.5 );

		}

		bool known = false;

		for ( int32_t j = 0; j < source.count ( ) && !known; j++ )
			known = grid [ static_cast < size_t > ( j * 3 ) ] == q [ 0 ] && grid [ static_cast < size_t > ( j * 3 + 1 ) ] == q [ 1 ] && grid [ static_cast < size_t > ( j * 3 + 2 ) ] == q [ 2 ];

		if ( known )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			grid.push ( q [ k ] );

		source.push ( i );

	}

	int32_t n = source.count ( );

	if ( n < 4 )
		return false;

	auto at = [ & ] ( int32_t i, int32_t k ) {

		return static_cast < __int128 > ( grid [ static_cast < size_t > ( i * 3 + k ) ] );

	};

	auto orient = [ & ] ( int32_t a, int32_t b, int32_t c, int32_t d ) {

		__int128 u [ 3 ];
		__int128 w [ 3 ];
		__int128 x [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			u [ k ] = at ( b, k ) - at ( a, k );
			w [ k ] = at ( c, k ) - at ( a, k );
			x [ k ] = at ( d, k ) - at ( a, k );

		}

		__int128 det = u [ 0 ] * ( w [ 1 ] * x [ 2 ] - w [ 2 ] * x [ 1 ] ) - u [ 1 ] * ( w [ 0 ] * x [ 2 ] - w [ 2 ] * x [ 0 ] ) + u [ 2 ] * ( w [ 0 ] * x [ 1 ] - w [ 1 ] * x [ 0 ] );

		return det > 0 ? 1 : ( det < 0 ? -1 : 0 );

	};

	int32_t c = -1;
	int32_t d = -1;

	for ( int32_t i = 2; i < n && c < 0; i++ ) {

		__int128 u [ 3 ];
		__int128 w [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			u [ k ] = at ( 1, k ) - at ( 0, k );
			w [ k ] = at ( i, k ) - at ( 0, k );

		}

		if ( u [ 1 ] * w [ 2 ] - u [ 2 ] * w [ 1 ] != 0 || u [ 2 ] * w [ 0 ] - u [ 0 ] * w [ 2 ] != 0 || u [ 0 ] * w [ 1 ] - u [ 1 ] * w [ 0 ] != 0 )
			c = i;

	}

	for ( int32_t i = 2; c >= 0 && i < n && d < 0; i++ )
		if ( i != c && orient ( 0, 1, c, i ) != 0 )
			d = i;

	if ( d < 0 )
		return false;

	base::list < int32_t > tri;
	base::list < uint8_t > alive;
	int32_t simplex [ 4 ] = { 0, 1, c, d };
	int32_t sides [ 4 ] [ 4 ] = { { 0, 1, 2, 3 }, { 0, 1, 3, 2 }, { 0, 2, 3, 1 }, { 1, 2, 3, 0 } };

	for ( const int32_t* side : sides ) {

		int32_t a = simplex [ side [ 0 ] ];
		int32_t b = simplex [ side [ 1 ] ];
		int32_t e = simplex [ side [ 2 ] ];

		if ( orient ( a, b, e, simplex [ side [ 3 ] ] ) > 0 ) {

			int32_t swap = b;

			b = e;
			e = swap;

		}

		tri.push ( a );
		tri.push ( b );
		tri.push ( e );
		alive.push ( 1 );

	}

	base::list < int32_t > visible;
	base::list < int32_t > horizon;

	for ( int32_t p = 2; p < n; p++ ) {

		if ( p == c || p == d )
			continue;

		visible.clear ( );

		for ( int32_t f = 0; f < alive.count ( ); f++ )
			if ( alive [ static_cast < size_t > ( f ) ] && orient ( tri [ static_cast < size_t > ( f * 3 ) ], tri [ static_cast < size_t > ( f * 3 + 1 ) ], tri [ static_cast < size_t > ( f * 3 + 2 ) ], p ) > 0 )
				visible.push ( f );

		if ( visible.empty ( ) )
			continue;

		horizon.clear ( );

		for ( int32_t f : visible ) {

			for ( int32_t e = 0; e < 3; e++ ) {

				int32_t u = tri [ static_cast < size_t > ( f * 3 + e ) ];
				int32_t v = tri [ static_cast < size_t > ( f * 3 + ( e + 1 ) % 3 ) ];
				bool inner = false;

				for ( int32_t g : visible )
					for ( int32_t k = 0; k < 3 && !inner; k++ )
						inner = tri [ static_cast < size_t > ( g * 3 + k ) ] == v && tri [ static_cast < size_t > ( g * 3 + ( k + 1 ) % 3 ) ] == u;

				if ( !inner ) {

					horizon.push ( u );
					horizon.push ( v );

				}

			}

		}

		for ( int32_t f : visible )
			alive [ static_cast < size_t > ( f ) ] = 0;

		for ( int32_t h = 0; h + 1 < horizon.count ( ); h += 2 ) {

			tri.push ( horizon [ static_cast < size_t > ( h ) ] );
			tri.push ( horizon [ static_cast < size_t > ( h + 1 ) ] );
			tri.push ( p );
			alive.push ( 1 );

		}

	}

	base::list < int32_t > faces;

	for ( int32_t f = 0; f < alive.count ( ); f++ )
		if ( alive [ static_cast < size_t > ( f ) ] )
			faces.push ( f );

	base::list < int32_t > group;

	for ( int32_t i = 0; i < faces.count ( ); i++ )
		group.push ( i );

	auto root = [ & ] ( int32_t i ) {

		while ( group [ static_cast < size_t > ( i ) ] != i )
			i = group [ static_cast < size_t > ( i ) ];

		return i;

	};

	auto corner = [ & ] ( int32_t i, int32_t k ) {

		return tri [ static_cast < size_t > ( faces [ static_cast < size_t > ( i ) ] * 3 + k ) ];

	};

	for ( int32_t i = 0; i < faces.count ( ); i++ )
		for ( int32_t j = i + 1; j < faces.count ( ); j++ ) {

			bool adjacent = false;

			for ( int32_t e = 0; e < 3 && !adjacent; e++ )
				for ( int32_t k = 0; k < 3 && !adjacent; k++ )
					adjacent = corner ( i, e ) == corner ( j, ( k + 1 ) % 3 ) && corner ( i, ( e + 1 ) % 3 ) == corner ( j, k );

			if ( !adjacent )
				continue;

			bool flat = true;

			for ( int32_t k = 0; k < 3 && flat; k++ )
				flat = orient ( corner ( i, 0 ), corner ( i, 1 ), corner ( i, 2 ), corner ( j, k ) ) == 0;

			if ( flat && root ( i ) != root ( j ) )
				group [ static_cast < size_t > ( root ( i ) ) ] = root ( j );

		}

	for ( int32_t top = 0; top < faces.count ( ); top++ ) {

		if ( root ( top ) != top )
			continue;

		base::list < int32_t > edges;
		base::list < int32_t > members;

		for ( int32_t i = 0; i < faces.count ( ); i++ )
			if ( root ( i ) == top )
				members.push ( i );

		for ( int32_t i : members )
			for ( int32_t e = 0; e < 3; e++ ) {

				int32_t u = corner ( i, e );
				int32_t v = corner ( i, ( e + 1 ) % 3 );
				bool inner = false;

				for ( int32_t j : members )
					for ( int32_t k = 0; k < 3 && !inner; k++ )
						inner = corner ( j, k ) == v && corner ( j, ( k + 1 ) % 3 ) == u;

				if ( !inner ) {

					edges.push ( u );
					edges.push ( v );

				}

			}

		base::list < int32_t > loop;
		int32_t start = edges.empty ( ) ? -1 : edges [ 0 ];
		int32_t now = start;

		for ( int32_t step = 0; now >= 0 && step < edges.count ( ) / 2; step++ ) {

			loop.push ( now );

			int32_t next = -1;

			for ( int32_t e = 0; e + 1 < edges.count ( ) && next < 0; e += 2 )
				if ( edges [ static_cast < size_t > ( e ) ] == now )
					next = edges [ static_cast < size_t > ( e + 1 ) ];

			if ( next == start )
				break;

			now = next;

		}

		base::list < base::list < int32_t > > rings;

		if ( loop.count ( ) * 2 == edges.count ( ) && loop.count ( ) >= 3 )
			rings.push ( loop );
		else
			for ( int32_t i : members ) {

				base::list < int32_t >& single = rings.emplace ( );

				for ( int32_t k = 0; k < 3; k++ )
					single.push ( corner ( i, k ) );

			}

		for ( const base::list < int32_t >& ring : rings ) {

			hull_face& face = out.faces.emplace ( );
			double newell [ 3 ] = { };
			int32_t m = ring.count ( );

			for ( int32_t i = 0; i < m; i++ ) {

				const float* a = points + source [ static_cast < size_t > ( ring [ static_cast < size_t > ( i ) ] ) ] * 3;
				const float* b = points + source [ static_cast < size_t > ( ring [ static_cast < size_t > ( ( i + 1 ) % m ) ] ) ] * 3;

				newell [ 0 ] += ( static_cast < double > ( a [ 1 ] ) - b [ 1 ] ) * ( static_cast < double > ( a [ 2 ] ) + b [ 2 ] );
				newell [ 1 ] += ( static_cast < double > ( a [ 2 ] ) - b [ 2 ] ) * ( static_cast < double > ( a [ 0 ] ) + b [ 0 ] );
				newell [ 2 ] += ( static_cast < double > ( a [ 0 ] ) - b [ 0 ] ) * ( static_cast < double > ( a [ 1 ] ) + b [ 1 ] );
				face.corners.push ( source [ static_cast < size_t > ( ring [ static_cast < size_t > ( i ) ] ) ] );

			}

			double length = math::sqrt ( static_cast < float > ( newell [ 0 ] * newell [ 0 ] + newell [ 1 ] * newell [ 1 ] + newell [ 2 ] * newell [ 2 ] ) );
			double offset = 0.0;

			for ( int32_t k = 0; k < 3; k++ )
				face.normal [ k ] = length > 0.0 ? newell [ k ] / length : 0.0;

			for ( int32_t i : face.corners )
				offset += face.normal [ 0 ] * points [ i * 3 ] + face.normal [ 1 ] * points [ i * 3 + 1 ] + face.normal [ 2 ] * points [ i * 3 + 2 ];

			face.offset = offset / static_cast < double > ( m );

		}

	}

	for ( const hull_face& face : out.faces )
		for ( int32_t used : face.corners ) {

			bool known = false;

			for ( int32_t seen : out.used )
				known = known || seen == used;

			if ( !known )
				out.used.push ( used );

		}

	for ( int32_t i = 1; i < out.used.count ( ); i++ )
		for ( int32_t j = i; j > 0 && out.used [ static_cast < size_t > ( j - 1 ) ] > out.used [ static_cast < size_t > ( j ) ]; j-- ) {

			int32_t swap = out.used [ static_cast < size_t > ( j ) ];

			out.used [ static_cast < size_t > ( j ) ] = out.used [ static_cast < size_t > ( j - 1 ) ];
			out.used [ static_cast < size_t > ( j - 1 ) ] = swap;

		}

	return out.faces.count ( ) >= 4;

}

int32_t assets::merge_flush_faces ( const float* points, hull_result& hull ) {

	int32_t count = hull.faces.count ( );
	int32_t merged = 0;
	double scale = 0.0;

	auto magnitude = [ ] ( double value ) {

		return value < 0.0 ? -value : value;

	};

	for ( int32_t v : hull.used )
		for ( int32_t k = 0; k < 3; k++ )
			scale = base::max ( scale, magnitude ( static_cast < double > ( points [ v * 3 + k ] ) ) );

	double plane_gap = base::max ( scale, 1.0 ) * 1e-5;

	auto flush = [ & ] ( const hull_face& plane, const hull_face& other ) {

		int32_t shared = 0;

		for ( int32_t c : other.corners ) {

			const float* p = points + c * 3;
			double distance = plane.normal [ 0 ] * p [ 0 ] + plane.normal [ 1 ] * p [ 1 ] + plane.normal [ 2 ] * p [ 2 ] - plane.offset;

			if ( magnitude ( distance ) > plane_gap )
				return false;

			for ( int32_t d : plane.corners )
				shared += d == c ? 1 : 0;

		}

		return shared >= 2;

	};
	base::list < int32_t > group;

	for ( int32_t f = 0; f < count; f++ )
		group.push ( f );

	for ( int32_t i = 0; i < count; i++ )
		for ( int32_t j = i + 1; j < count; j++ ) {

			const hull_face& a = hull.faces [ static_cast < size_t > ( i ) ];
			const hull_face& b = hull.faces [ static_cast < size_t > ( j ) ];
			double dot = a.normal [ 0 ] * b.normal [ 0 ] + a.normal [ 1 ] * b.normal [ 1 ] + a.normal [ 2 ] * b.normal [ 2 ];

			if ( dot < 0.99 || !flush ( a, b ) || !flush ( b, a ) )
				continue;

			int32_t from = group [ static_cast < size_t > ( j ) ];
			int32_t into = group [ static_cast < size_t > ( i ) ];

			for ( int32_t& g : group )
				if ( g == from )
					g = into;

		}

	base::list < hull_face > faces;

	for ( int32_t root = 0; root < count; root++ ) {

		base::list < int32_t > members;

		for ( int32_t f = 0; f < count; f++ )
			if ( group [ static_cast < size_t > ( f ) ] == root )
				members.push ( f );

		if ( members.empty ( ) )
			continue;

		const hull_face& first = hull.faces [ static_cast < size_t > ( members [ 0 ] ) ];

		if ( members.count ( ) == 1 ) {

			faces.push ( first );

			continue;

		}

		merged += members.count ( ) - 1;

		base::list < int32_t > corners;

		for ( int32_t f : members )
			for ( int32_t c : hull.faces [ static_cast < size_t > ( f ) ].corners ) {

				bool known = false;

				for ( int32_t k : corners )
					known = known || k == c;

				if ( !known )
					corners.push ( c );

			}

		const double* n = first.normal;
		double e [ 3 ] = { 1.0, 0.0, 0.0 };

		if ( magnitude ( n [ 0 ] ) > 0.8 ) {

			e [ 0 ] = 0.0;
			e [ 1 ] = 1.0;

		}

		double along = e [ 0 ] * n [ 0 ] + e [ 1 ] * n [ 1 ] + e [ 2 ] * n [ 2 ];

		for ( int32_t k = 0; k < 3; k++ )
			e [ k ] -= n [ k ] * along;

		double length = math::sqrt ( e [ 0 ] * e [ 0 ] + e [ 1 ] * e [ 1 ] + e [ 2 ] * e [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			e [ k ] /= length;

		double g [ 3 ] = { n [ 1 ] * e [ 2 ] - n [ 2 ] * e [ 1 ], n [ 2 ] * e [ 0 ] - n [ 0 ] * e [ 2 ], n [ 0 ] * e [ 1 ] - n [ 1 ] * e [ 0 ] };
		base::list < double > xs;
		base::list < double > ys;

		for ( int32_t c : corners ) {

			const float* p = points + c * 3;

			xs.push ( p [ 0 ] * e [ 0 ] + p [ 1 ] * e [ 1 ] + p [ 2 ] * e [ 2 ] );
			ys.push ( p [ 0 ] * g [ 0 ] + p [ 1 ] * g [ 1 ] + p [ 2 ] * g [ 2 ] );

		}

		base::list < int32_t > order;

		for ( int32_t k = 0; k < corners.count ( ); k++ )
			order.push ( k );

		for ( int32_t a = 1; a < order.count ( ); a++ )
			for ( int32_t b = a; b > 0; b-- ) {

				int32_t l = order [ static_cast < size_t > ( b - 1 ) ];
				int32_t r = order [ static_cast < size_t > ( b ) ];

				if ( xs [ static_cast < size_t > ( l ) ] < xs [ static_cast < size_t > ( r ) ] || ( xs [ static_cast < size_t > ( l ) ] == xs [ static_cast < size_t > ( r ) ] && ys [ static_cast < size_t > ( l ) ] <= ys [ static_cast < size_t > ( r ) ] ) )
					break;

				order [ static_cast < size_t > ( b - 1 ) ] = r;
				order [ static_cast < size_t > ( b ) ] = l;

			}

		auto turn = [ & ] ( int32_t o, int32_t a, int32_t b ) {

			return ( xs [ static_cast < size_t > ( a ) ] - xs [ static_cast < size_t > ( o ) ] ) * ( ys [ static_cast < size_t > ( b ) ] - ys [ static_cast < size_t > ( o ) ] ) - ( ys [ static_cast < size_t > ( a ) ] - ys [ static_cast < size_t > ( o ) ] ) * ( xs [ static_cast < size_t > ( b ) ] - xs [ static_cast < size_t > ( o ) ] );

		};

		base::list < int32_t > ring;

		for ( int32_t pass = 0; pass < 2; pass++ ) {

			int32_t start = ring.count ( );

			for ( int32_t step = 0; step < order.count ( ); step++ ) {

				int32_t k = order [ static_cast < size_t > ( pass ? order.count ( ) - 1 - step : step ) ];

				while ( ring.count ( ) >= start + 2 && turn ( ring [ static_cast < size_t > ( ring.count ( ) - 2 ) ], ring [ static_cast < size_t > ( ring.count ( ) - 1 ) ], k ) <= 0.0 )
					ring.resize ( ring.count ( ) - 1 );

				ring.push ( k );

			}

			ring.resize ( ring.count ( ) - 1 );

		}

		if ( ring.count ( ) < 3 ) {

			faces.push ( first );

			continue;

		}

		hull_face made;

		for ( int32_t k : ring )
			made.corners.push ( corners [ static_cast < size_t > ( k ) ] );

		for ( int32_t k = 0; k < 3; k++ )
			made.normal [ k ] = n [ k ];

		made.offset = first.offset;
		faces.push ( made );

	}

	hull.faces = faces;

	return merged;

}

double assets::hull_depth ( const float* points, int32_t point, const hull_result& hull ) {

	double nearest = -1e30;

	for ( const hull_face& face : hull.faces )
		nearest = base::max ( nearest, plane_distance ( points, point, face.normal, face.offset ) );

	return -nearest;

}

void assets::measure_hull ( const float* points, const hull_result& hull, hull_metrics& out ) {

	out = hull_metrics ( );

	if ( hull.faces.empty ( ) || hull.faces [ 0 ].corners.empty ( ) )
		return;

	const float* reference = points + hull.faces [ 0 ].corners [ 0 ] * 3;
	double projected [ 3 ] = { };

	for ( const hull_face& face : hull.faces ) {

		const float* p0 = points + face.corners [ 0 ] * 3;

		for ( int32_t i = 1; i + 1 < face.corners.count ( ); i++ ) {

			const float* p1 = points + face.corners [ static_cast < size_t > ( i ) ] * 3;
			const float* p2 = points + face.corners [ static_cast < size_t > ( i + 1 ) ] * 3;
			double a [ 3 ];
			double b [ 3 ];
			double c [ 3 ];

			for ( int32_t k = 0; k < 3; k++ ) {

				a [ k ] = static_cast < double > ( p0 [ k ] ) - reference [ k ];
				b [ k ] = static_cast < double > ( p1 [ k ] ) - reference [ k ];
				c [ k ] = static_cast < double > ( p2 [ k ] ) - reference [ k ];

			}

			double six = a [ 0 ] * ( b [ 1 ] * c [ 2 ] - b [ 2 ] * c [ 1 ] ) - a [ 1 ] * ( b [ 0 ] * c [ 2 ] - b [ 2 ] * c [ 0 ] ) + a [ 2 ] * ( b [ 0 ] * c [ 1 ] - b [ 1 ] * c [ 0 ] );

			out.volume += six / 6.0;

			for ( int32_t k = 0; k < 3; k++ )
				out.centroid [ k ] += six / 6.0 * ( a [ k ] + b [ k ] + c [ k ] ) / 4.0;

			double u [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
			double v [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
			double cross [ 3 ] = { u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ], u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ], u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ] };
			double twice = static_cast < double > ( math::sqrt ( static_cast < float > ( cross [ 0 ] * cross [ 0 ] + cross [ 1 ] * cross [ 1 ] + cross [ 2 ] * cross [ 2 ] ) ) );

			out.area += twice * 0.5;

			for ( int32_t k = 0; k < 3; k++ )
				projected [ k ] += math::abs ( static_cast < float > ( cross [ k ] ) ) * 0.25;

		}

	}

	for ( int32_t k = 0; k < 3; k++ ) {

		out.centroid [ k ] = 0.0;

		for ( int32_t index : hull.used )
			out.centroid [ k ] += points [ index * 3 + k ];

		out.centroid [ k ] /= static_cast < double > ( base::max ( 1, hull.used.count ( ) ) );

	}

	for ( int32_t k = 0; k < 3; k++ ) {

		out.low [ k ] = 1e30;
		out.high [ k ] = -1e30;

	}

	for ( int32_t index : hull.used ) {

		double distance = 0.0;

		for ( int32_t k = 0; k < 3; k++ ) {

			out.low [ k ] = base::min ( out.low [ k ], static_cast < double > ( points [ index * 3 + k ] ) );
			out.high [ k ] = base::max ( out.high [ k ], static_cast < double > ( points [ index * 3 + k ] ) );
			distance += ( points [ index * 3 + k ] - out.centroid [ k ] ) * ( points [ index * 3 + k ] - out.centroid [ k ] );

		}

		out.max_radius = base::max ( out.max_radius, static_cast < double > ( math::sqrt ( static_cast < float > ( distance ) ) ) );

	}

	out.min_radius = 1e30;

	for ( const hull_face& face : hull.faces )
		out.min_radius = base::min ( out.min_radius, face.offset - ( face.normal [ 0 ] * out.centroid [ 0 ] + face.normal [ 1 ] * out.centroid [ 1 ] + face.normal [ 2 ] * out.centroid [ 2 ] ) );

	for ( int32_t k = 0; k < 3; k++ ) {

		double side = ( out.high [ ( k + 1 ) % 3 ] - out.low [ ( k + 1 ) % 3 ] ) * ( out.high [ ( k + 2 ) % 3 ] - out.low [ ( k + 2 ) % 3 ] );

		out.ortho [ k ] = side > 0.0 ? projected [ k ] / side : 0.0;

	}

}