#include "assets/sculpt/sculpt.h"
#include "base/sort/sort.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

const wchar_t* const assets::sculpt_brush_names [ sculpt_brush_count ] = { L"draw", L"clay", L"inflate", L"smooth", L"flatten", L"pinch", L"crease", L"grab", L"scrape", L"layer", L"blob" };

bool assets::parse_sculpt_brush ( const wchar_t* name, sculpt_brush& out ) {

	for ( int32_t k = 0; name && k < sculpt_brush_count; k++ )
		if ( base::same_text ( name, sculpt_brush_names [ k ] ) ) {

			out = static_cast < sculpt_brush > ( k );

			return true;

		}

	return false;

}

bool assets::build_sculpt_surface ( const topology_mesh& mesh, sculpt_surface& out ) {

	out = sculpt_surface ( );

	int32_t count = mesh.vertex_count;

	if ( count <= 0 || mesh.triangles.count ( ) < 3 )
		return false;

	base::list < uint8_t > used;
	base::list < int32_t > order;

	used.fill ( static_cast < size_t > ( count ), 0 );

	for ( uint32_t corner : mesh.triangles ) {

		if ( corner >= static_cast < uint32_t > ( count ) )
			return false;

		if ( !used [ corner ] )
			order.push ( static_cast < int32_t > ( corner ) );

		used [ corner ] = 1;

	}

	const float* p = mesh.positions.data ( );

	base::sort ( order.data ( ), order.count ( ), [ & ] ( int32_t a, int32_t b ) {

		for ( int32_t k = 0; k < 3; k++ )
			if ( p [ a * 3 + k ] != p [ b * 3 + k ] )
				return p [ a * 3 + k ] < p [ b * 3 + k ];

		return a < b;

	} );

	out.weld.fill ( static_cast < size_t > ( count ), -1 );

	for ( int32_t i = 0; i < order.count ( ); i++ ) {

		int32_t v = order [ static_cast < size_t > ( i ) ];
		int32_t u = i > 0 ? order [ static_cast < size_t > ( i - 1 ) ] : -1;
		bool same = u >= 0 && p [ v * 3 ] == p [ u * 3 ] && p [ v * 3 + 1 ] == p [ u * 3 + 1 ] && p [ v * 3 + 2 ] == p [ u * 3 + 2 ];

		if ( !same ) {

			for ( int32_t k = 0; k < 3; k++ )
				out.positions.push ( p [ v * 3 + k ] );

			out.first_vertex.push ( i );
			out.welds++;

		}

		out.weld [ static_cast < size_t > ( v ) ] = out.welds - 1;
		out.members.push ( v );

	}

	out.first_vertex.push ( order.count ( ) );

	base::list < uint64_t > edges;

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 )
		for ( int32_t k = 0; k < 3; k++ ) {

			uint64_t a = static_cast < uint64_t > ( out.weld [ mesh.triangles [ static_cast < size_t > ( t + k ) ] ] );
			uint64_t b = static_cast < uint64_t > ( out.weld [ mesh.triangles [ static_cast < size_t > ( t + ( k + 1 ) % 3 ) ] ] );

			if ( a == b )
				continue;

			edges.push ( ( a << 32 ) | b );
			edges.push ( ( b << 32 ) | a );

		}

	base::sort ( edges.data ( ), edges.count ( ), [ ] ( uint64_t a, uint64_t b ) {

		return a < b;

	} );

	out.neighbor_start.fill ( static_cast < size_t > ( out.welds ) + 1, 0 );

	uint64_t last = ~0ull;

	for ( uint64_t edge : edges ) {

		if ( edge == last )
			continue;

		last = edge;
		out.neighbors.push ( static_cast < int32_t > ( edge & 0xFFFFFFFFull ) );
		out.neighbor_start [ static_cast < size_t > ( edge >> 32 ) + 1 ]++;

	}

	for ( int32_t w = 0; w < out.welds; w++ )
		out.neighbor_start [ static_cast < size_t > ( w ) + 1 ] += out.neighbor_start [ static_cast < size_t > ( w ) ];

	sculpt_normals ( mesh, out );

	return true;

}

