#include "assets/uv_unwrap/uv_unwrap.h"
#include "base/math/math.h"

int32_t assets::face_axis ( const float* a, const float* b, const float* c ) {

	float u [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
	float v [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
	float n [ 3 ] = { u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ], u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ], u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ] };
	int32_t axis = 0;

	for ( int32_t k = 1; k < 3; k++ )
		if ( math::abs ( n [ k ] ) > math::abs ( n [ axis ] ) )
			axis = k;

	return axis * 2 + ( n [ axis ] < 0.0f ? 1 : 0 );

}

int32_t assets::find_root ( base::list < int32_t >& parents, int32_t at ) {

	while ( parents [ static_cast < size_t > ( at ) ] != at ) {

		parents [ static_cast < size_t > ( at ) ] = parents [ static_cast < size_t > ( parents [ static_cast < size_t > ( at ) ] ) ];
		at = parents [ static_cast < size_t > ( at ) ];

	}

	return at;

}

void assets::shelf_pack ( base::list < uv_chart_box >& boxes, float margin, float& extent ) {

	float total = 0.0f;
	float widest = 0.0f;

	for ( const uv_chart_box& box : boxes ) {

		total += ( box.width + margin ) * ( box.height + margin );
		widest = box.width + margin > widest ? box.width + margin : widest;

	}

	float row_width = math::sqrt ( total ) * 1.05f;

	row_width = row_width < widest ? widest : row_width;

	for ( int32_t i = 1; i < boxes.count ( ); i++ ) {

		uv_chart_box held = boxes [ static_cast < size_t > ( i ) ];
		int32_t j = i;

		for ( ; j > 0 && boxes [ static_cast < size_t > ( j - 1 ) ].height < held.height; j-- )
			boxes [ static_cast < size_t > ( j ) ] = boxes [ static_cast < size_t > ( j - 1 ) ];

		boxes [ static_cast < size_t > ( j ) ] = held;

	}

	float x = margin;
	float y = margin;
	float shelf = 0.0f;
	float right = 0.0f;

	for ( uv_chart_box& box : boxes ) {

		if ( x + box.width + margin > row_width + margin && x > margin ) {

			x = margin;
			y += shelf + margin;
			shelf = 0.0f;

		}

		box.x = x;
		box.y = y;
		x += box.width + margin;
		shelf = box.height > shelf ? box.height : shelf;
		right = x > right ? x : right;

	}

	float bottom = y + shelf + margin;

	extent = right > bottom ? right : bottom;

}

