#include "render/trace/bvh/bvh.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

void render::build_trace_bvh ( trace_scene& scene ) {

	int32_t triangles = trace_triangle_count ( scene );
	base::list < float > centers;
	base::list < float > boxes;

	scene.nodes.clear ( );
	scene.order.clear ( );
	scene.packed.clear ( );

	if ( !triangles )
		return;

	centers.resize ( static_cast < size_t > ( triangles ) * 3 );
	boxes.resize ( static_cast < size_t > ( triangles ) * 6 );
	scene.order.resize ( static_cast < size_t > ( triangles ) );

	for ( int32_t t = 0; t < triangles; t++ ) {

		float* box = boxes.data ( ) + static_cast < size_t > ( t ) * 6;

		scene.order [ static_cast < size_t > ( t ) ] = t;

		for ( int32_t k = 0; k < 3; k++ ) {

			box [ k ] = trace_far;
			box [ 3 + k ] = -trace_far;

		}

		for ( int32_t corner = 0; corner < 3; corner++ ) {

			const float* p = scene.positions.data ( ) + static_cast < size_t > ( scene.indices [ static_cast < size_t > ( t * 3 + corner ) ] ) * 3;

			for ( int32_t k = 0; k < 3; k++ ) {

				box [ k ] = base::min ( box [ k ], p [ k ] );
				box [ 3 + k ] = base::max ( box [ 3 + k ], p [ k ] );

			}

		}

		for ( int32_t k = 0; k < 3; k++ )
			centers [ static_cast < size_t > ( t * 3 + k ) ] = ( box [ k ] + box [ 3 + k ] ) * 0.5f;

	}

	auto area = [ ] ( const float* low, const float* high ) {

		float d [ 3 ] = { base::max ( high [ 0 ] - low [ 0 ], 0.0f ), base::max ( high [ 1 ] - low [ 1 ], 0.0f ), base::max ( high [ 2 ] - low [ 2 ], 0.0f ) };

		return d [ 0 ] * d [ 1 ] + d [ 1 ] * d [ 2 ] + d [ 2 ] * d [ 0 ];

	};

	base::list < trace_build_item > work;

	scene.nodes.emplace ( );
	work.push ( trace_build_item { 0, 0, triangles } );

	while ( !work.empty ( ) ) {

		trace_build_item item = work.back ( );

		work.pop ( );

		trace_node& node = scene.nodes [ static_cast < size_t > ( item.node ) ];
		float center_low [ 3 ] = { trace_far, trace_far, trace_far };
		float center_high [ 3 ] = { -trace_far, -trace_far, -trace_far };

		for ( int32_t k = 0; k < 3; k++ ) {

			node.low [ k ] = trace_far;
			node.high [ k ] = -trace_far;

		}

		for ( int32_t i = item.first; i < item.first + item.count; i++ ) {

			int32_t t = scene.order [ static_cast < size_t > ( i ) ];
			const float* box = boxes.data ( ) + static_cast < size_t > ( t ) * 6;

			for ( int32_t k = 0; k < 3; k++ ) {

				node.low [ k ] = base::min ( node.low [ k ], box [ k ] );
				node.high [ k ] = base::max ( node.high [ k ], box [ 3 + k ] );
				center_low [ k ] = base::min ( center_low [ k ], centers [ static_cast < size_t > ( t * 3 + k ) ] );
				center_high [ k ] = base::max ( center_high [ k ], centers [ static_cast < size_t > ( t * 3 + k ) ] );

			}

		}

		node.start = item.first;
		node.count = item.count;

		if ( item.count <= trace_leaf_limit )
			continue;

		float best_cost = static_cast < float > ( item.count ) * area ( node.low, node.high );
		int32_t best_axis = -1;
		int32_t best_split = 0;

		for ( int32_t axis = 0; axis < 3; axis++ ) {

			float extent = center_high [ axis ] - center_low [ axis ];

			if ( extent <= 1e-12f )
				continue;

			int32_t bin_counts [ trace_bins ] = { };
			float bin_low [ trace_bins ] [ 3 ];
			float bin_high [ trace_bins ] [ 3 ];

			for ( int32_t b = 0; b < trace_bins; b++ ) {

				for ( int32_t k = 0; k < 3; k++ ) {

					bin_low [ b ] [ k ] = trace_far;
					bin_high [ b ] [ k ] = -trace_far;

				}

			}

			float scale = static_cast < float > ( trace_bins ) / extent;

			for ( int32_t i = item.first; i < item.first + item.count; i++ ) {

				int32_t t = scene.order [ static_cast < size_t > ( i ) ];
				int32_t b = base::min ( static_cast < int32_t > ( ( centers [ static_cast < size_t > ( t * 3 + axis ) ] - center_low [ axis ] ) * scale ), trace_bins - 1 );
				const float* box = boxes.data ( ) + static_cast < size_t > ( t ) * 6;

				bin_counts [ b ]++;

				for ( int32_t k = 0; k < 3; k++ ) {

					bin_low [ b ] [ k ] = base::min ( bin_low [ b ] [ k ], box [ k ] );
					bin_high [ b ] [ k ] = base::max ( bin_high [ b ] [ k ], box [ 3 + k ] );

				}

			}

			float right_area [ trace_bins ] = { };
			int32_t right_count [ trace_bins ] = { };
			float low [ 3 ] = { trace_far, trace_far, trace_far };
			float high [ 3 ] = { -trace_far, -trace_far, -trace_far };
			int32_t running = 0;

			for ( int32_t b = trace_bins - 1; b > 0; b-- ) {

				running += bin_counts [ b ];

				for ( int32_t k = 0; k < 3; k++ ) {

					low [ k ] = base::min ( low [ k ], bin_low [ b ] [ k ] );
					high [ k ] = base::max ( high [ k ], bin_high [ b ] [ k ] );

				}

				right_count [ b ] = running;
				right_area [ b ] = running ? area ( low, high ) : 0.0f;

			}

			for ( int32_t k = 0; k < 3; k++ ) {

				low [ k ] = trace_far;
				high [ k ] = -trace_far;

			}

			running = 0;

			for ( int32_t b = 0; b < trace_bins - 1; b++ ) {

				running += bin_counts [ b ];

				for ( int32_t k = 0; k < 3; k++ ) {

					low [ k ] = base::min ( low [ k ], bin_low [ b ] [ k ] );
					high [ k ] = base::max ( high [ k ], bin_high [ b ] [ k ] );

				}

				if ( !running || !right_count [ b + 1 ] )
					continue;

				float cost = 0.125f * area ( node.low, node.high ) + static_cast < float > ( running ) * area ( low, high ) + static_cast < float > ( right_count [ b + 1 ] ) * right_area [ b + 1 ];

				if ( cost < best_cost ) {

					best_cost = cost;
					best_axis = axis;
					best_split = b;

				}

			}

		}

		int32_t middle = item.first;

		if ( best_axis >= 0 ) {

			float scale = static_cast < float > ( trace_bins ) / ( center_high [ best_axis ] - center_low [ best_axis ] );
			int32_t left = item.first;
			int32_t right = item.first + item.count - 1;

			while ( left <= right ) {

				int32_t t = scene.order [ static_cast < size_t > ( left ) ];
				int32_t b = base::min ( static_cast < int32_t > ( ( centers [ static_cast < size_t > ( t * 3 + best_axis ) ] - center_low [ best_axis ] ) * scale ), trace_bins - 1 );

				if ( b <= best_split )
					left++;
				else {

					scene.order [ static_cast < size_t > ( left ) ] = scene.order [ static_cast < size_t > ( right ) ];
					scene.order [ static_cast < size_t > ( right ) ] = t;
					right--;

				}

			}

			middle = left;

		} else if ( item.count > trace_leaf_limit * 4 )
			middle = item.first + item.count / 2;

		if ( middle <= item.first || middle >= item.first + item.count )
			continue;

		int32_t child = scene.nodes.count ( );

		scene.nodes.emplace ( );
		scene.nodes.emplace ( );

		trace_node& parent = scene.nodes [ static_cast < size_t > ( item.node ) ];

		parent.start = child;
		parent.count = 0;
		work.push ( trace_build_item { child, item.first, middle - item.first } );
		work.push ( trace_build_item { child + 1, middle, item.first + item.count - middle } );

	}

	scene.packed.resize ( static_cast < size_t > ( triangles ) * 9 );

	for ( int32_t i = 0; i < triangles; i++ ) {

		int32_t t = scene.order [ static_cast < size_t > ( i ) ];
		const float* p [ 3 ];

		for ( int32_t corner = 0; corner < 3; corner++ )
			p [ corner ] = scene.positions.data ( ) + static_cast < size_t > ( scene.indices [ static_cast < size_t > ( t * 3 + corner ) ] ) * 3;

		float* out = scene.packed.data ( ) + static_cast < size_t > ( i ) * 9;

		for ( int32_t k = 0; k < 3; k++ ) {

			out [ k ] = p [ 0 ] [ k ];
			out [ 3 + k ] = p [ 1 ] [ k ] - p [ 0 ] [ k ];
			out [ 6 + k ] = p [ 2 ] [ k ] - p [ 0 ] [ k ];

		}

	}

}