void assets::sculpt_normals ( const topology_mesh& mesh, sculpt_surface& surface ) {

	surface.normals.fill ( static_cast < size_t > ( surface.welds ) * 3, 0.0f );

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		int32_t w [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			w [ k ] = surface.weld [ mesh.triangles [ static_cast < size_t > ( t + k ) ] ];

		const float* a = surface.positions.data ( ) + static_cast < size_t > ( w [ 0 ] ) * 3;
		const float* b = surface.positions.data ( ) + static_cast < size_t > ( w [ 1 ] ) * 3;
		const float* c = surface.positions.data ( ) + static_cast < size_t > ( w [ 2 ] ) * 3;
		float u [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
		float v [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
		float n [ 3 ] = { u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ], u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ], u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ] };

		for ( int32_t k = 0; k < 3; k++ )
			for ( int32_t j = 0; j < 3; j++ )
				surface.normals [ static_cast < size_t > ( w [ k ] ) * 3 + j ] += n [ j ];

	}

	for ( int32_t w = 0; w < surface.welds; w++ ) {

		float* n = surface.normals.data ( ) + static_cast < size_t > ( w ) * 3;
		float length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			n [ k ] = length > 1e-12f ? n [ k ] / length : ( k == 2 ? 1.0f : 0.0f );

	}

}