bool assets::unwrap_box ( const float* positions, int32_t vertex_count, const base::list < uint32_t >& triangles, float margin, uv_unwrap_result& out ) {

	out = uv_unwrap_result ( );

	int32_t faces = triangles.count ( ) / 3;

	if ( faces <= 0 || vertex_count <= 0 )
		return false;

	for ( uint32_t index : triangles )
		if ( index >= static_cast < uint32_t > ( vertex_count ) )
			return false;

	base::list < int32_t > axis;
	base::list < int32_t > parents;
	base::list < int32_t > vertex_face;

	axis.resize ( faces );
	parents.resize ( faces );
	vertex_face.resize ( vertex_count * 6 );

	for ( int32_t k = 0; k < vertex_count * 6; k++ )
		vertex_face [ static_cast < size_t > ( k ) ] = -1;

	for ( int32_t f = 0; f < faces; f++ ) {

		const float* a = positions + triangles [ static_cast < size_t > ( f * 3 ) ] * 3;
		const float* b = positions + triangles [ static_cast < size_t > ( f * 3 + 1 ) ] * 3;
		const float* c = positions + triangles [ static_cast < size_t > ( f * 3 + 2 ) ] * 3;

		axis [ static_cast < size_t > ( f ) ] = face_axis ( a, b, c );
		parents [ static_cast < size_t > ( f ) ] = f;

	}

	for ( int32_t f = 0; f < faces; f++ )
		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t slot = static_cast < int32_t > ( triangles [ static_cast < size_t > ( f * 3 + k ) ] ) * 6 + axis [ static_cast < size_t > ( f ) ];
			int32_t other = vertex_face [ static_cast < size_t > ( slot ) ];

			if ( other < 0 )
				vertex_face [ static_cast < size_t > ( slot ) ] = f;
			else {

				int32_t ra = find_root ( parents, f );
				int32_t rb = find_root ( parents, other );

				if ( ra != rb )
					parents [ static_cast < size_t > ( ra ) ] = rb;

			}

		}

	base::list < int32_t > chart_of;
	base::list < int32_t > root_chart;

	chart_of.resize ( faces );
	root_chart.resize ( faces );

	for ( int32_t f = 0; f < faces; f++ )
		root_chart [ static_cast < size_t > ( f ) ] = -1;

	for ( int32_t f = 0; f < faces; f++ ) {

		int32_t root = find_root ( parents, f );

		if ( root_chart [ static_cast < size_t > ( root ) ] < 0 )
			root_chart [ static_cast < size_t > ( root ) ] = out.charts++;

		chart_of [ static_cast < size_t > ( f ) ] = root_chart [ static_cast < size_t > ( root ) ];

	}

	base::list < int32_t > owner;
	base::list < int32_t > copy_key_chart;
	base::list < int32_t > copy_index;

	owner.resize ( vertex_count );

	for ( int32_t v = 0; v < vertex_count; v++ )
		owner [ static_cast < size_t > ( v ) ] = -1;

	base::list < int32_t > vertex_chart_head;

	vertex_chart_head.resize ( vertex_count );

	for ( int32_t v = 0; v < vertex_count; v++ )
		vertex_chart_head [ static_cast < size_t > ( v ) ] = -1;

	base::list < int32_t > next_copy;

	out.triangles.resize ( faces * 3 );

	for ( int32_t f = 0; f < faces; f++ ) {

		int32_t chart = chart_of [ static_cast < size_t > ( f ) ];

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t v = static_cast < int32_t > ( triangles [ static_cast < size_t > ( f * 3 + k ) ] );
			int32_t index = -1;

			if ( owner [ static_cast < size_t > ( v ) ] < 0 || owner [ static_cast < size_t > ( v ) ] == chart ) {

				owner [ static_cast < size_t > ( v ) ] = chart;
				index = v;

			} else {

				for ( int32_t at = vertex_chart_head [ static_cast < size_t > ( v ) ]; at >= 0 && index < 0; at = next_copy [ static_cast < size_t > ( at ) ] )
					if ( copy_key_chart [ static_cast < size_t > ( at ) ] == chart )
						index = copy_index [ static_cast < size_t > ( at ) ];

				if ( index < 0 ) {

					index = vertex_count + out.sources.count ( );
					copy_key_chart.push ( chart );
					copy_index.push ( index );
					next_copy.push ( vertex_chart_head [ static_cast < size_t > ( v ) ] );
					vertex_chart_head [ static_cast < size_t > ( v ) ] = copy_index.count ( ) - 1;
					out.sources.push ( v );

					for ( int32_t d = 0; d < 3; d++ )
						out.positions.push ( positions [ v * 3 + d ] );

				}

			}

			out.triangles [ static_cast < size_t > ( f * 3 + k ) ] = static_cast < uint32_t > ( index );

		}

	}

	out.seam_vertices = out.sources.count ( );

	int32_t total = vertex_count + out.sources.count ( );
	base::list < int32_t > vertex_chart;
	base::list < float > flat;

	vertex_chart.resize ( total );
	flat.resize ( total * 2 );

	for ( int32_t v = 0; v < total; v++ )
		vertex_chart [ static_cast < size_t > ( v ) ] = -1;

	for ( int32_t f = 0; f < faces; f++ )
		for ( int32_t k = 0; k < 3; k++ )
			vertex_chart [ static_cast < size_t > ( out.triangles [ static_cast < size_t > ( f * 3 + k ) ] ) ] = chart_of [ static_cast < size_t > ( f ) ];

	base::list < int32_t > chart_axis;

	chart_axis.resize ( out.charts );

	for ( int32_t f = 0; f < faces; f++ )
		chart_axis [ static_cast < size_t > ( chart_of [ static_cast < size_t > ( f ) ] ) ] = axis [ static_cast < size_t > ( f ) ];

	base::list < float > low;
	base::list < float > high;

	low.resize ( out.charts * 2 );
	high.resize ( out.charts * 2 );

	for ( int32_t c = 0; c < out.charts * 2; c++ ) {

		low [ static_cast < size_t > ( c ) ] = 1e30f;
		high [ static_cast < size_t > ( c ) ] = -1e30f;

	}

	for ( int32_t v = 0; v < total; v++ ) {

		int32_t chart = vertex_chart [ static_cast < size_t > ( v ) ];

		if ( chart < 0 )
			continue;

		const float* p = v < vertex_count ? positions + v * 3 : out.positions.data ( ) + ( v - vertex_count ) * 3;
		int32_t side = chart_axis [ static_cast < size_t > ( chart ) ];
		int32_t along = side / 2;
		bool flip = ( side & 1 ) != 0;
		int32_t first = along == 0 ? 1 : 0;
		int32_t second = along == 2 ? 1 : 2;
		float u = flip ? -p [ first ] : p [ first ];
		float w = p [ second ];

		flat [ static_cast < size_t > ( v * 2 ) ] = u;
		flat [ static_cast < size_t > ( v * 2 + 1 ) ] = w;
		low [ static_cast < size_t > ( chart * 2 ) ] = u < low [ static_cast < size_t > ( chart * 2 ) ] ? u : low [ static_cast < size_t > ( chart * 2 ) ];
		low [ static_cast < size_t > ( chart * 2 + 1 ) ] = w < low [ static_cast < size_t > ( chart * 2 + 1 ) ] ? w : low [ static_cast < size_t > ( chart * 2 + 1 ) ];
		high [ static_cast < size_t > ( chart * 2 ) ] = u > high [ static_cast < size_t > ( chart * 2 ) ] ? u : high [ static_cast < size_t > ( chart * 2 ) ];
		high [ static_cast < size_t > ( chart * 2 + 1 ) ] = w > high [ static_cast < size_t > ( chart * 2 + 1 ) ] ? w : high [ static_cast < size_t > ( chart * 2 + 1 ) ];

	}

	base::list < uv_chart_box > boxes;
	float largest = 0.0f;

	for ( int32_t c = 0; c < out.charts; c++ ) {

		uv_chart_box& box = boxes.emplace ( );

		box.chart = c;
		box.width = high [ static_cast < size_t > ( c * 2 ) ] - low [ static_cast < size_t > ( c * 2 ) ];
		box.height = high [ static_cast < size_t > ( c * 2 + 1 ) ] - low [ static_cast < size_t > ( c * 2 + 1 ) ];
		largest = box.width > largest ? box.width : largest;
		largest = box.height > largest ? box.height : largest;

	}

	float gap = largest * margin;
	float extent = 1.0f;
	base::list < float > place_x;
	base::list < float > place_y;

	shelf_pack ( boxes, gap, extent );
	place_x.resize ( out.charts );
	place_y.resize ( out.charts );

	for ( const uv_chart_box& box : boxes ) {

		place_x [ static_cast < size_t > ( box.chart ) ] = box.x;
		place_y [ static_cast < size_t > ( box.chart ) ] = box.y;
		out.used_area += box.width * box.height;

	}

	extent = extent > 1e-12f ? extent : 1.0f;
	out.used_area /= extent * extent;
	out.uvs.resize ( total * 2 );

	for ( int32_t v = 0; v < total; v++ ) {

		int32_t chart = vertex_chart [ static_cast < size_t > ( v ) ];

		if ( chart < 0 ) {

			out.uvs [ static_cast < size_t > ( v * 2 ) ] = -1.0f;
			out.uvs [ static_cast < size_t > ( v * 2 + 1 ) ] = -1.0f;

			continue;

		}

		out.uvs [ static_cast < size_t > ( v * 2 ) ] = ( flat [ static_cast < size_t > ( v * 2 ) ] - low [ static_cast < size_t > ( chart * 2 ) ] + place_x [ static_cast < size_t > ( chart ) ] ) / extent;
		out.uvs [ static_cast < size_t > ( v * 2 + 1 ) ] = 1.0f - ( flat [ static_cast < size_t > ( v * 2 + 1 ) ] - low [ static_cast < size_t > ( chart * 2 + 1 ) ] + place_y [ static_cast < size_t > ( chart ) ] ) / extent;

	}

	return true;

}

int32_t assets::count_uv_seams ( const float* positions, const float* uvs, int32_t vertex_count ) {

	int32_t seams = 0;

	for ( int32_t a = 0; a < vertex_count; a++ ) {

		for ( int32_t b = a + 1; b < vertex_count && b < a + 64; b++ ) {

			const float* pa = positions + a * 3;
			const float* pb = positions + b * 3;

			if ( pa [ 0 ] == pb [ 0 ] && pa [ 1 ] == pb [ 1 ] && pa [ 2 ] == pb [ 2 ] && ( uvs [ a * 2 ] != uvs [ b * 2 ] || uvs [ a * 2 + 1 ] != uvs [ b * 2 + 1 ] ) ) {

				seams++;

				break;

			}

		}

	}

	return seams;

}