void render::prepare_ray ( trace_ray& ray ) {

	for ( int32_t k = 0; k < 3; k++ ) {

		float d = ray.direction [ k ];

		ray.inverse [ k ] = math::abs ( d ) > 1e-12f ? 1.0f / d : ( d < 0.0f ? -1e12f : 1e12f );

	}

}

bool render::trace_closest ( const trace_scene& scene, const trace_ray& ray, trace_hit& hit ) {

	if ( scene.nodes.empty ( ) )
		return false;

	int32_t stack [ trace_stack_limit ];
	int32_t depth = 0;
	float closest = ray.limit;
	bool found = false;

	stack [ depth++ ] = 0;

	auto enter = [ & ] ( const trace_node& node, float& near_distance ) {

		float t0 = 0.0f;
		float t1 = closest;

		for ( int32_t k = 0; k < 3; k++ ) {

			float a = ( node.low [ k ] - ray.origin [ k ] ) * ray.inverse [ k ];
			float b = ( node.high [ k ] - ray.origin [ k ] ) * ray.inverse [ k ];

			t0 = base::max ( t0, base::min ( a, b ) );
			t1 = base::min ( t1, base::max ( a, b ) );

		}

		near_distance = t0;

		return t0 <= t1;

	};

	while ( depth > 0 ) {

		const trace_node& node = scene.nodes [ static_cast < size_t > ( stack [ --depth ] ) ];
		float near_distance = 0.0f;

		if ( !enter ( node, near_distance ) )
			continue;

		if ( node.count ) {

			for ( int32_t i = node.start; i < node.start + node.count; i++ ) {

				const float* packed = scene.packed.data ( ) + static_cast < size_t > ( i ) * 9;
				const float* e1 = packed + 3;
				const float* e2 = packed + 6;
				float p [ 3 ] = { ray.direction [ 1 ] * e2 [ 2 ] - ray.direction [ 2 ] * e2 [ 1 ], ray.direction [ 2 ] * e2 [ 0 ] - ray.direction [ 0 ] * e2 [ 2 ], ray.direction [ 0 ] * e2 [ 1 ] - ray.direction [ 1 ] * e2 [ 0 ] };
				float det = e1 [ 0 ] * p [ 0 ] + e1 [ 1 ] * p [ 1 ] + e1 [ 2 ] * p [ 2 ];

				if ( math::abs ( det ) < 1e-14f )
					continue;

				float inv = 1.0f / det;
				float s [ 3 ] = { ray.origin [ 0 ] - packed [ 0 ], ray.origin [ 1 ] - packed [ 1 ], ray.origin [ 2 ] - packed [ 2 ] };
				float u = ( s [ 0 ] * p [ 0 ] + s [ 1 ] * p [ 1 ] + s [ 2 ] * p [ 2 ] ) * inv;

				if ( u < 0.0f || u > 1.0f )
					continue;

				float q [ 3 ] = { s [ 1 ] * e1 [ 2 ] - s [ 2 ] * e1 [ 1 ], s [ 2 ] * e1 [ 0 ] - s [ 0 ] * e1 [ 2 ], s [ 0 ] * e1 [ 1 ] - s [ 1 ] * e1 [ 0 ] };
				float v = ( ray.direction [ 0 ] * q [ 0 ] + ray.direction [ 1 ] * q [ 1 ] + ray.direction [ 2 ] * q [ 2 ] ) * inv;

				if ( v < 0.0f || u + v > 1.0f )
					continue;

				float t = ( e2 [ 0 ] * q [ 0 ] + e2 [ 1 ] * q [ 1 ] + e2 [ 2 ] * q [ 2 ] ) * inv;

				if ( t > 1e-5f && t < closest ) {

					closest = t;
					hit.distance = t;
					hit.triangle = scene.order [ static_cast < size_t > ( i ) ];
					hit.u = u;
					hit.v = v;
					found = true;

				}

			}

			continue;

		}

		if ( depth + 2 > trace_stack_limit )
			continue;

		const trace_node& left = scene.nodes [ static_cast < size_t > ( node.start ) ];
		const trace_node& right = scene.nodes [ static_cast < size_t > ( node.start + 1 ) ];
		float near_left = 0.0f;
		float near_right = 0.0f;
		bool hit_left = enter ( left, near_left );
		bool hit_right = enter ( right, near_right );

		if ( hit_left && hit_right ) {

			if ( near_left <= near_right ) {

				stack [ depth++ ] = node.start + 1;
				stack [ depth++ ] = node.start;

			} else {

				stack [ depth++ ] = node.start;
				stack [ depth++ ] = node.start + 1;

			}

		} else if ( hit_left )
			stack [ depth++ ] = node.start;
		else if ( hit_right )
			stack [ depth++ ] = node.start + 1;

	}

	return found;

}