void assets::sculpt_dab ( sculpt_surface& surface, const base::list < float >& start, const sculpt_settings& settings, const float* center, base::list < uint8_t >& touched ) {

	float radius = base::max ( settings.radius, 1e-4f );
	float sign = settings.subtract ? -1.0f : 1.0f;
	base::list < int32_t > inside;
	base::list < float > falloff;
	float area_normal [ 3 ] = { };
	float area_center [ 3 ] = { };
	float total = 0.0f;
	float facing [ 3 ] = { };
	float nearest = radius * radius;
	bool front = settings.front_only && settings.brush != sculpt_brush::grab && settings.brush != sculpt_brush::smooth;

	for ( int32_t w = 0; front && w < surface.welds; w++ ) {

		const float* p = surface.positions.data ( ) + static_cast < size_t > ( w ) * 3;
		float d2 = ( p [ 0 ] - center [ 0 ] ) * ( p [ 0 ] - center [ 0 ] ) + ( p [ 1 ] - center [ 1 ] ) * ( p [ 1 ] - center [ 1 ] ) + ( p [ 2 ] - center [ 2 ] ) * ( p [ 2 ] - center [ 2 ] );

		if ( d2 < nearest ) {

			nearest = d2;

			for ( int32_t k = 0; k < 3; k++ )
				facing [ k ] = surface.normals [ static_cast < size_t > ( w ) * 3 + k ];

		}

	}

	front = front && ( facing [ 0 ] != 0.0f || facing [ 1 ] != 0.0f || facing [ 2 ] != 0.0f );

	for ( int32_t w = 0; w < surface.welds; w++ ) {

		const float* p = surface.positions.data ( ) + static_cast < size_t > ( w ) * 3;
		float dx = p [ 0 ] - center [ 0 ];
		float dy = p [ 1 ] - center [ 1 ];
		float dz = p [ 2 ] - center [ 2 ];
		float d2 = ( dx * dx + dy * dy + dz * dz ) / ( radius * radius );

		if ( d2 >= 1.0f )
			continue;

		const float* own = surface.normals.data ( ) + static_cast < size_t > ( w ) * 3;

		if ( front && own [ 0 ] * facing [ 0 ] + own [ 1 ] * facing [ 1 ] + own [ 2 ] * facing [ 2 ] <= 0.0f )
			continue;

		float f = ( 1.0f - d2 ) * ( 1.0f - d2 );

		inside.push ( w );
		falloff.push ( f );
		total += f;

		for ( int32_t k = 0; k < 3; k++ ) {

			area_normal [ k ] += surface.normals [ static_cast < size_t > ( w ) * 3 + k ] * f;
			area_center [ k ] += p [ k ] * f;

		}

	}

	if ( inside.empty ( ) || total <= 0.0f )
		return;

	float length = math::sqrt ( area_normal [ 0 ] * area_normal [ 0 ] + area_normal [ 1 ] * area_normal [ 1 ] + area_normal [ 2 ] * area_normal [ 2 ] );

	for ( int32_t k = 0; k < 3; k++ ) {

		area_normal [ k ] = length > 1e-12f ? area_normal [ k ] / length : ( k == 2 ? 1.0f : 0.0f );
		area_center [ k ] /= total;

	}

	float lift = radius * 0.15f * settings.strength;
	base::list < float > moves;

	moves.fill ( static_cast < size_t > ( inside.count ( ) ) * 3, 0.0f );

	for ( int32_t i = 0; i < inside.count ( ); i++ ) {

		int32_t w = inside [ static_cast < size_t > ( i ) ];
		float f = falloff [ static_cast < size_t > ( i ) ];
		const float* p = surface.positions.data ( ) + static_cast < size_t > ( w ) * 3;
		const float* n = surface.normals.data ( ) + static_cast < size_t > ( w ) * 3;
		float* d = moves.data ( ) + static_cast < size_t > ( i ) * 3;
		float height = ( p [ 0 ] - area_center [ 0 ] ) * area_normal [ 0 ] + ( p [ 1 ] - area_center [ 1 ] ) * area_normal [ 1 ] + ( p [ 2 ] - area_center [ 2 ] ) * area_normal [ 2 ];
		float toward [ 3 ] = { center [ 0 ] - p [ 0 ], center [ 1 ] - p [ 1 ], center [ 2 ] - p [ 2 ] };
		float along = toward [ 0 ] * area_normal [ 0 ] + toward [ 1 ] * area_normal [ 1 ] + toward [ 2 ] * area_normal [ 2 ];

		for ( int32_t k = 0; k < 3; k++ )
			toward [ k ] -= area_normal [ k ] * along;

		switch ( settings.brush ) {

			case sculpt_brush::draw:

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = area_normal [ k ] * lift * f * sign;

				break;

			case sculpt_brush::inflate:

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = n [ k ] * lift * 0.6f * f * sign;

				break;

			case sculpt_brush::blob: {

				float out [ 3 ] = { p [ 0 ] - center [ 0 ], p [ 1 ] - center [ 1 ], p [ 2 ] - center [ 2 ] };
				float size = math::sqrt ( out [ 0 ] * out [ 0 ] + out [ 1 ] * out [ 1 ] + out [ 2 ] * out [ 2 ] );

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = ( size > 1e-9f ? out [ k ] / size * 0.5f : 0.0f ) * lift * f * sign + area_normal [ k ] * lift * 0.5f * f * sign;

				break;

			}

			case sculpt_brush::smooth: {

				int32_t from = surface.neighbor_start [ static_cast < size_t > ( w ) ];
				int32_t to = surface.neighbor_start [ static_cast < size_t > ( w ) + 1 ];

				if ( to <= from )
					break;

				float average [ 3 ] = { };

				for ( int32_t j = from; j < to; j++ )
					for ( int32_t k = 0; k < 3; k++ )
						average [ k ] += surface.positions [ static_cast < size_t > ( surface.neighbors [ static_cast < size_t > ( j ) ] ) * 3 + k ];

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = ( average [ k ] / static_cast < float > ( to - from ) - p [ k ] ) * base::min ( settings.strength, 1.0f ) * f;

				break;

			}

			case sculpt_brush::flatten:
			case sculpt_brush::scrape: {

				if ( settings.brush == sculpt_brush::scrape && height * sign <= 0.0f )
					break;

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = -area_normal [ k ] * height * base::min ( settings.strength, 1.0f ) * f;

				break;

			}

			case sculpt_brush::clay: {

				float gap = height - lift * sign;

				if ( gap * sign >= 0.0f )
					break;

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = -area_normal [ k ] * gap * base::min ( settings.strength * 2.0f, 1.0f ) * f;

				break;

			}

			case sculpt_brush::pinch:

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = toward [ k ] * base::min ( settings.strength, 1.0f ) * 0.5f * f * sign;

				break;

			case sculpt_brush::crease:

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = -area_normal [ k ] * lift * f * sign + toward [ k ] * base::min ( settings.strength, 1.0f ) * 0.3f * f;

				break;

			case sculpt_brush::grab:

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = settings.delta [ k ] * f;

				break;

			case sculpt_brush::layer: {

				const float* origin = start.data ( ) + static_cast < size_t > ( w ) * 3;
				float risen = ( p [ 0 ] - origin [ 0 ] ) * area_normal [ 0 ] + ( p [ 1 ] - origin [ 1 ] ) * area_normal [ 1 ] + ( p [ 2 ] - origin [ 2 ] ) * area_normal [ 2 ];
				float target = lift * sign * f;

				if ( ( sign > 0.0f && risen >= target ) || ( sign < 0.0f && risen <= target ) )
					break;

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = area_normal [ k ] * ( target - risen ) * 0.5f;

				break;

			}

		}

	}

	for ( int32_t i = 0; i < inside.count ( ); i++ ) {

		int32_t w = inside [ static_cast < size_t > ( i ) ];
		float* p = surface.positions.data ( ) + static_cast < size_t > ( w ) * 3;
		const float* d = moves.data ( ) + static_cast < size_t > ( i ) * 3;

		if ( d [ 0 ] == 0.0f && d [ 1 ] == 0.0f && d [ 2 ] == 0.0f )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			p [ k ] += d [ k ];

		touched [ static_cast < size_t > ( w ) ] = 1;

	}

}