bool render::trace_any ( const trace_scene& scene, const trace_ray& ray ) {

	if ( scene.nodes.empty ( ) )
		return false;

	int32_t stack [ trace_stack_limit ];
	int32_t depth = 0;

	stack [ depth++ ] = 0;

	while ( depth > 0 ) {

		const trace_node& node = scene.nodes [ static_cast < size_t > ( stack [ --depth ] ) ];
		float t0 = 0.0f;
		float t1 = ray.limit;

		for ( int32_t k = 0; k < 3; k++ ) {

			float a = ( node.low [ k ] - ray.origin [ k ] ) * ray.inverse [ k ];
			float b = ( node.high [ k ] - ray.origin [ k ] ) * ray.inverse [ k ];

			t0 = base::max ( t0, base::min ( a, b ) );
			t1 = base::min ( t1, base::max ( a, b ) );

		}

		if ( t0 > t1 )
			continue;

		if ( !node.count ) {

			if ( depth + 2 <= trace_stack_limit ) {

				stack [ depth++ ] = node.start;
				stack [ depth++ ] = node.start + 1;

			}

			continue;

		}

		for ( int32_t i = node.start; i < node.start + node.count; i++ ) {

			const float* packed = scene.packed.data ( ) + static_cast < size_t > ( i ) * 9;
			const float* e1 = packed + 3;
			const float* e2 = packed + 6;
			float p [ 3 ] = { ray.direction [ 1 ] * e2 [ 2 ] - ray.direction [ 2 ] * e2 [ 1 ], ray.direction [ 2 ] * e2 [ 0 ] - ray.direction [ 0 ] * e2 [ 2 ], ray.direction [ 0 ] * e2 [ 1 ] - ray.direction [ 1 ] * e2 [ 0 ] };
			float det = e1 [ 0 ] * p [ 0 ] + e1 [ 1 ] * p [ 1 ] + e1 [ 2 ] * p [ 2 ];

			if ( math::abs ( det ) < 1e-14f )
				continue;

			float inv = 1.0f / det;
			float s [ 3 ] = { ray.origin [ 0 ] - packed [ 0 ], ray.origin [ 1 ] - packed [ 1 ], ray.origin [ 2 ] - packed [ 2 ] };
			float u = ( s [ 0 ] * p [ 0 ] + s [ 1 ] * p [ 1 ] + s [ 2 ] * p [ 2 ] ) * inv;

			if ( u < 0.0f || u > 1.0f )
				continue;

			float q [ 3 ] = { s [ 1 ] * e1 [ 2 ] - s [ 2 ] * e1 [ 1 ], s [ 2 ] * e1 [ 0 ] - s [ 0 ] * e1 [ 2 ], s [ 0 ] * e1 [ 1 ] - s [ 1 ] * e1 [ 0 ] };
			float v = ( ray.direction [ 0 ] * q [ 0 ] + ray.direction [ 1 ] * q [ 1 ] + ray.direction [ 2 ] * q [ 2 ] ) * inv;

			if ( v < 0.0f || u + v > 1.0f )
				continue;

			float t = ( e2 [ 0 ] * q [ 0 ] + e2 [ 1 ] * q [ 1 ] + e2 [ 2 ] * q [ 2 ] ) * inv;

			if ( t > 1e-5f && t < ray.limit )
				return true;

		}

	}

	return false;

}

bool render::check_trace_bvh ( const trace_scene& scene ) {

	int32_t triangles = trace_triangle_count ( scene );

	if ( !triangles )
		return scene.nodes.empty ( );

	base::list < uint8_t > seen;

	seen.fill ( static_cast < size_t > ( triangles ), 0 );

	for ( int32_t n = 0; n < scene.nodes.count ( ); n++ ) {

		const trace_node& node = scene.nodes [ static_cast < size_t > ( n ) ];

		if ( !node.count ) {

			if ( node.start <= n || node.start + 1 >= scene.nodes.count ( ) )
				return false;

			for ( int32_t c = 0; c < 2; c++ ) {

				const trace_node& child = scene.nodes [ static_cast < size_t > ( node.start + c ) ];

				for ( int32_t k = 0; k < 3; k++ )
					if ( child.low [ k ] < node.low [ k ] || child.high [ k ] > node.high [ k ] )
						return false;

			}

			continue;

		}

		for ( int32_t i = node.start; i < node.start + node.count; i++ ) {

			if ( i < 0 || i >= triangles )
				return false;

			int32_t t = scene.order [ static_cast < size_t > ( i ) ];

			if ( seen [ static_cast < size_t > ( t ) ]++ )
				return false;

			for ( int32_t corner = 0; corner < 3; corner++ ) {

				const float* p = scene.positions.data ( ) + static_cast < size_t > ( scene.indices [ static_cast < size_t > ( t * 3 + corner ) ] ) * 3;

				for ( int32_t k = 0; k < 3; k++ )
					if ( p [ k ] < node.low [ k ] || p [ k ] > node.high [ k ] )
						return false;

			}

		}

	}

	for ( uint8_t mark : seen )
		if ( mark != 1 )
			return false;

	return true;

}