bool assets::sculpt_stroke ( const topology_mesh& mesh, const base::list < float >& points, const sculpt_settings& settings, base::list < float >& moved, base::list < uint8_t >& touched, sculpt_report& report ) {

	report = sculpt_report ( );

	sculpt_surface surface;

	if ( points.count ( ) < 3 || !build_sculpt_surface ( mesh, surface ) )
		return false;

	base::list < float > start = surface.positions;
	base::list < uint8_t > weld_touched;
	base::list < float > dabs;
	base::list < float > snapped = points;
	float reach = settings.radius * 4.0f;

	for ( int32_t i = 0; i + 2 < snapped.count ( ); i += 3 ) {

		float* q = snapped.data ( ) + static_cast < size_t > ( i );
		float best = reach * reach;
		int32_t nearest = -1;

		for ( int32_t w = 0; w < surface.welds; w++ ) {

			const float* p = surface.positions.data ( ) + static_cast < size_t > ( w ) * 3;
			float d2 = ( p [ 0 ] - q [ 0 ] ) * ( p [ 0 ] - q [ 0 ] ) + ( p [ 1 ] - q [ 1 ] ) * ( p [ 1 ] - q [ 1 ] ) + ( p [ 2 ] - q [ 2 ] ) * ( p [ 2 ] - q [ 2 ] );

			if ( d2 < best ) {

				best = d2;
				nearest = w;

			}

		}

		for ( int32_t k = 0; nearest >= 0 && k < 3; k++ )
			q [ k ] = surface.positions [ static_cast < size_t > ( nearest ) * 3 + k ];

	}
	float step = base::max ( settings.radius * base::max ( settings.spacing, 0.01f ), 1e-4f );

	weld_touched.fill ( static_cast < size_t > ( surface.welds ), 0 );

	for ( int32_t k = 0; k < 3; k++ )
		dabs.push ( snapped [ static_cast < size_t > ( k ) ] );

	for ( int32_t i = 3; i + 2 < snapped.count ( ) && dabs.count ( ) / 3 < sculpt_dab_limit; i += 3 ) {

		const float* a = snapped.data ( ) + static_cast < size_t > ( i - 3 );
		const float* b = snapped.data ( ) + static_cast < size_t > ( i );
		float span = math::sqrt ( ( b [ 0 ] - a [ 0 ] ) * ( b [ 0 ] - a [ 0 ] ) + ( b [ 1 ] - a [ 1 ] ) * ( b [ 1 ] - a [ 1 ] ) + ( b [ 2 ] - a [ 2 ] ) * ( b [ 2 ] - a [ 2 ] ) );
		int32_t pieces = base::max ( 1, static_cast < int32_t > ( math::ceil ( span / step ) ) );

		for ( int32_t s = 1; s <= pieces && dabs.count ( ) / 3 < sculpt_dab_limit; s++ )
			for ( int32_t k = 0; k < 3; k++ )
				dabs.push ( a [ k ] + ( b [ k ] - a [ k ] ) * static_cast < float > ( s ) / static_cast < float > ( pieces ) );

	}

	sculpt_settings mirrored = settings;

	if ( settings.mirror >= 0 && settings.mirror < 3 )
		mirrored.delta [ settings.mirror ] = -settings.delta [ settings.mirror ];

	for ( int32_t i = 0; i + 2 < dabs.count ( ); i += 3 ) {

		const float* center = dabs.data ( ) + static_cast < size_t > ( i );

		sculpt_dab ( surface, start, settings, center, weld_touched );
		report.dabs++;

		if ( settings.mirror >= 0 && settings.mirror < 3 ) {

			float other [ 3 ] = { center [ 0 ], center [ 1 ], center [ 2 ] };

			other [ settings.mirror ] = -other [ settings.mirror ];
			sculpt_dab ( surface, start, mirrored, other, weld_touched );
			report.dabs++;

		}

		sculpt_normals ( mesh, surface );

	}

	moved = mesh.positions;
	touched.fill ( static_cast < size_t > ( mesh.vertex_count ), 0 );

	for ( int32_t w = 0; w < surface.welds; w++ ) {

		if ( !weld_touched [ static_cast < size_t > ( w ) ] )
			continue;

		report.touched++;

		float move = 0.0f;

		for ( int32_t k = 0; k < 3; k++ ) {

			float delta = surface.positions [ static_cast < size_t > ( w ) * 3 + k ] - start [ static_cast < size_t > ( w ) * 3 + k ];

			move += delta * delta;

		}

		report.largest_move = base::max ( report.largest_move, math::sqrt ( move ) );

		for ( int32_t m = surface.first_vertex [ static_cast < size_t > ( w ) ]; m < surface.first_vertex [ static_cast < size_t > ( w ) + 1 ]; m++ ) {

			int32_t v = surface.members [ static_cast < size_t > ( m ) ];

			for ( int32_t k = 0; k < 3; k++ )
				moved [ static_cast < size_t > ( v ) * 3 + k ] = surface.positions [ static_cast < size_t > ( w ) * 3 + k ];

			touched [ static_cast < size_t > ( v ) ] = 1;

		}

	}

	return report.dabs > 0;

}