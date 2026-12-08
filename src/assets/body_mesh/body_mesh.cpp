#include "assets/body_mesh/body_mesh.h"
#include "base/math/math.h"
#include "base/utility/utility.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"

void assets::body_bones_from_mesh ( const model_mesh& mesh, base::list < body_bone >& out ) {

	out.clear ( );

	for ( const model_bone& bone : mesh.bones ) {

		body_bone& made = out.emplace ( );
		const float view [ 3 ] = { bone.world [ 12 ], bone.world [ 13 ], bone.world [ 14 ] };

		made.name = base::text ( bone.name.get ( ) );
		made.parent = bone.parent;
		view_to_source ( view, made.position );

	}

}

int32_t assets::body_bone_index ( const base::list < body_bone >& bones, const wchar_t* name ) {

	for ( int32_t i = 0; name && i < bones.count ( ); i++ )
		if ( !base::compare_folded ( bones [ static_cast < size_t > ( i ) ].name.get ( ), name ) )
			return i;

	return -1;

}

float assets::body_shape_distance ( const body_shape& shape, const float* p ) {

	math::vec3 point ( p [ 0 ], p [ 1 ], p [ 2 ] );
	math::vec3 a ( shape.a [ 0 ], shape.a [ 1 ], shape.a [ 2 ] );

	if ( shape.kind == body_capsule ) {

		math::vec3 b ( shape.b [ 0 ], shape.b [ 1 ], shape.b [ 2 ] );
		math::vec3 ab = b - a;
		float length_squared = math::dot ( ab, ab );
		float t = length_squared > 1e-9f ? math::saturate ( math::dot ( point - a, ab ) / length_squared ) : 0.0f;
		math::vec3 gap = point - ( a + ab * t );

		return math::sqrt ( math::dot ( gap, gap ) ) - ( shape.r0 + ( shape.r1 - shape.r0 ) * t );

	}

	if ( shape.kind == body_sphere ) {

		math::vec3 gap = point - a;

		return math::sqrt ( math::dot ( gap, gap ) ) - shape.r0;

	}

	float local [ 3 ];

	for ( int32_t k = 0; k < 3; k++ )
		local [ k ] = p [ k ] - shape.a [ k ];

	if ( shape.framed ) {

		float d [ 3 ] = { local [ 0 ], local [ 1 ], local [ 2 ] };

		for ( int32_t k = 0; k < 3; k++ )
			local [ k ] = d [ 0 ] * shape.frame [ k * 3 ] + d [ 1 ] * shape.frame [ k * 3 + 1 ] + d [ 2 ] * shape.frame [ k * 3 + 2 ];

	}

	if ( shape.kind == body_box ) {

		float q [ 3 ];
		float outside = 0.0f;
		float inside = -1e30f;

		for ( int32_t k = 0; k < 3; k++ ) {

			q [ k ] = math::abs ( local [ k ] ) - shape.size [ k ] + shape.round;
			outside += base::max ( q [ k ], 0.0f ) * base::max ( q [ k ], 0.0f );
			inside = base::max ( inside, q [ k ] );

		}

		return math::sqrt ( outside ) + base::min ( inside, 0.0f ) - shape.round;

	}

	if ( shape.kind == body_ellipsoid ) {

		float k0 = 0.0f;
		float k1 = 0.0f;

		for ( int32_t k = 0; k < 3; k++ ) {

			float r = base::max ( shape.size [ k ], 1e-4f );
			float d = local [ k ];

			k0 += ( d / r ) * ( d / r );
			k1 += ( d / ( r * r ) ) * ( d / ( r * r ) );

		}

		k0 = math::sqrt ( k0 );
		k1 = math::sqrt ( k1 );

		return k1 > 1e-9f ? k0 * ( k0 - 1.0f ) / k1 : -base::min ( shape.size [ 0 ], base::min ( shape.size [ 1 ], shape.size [ 2 ] ) );

	}

	math::vec3 axis = math::normalize ( math::vec3 ( shape.axis [ 0 ], shape.axis [ 1 ], shape.axis [ 2 ] ) );
	math::vec3 q = point - a;
	float height = math::dot ( q, axis );
	math::vec3 flat = q - axis * height;
	float radial = math::sqrt ( math::dot ( flat, flat ) ) - shape.r0;
	float stretched = height / base::max ( shape.size [ 2 ], 1e-3f );

	return math::sqrt ( radial * radial + stretched * stretched ) - shape.r1;

}

void assets::body_shape_bounds ( const body_shape& shape, float extra, float* low, float* high ) {

	float reach = base::max ( shape.r0, shape.r1 );

	if ( shape.kind == body_box || shape.kind == body_ellipsoid ) {

		float length = math::sqrt ( shape.size [ 0 ] * shape.size [ 0 ] + shape.size [ 1 ] * shape.size [ 1 ] + shape.size [ 2 ] * shape.size [ 2 ] );

		reach = shape.framed ? length : base::max ( shape.size [ 0 ], base::max ( shape.size [ 1 ], shape.size [ 2 ] ) );

	}

	if ( shape.kind == body_ring )
		reach = shape.r0 + shape.r1 * base::max ( shape.size [ 2 ], 1.0f );

	reach += extra;

	for ( int32_t k = 0; k < 3; k++ ) {

		low [ k ] = base::min ( shape.a [ k ], shape.kind == body_capsule ? shape.b [ k ] : shape.a [ k ] ) - reach;
		high [ k ] = base::max ( shape.a [ k ], shape.kind == body_capsule ? shape.b [ k ] : shape.a [ k ] ) + reach;

	}

}

bool assets::set_body_frame ( body_shape& shape, const float* x_axis, const float* y_axis ) {

	math::vec3 x ( x_axis [ 0 ], x_axis [ 1 ], x_axis [ 2 ] );
	math::vec3 y ( y_axis [ 0 ], y_axis [ 1 ], y_axis [ 2 ] );

	if ( math::dot ( x, x ) < 1e-12f || math::dot ( y, y ) < 1e-12f )
		return false;

	x = math::normalize ( x );
	y = y - x * math::dot ( y, x );

	if ( math::dot ( y, y ) < 1e-12f )
		return false;

	y = math::normalize ( y );

	math::vec3 z = math::cross ( x, y );
	math::vec3 axes [ 3 ] = { x, y, z };

	for ( int32_t k = 0; k < 3; k++ ) {

		shape.frame [ k * 3 ] = axes [ k ].x;
		shape.frame [ k * 3 + 1 ] = axes [ k ].y;
		shape.frame [ k * 3 + 2 ] = axes [ k ].z;

	}

	shape.framed = true;

	return true;

}

float assets::body_distance ( const base::list < body_shape >& shapes, const body_options& options, const float* p ) {

	float result = 1e30f;
	bool any = false;

	for ( const body_shape& shape : shapes ) {

		if ( shape.cut )
			continue;

		float d = body_shape_distance ( shape, p );
		float k = shape.blend >= 0.0f ? shape.blend : options.blend;

		if ( !any || k <= 0.0f )
			result = any ? base::min ( result, d ) : d;
		else {

			float h = math::saturate ( 0.5f + 0.5f * ( d - result ) / k );

			result = d + ( result - d ) * h - k * h * ( 1.0f - h );

		}

		any = true;

	}

	for ( const body_shape& shape : shapes ) {

		if ( !shape.cut )
			continue;

		float d = body_shape_distance ( shape, p );
		float k = shape.blend >= 0.0f ? shape.blend : options.blend * 0.5f;

		if ( k <= 0.0f )
			result = base::max ( result, -d );
		else {

			float h = math::saturate ( 0.5f - 0.5f * ( result + d ) / k );

			result = result + ( -d - result ) * h + k * h * ( 1.0f - h );

		}

	}

	return result;

}

void assets::auto_body_shapes ( const model_mesh& mesh, const base::list < body_bone >& bones, float scale, base::list < body_shape >& out ) {

	int32_t bone_count = bones.count ( );
	base::list < base::list < float > > near_a;
	base::list < base::list < float > > near_b;
	base::list < int32_t > child;
	base::list < float > centroid;
	base::list < int32_t > owned;

	near_a.resize ( static_cast < size_t > ( bone_count ) );
	near_b.resize ( static_cast < size_t > ( bone_count ) );
	child.fill ( static_cast < size_t > ( bone_count ), -1 );
	centroid.fill ( static_cast < size_t > ( bone_count ) * 3, 0.0f );
	owned.fill ( static_cast < size_t > ( bone_count ), 0 );

	base::list < float > subtree;

	subtree.fill ( static_cast < size_t > ( bone_count ), 0.0f );

	for ( const model_vertex& vertex : mesh.vertices ) {

		int32_t best = -1;
		float strongest = 0.0f;

		for ( int32_t k = 0; k < 4; k++ ) {

			if ( vertex.weights [ k ] > strongest ) {

				strongest = vertex.weights [ k ];
				best = vertex.bones [ k ];

			}

		}

		if ( best < 0 || best >= bone_count )
			continue;

		for ( int32_t walk = best; walk >= 0; walk = bones [ static_cast < size_t > ( walk ) ].parent )
			subtree [ static_cast < size_t > ( walk ) ] += 1.0f;

	}

	for ( int32_t b = 0; b < bone_count; b++ ) {

		float best_score = 0.0f;
		const float* from = bones [ static_cast < size_t > ( b ) ].position;

		for ( int32_t c = 0; c < bone_count; c++ ) {

			if ( bones [ static_cast < size_t > ( c ) ].parent != b )
				continue;

			const float* to = bones [ static_cast < size_t > ( c ) ].position;
			float length = math::sqrt ( ( to [ 0 ] - from [ 0 ] ) * ( to [ 0 ] - from [ 0 ] ) + ( to [ 1 ] - from [ 1 ] ) * ( to [ 1 ] - from [ 1 ] ) + ( to [ 2 ] - from [ 2 ] ) * ( to [ 2 ] - from [ 2 ] ) );
			float score = length > 0.5f && subtree [ static_cast < size_t > ( c ) ] > 0.0f ? subtree [ static_cast < size_t > ( c ) ] + length * 0.01f : 0.0f;

			if ( score > best_score ) {

				best_score = score;
				child [ static_cast < size_t > ( b ) ] = c;

			}

		}

	}

	for ( const model_vertex& vertex : mesh.vertices ) {

		int32_t best = -1;
		float strongest = 0.0f;

		for ( int32_t k = 0; k < 4; k++ ) {

			if ( vertex.weights [ k ] > strongest ) {

				strongest = vertex.weights [ k ];
				best = vertex.bones [ k ];

			}

		}

		if ( best < 0 || best >= bone_count || strongest < 0.5f )
			continue;

		float p [ 3 ];

		view_to_source ( vertex.position, p );

		size_t at = static_cast < size_t > ( best );

		for ( int32_t k = 0; k < 3; k++ )
			centroid [ at * 3 + static_cast < size_t > ( k ) ] += p [ k ];

		owned [ at ]++;

		int32_t c = child [ at ];

		if ( c < 0 )
			continue;

		const float* a = bones [ at ].position;
		const float* b = bones [ static_cast < size_t > ( c ) ].position;
		math::vec3 ab ( b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] );
		math::vec3 ap ( p [ 0 ] - a [ 0 ], p [ 1 ] - a [ 1 ], p [ 2 ] - a [ 2 ] );
		float length_squared = math::dot ( ab, ab );
		float t = length_squared > 1e-9f ? math::dot ( ap, ab ) / length_squared : 0.0f;
		math::vec3 gap = ap - ab * math::saturate ( t );
		float distance = math::sqrt ( math::dot ( gap, gap ) );

		if ( t < -0.25f || t > 1.25f )
			continue;

		if ( t < 0.5f )
			near_a [ at ].push ( distance );
		else
			near_b [ at ].push ( distance );

	}

	auto median = [ ] ( base::list < float >& values ) {

		if ( values.empty ( ) )
			return 0.0f;

		base::sort ( values.data ( ), values.count ( ), [ ] ( float x, float y ) { return x < y; } );

		return values [ static_cast < size_t > ( values.count ( ) / 2 ) ];

	};

	for ( int32_t b = 0; b < bone_count; b++ ) {

		size_t at = static_cast < size_t > ( b );

		if ( owned [ at ] < 6 )
			continue;

		int32_t c = child [ at ];
		float ra = median ( near_a [ at ] );
		float rb = median ( near_b [ at ] );

		if ( c >= 0 && near_a [ at ].count ( ) + near_b [ at ].count ( ) >= 6 ) {

			body_shape& made = out.emplace ( );

			made.kind = body_capsule;
			made.bone = b;
			made.r0 = base::max ( ( ra > 0.0f ? ra : rb ) * scale, 0.3f );
			made.r1 = base::max ( ( rb > 0.0f ? rb : ra ) * scale, 0.3f );

			for ( int32_t k = 0; k < 3; k++ ) {

				made.a [ k ] = bones [ at ].position [ k ];
				made.b [ k ] = bones [ static_cast < size_t > ( c ) ].position [ k ];

			}

			continue;

		}

		body_shape& made = out.emplace ( );
		float center [ 3 ];
		base::list < float > distances;

		for ( int32_t k = 0; k < 3; k++ )
			center [ k ] = centroid [ at * 3 + static_cast < size_t > ( k ) ] / static_cast < float > ( owned [ at ] );

		for ( const model_vertex& vertex : mesh.vertices ) {

			int32_t best = -1;
			float strongest = 0.0f;

			for ( int32_t k = 0; k < 4; k++ ) {

				if ( vertex.weights [ k ] > strongest ) {

					strongest = vertex.weights [ k ];
					best = vertex.bones [ k ];

				}

			}

			if ( best != b || strongest < 0.5f )
				continue;

			float p [ 3 ];

			view_to_source ( vertex.position, p );
			distances.push ( math::sqrt ( ( p [ 0 ] - center [ 0 ] ) * ( p [ 0 ] - center [ 0 ] ) + ( p [ 1 ] - center [ 1 ] ) * ( p [ 1 ] - center [ 1 ] ) + ( p [ 2 ] - center [ 2 ] ) * ( p [ 2 ] - center [ 2 ] ) ) );

		}

		made.kind = body_sphere;
		made.bone = b;
		made.r0 = base::max ( median ( distances ) * scale, 0.3f );

		for ( int32_t k = 0; k < 3; k++ )
			made.a [ k ] = center [ k ];

	}

}

bool assets::parse_body_spec ( const wchar_t* text, const model_mesh& mesh, const base::list < body_bone >& bones, base::list < body_shape >& shapes, body_options& options, base::text& problem ) {

	shapes.clear ( );

	if ( !text ) {

		problem = base::text ( L"no body description" );

		return false;

	}

	const wchar_t* at = text;
	int32_t line_number = 0;
	bool mirror = false;

	while ( *at ) {

		wchar_t words [ 24 ] [ 64 ] = { };
		int32_t count = 0;
		int32_t length = 0;

		line_number++;

		while ( *at && *at != L'\n' && *at != L'\r' && *at != L'#' ) {

			if ( *at == L' ' || *at == L'\t' ) {

				if ( length > 0 && count < 24 ) {

					count++;
					length = 0;

				}

			} else if ( count < 24 && length < 63 )
				words [ count ] [ length++ ] = *at;

			at++;

		}

		if ( length > 0 && count < 24 )
			count++;

		while ( *at && *at != L'\n' )
			at++;

		if ( *at == L'\n' )
			at++;

		if ( !count )
			continue;

		bool cut = base::same_text ( words [ 0 ], L"cut" );
		int32_t first = cut ? 1 : 0;
		const wchar_t* kind = words [ first ];

		auto number = [ & ] ( int32_t index, double fallback ) {

			double value = fallback;

			if ( index < count && !base::parse_real ( words [ index ], value ) )
				value = fallback;

			return static_cast < float > ( value );

		};

		auto bone_point = [ & ] ( int32_t index, float* out ) {

			int32_t bone = body_bone_index ( bones, words [ index ] );

			for ( int32_t k = 0; k < 3; k++ )
				out [ k ] = ( bone >= 0 ? bones [ static_cast < size_t > ( bone ) ].position [ k ] : 0.0f ) + number ( index + 1 + k, 0.0 );

			return bone;

		};

		if ( base::same_text ( kind, L"cell" ) ) {

			options.cell = base::clamp ( number ( 1, 0.7 ), 0.1f, 8.0f );

			continue;

		}

		if ( base::same_text ( kind, L"blend" ) ) {

			options.blend = base::clamp ( number ( 1, 1.2 ), 0.0f, 20.0f );

			continue;

		}

		if ( base::same_text ( kind, L"falloff" ) ) {

			options.falloff = base::clamp ( number ( 1, 1.6 ), 0.05f, 20.0f );

			continue;

		}

		if ( base::same_text ( kind, L"smooth" ) ) {

			options.smooth = base::clamp ( static_cast < int32_t > ( number ( 1, 2.0 ) ), 0, 20 );

			continue;

		}

		if ( base::same_text ( kind, L"mirror" ) ) {

			mirror = true;

			continue;

		}

		if ( base::same_text ( kind, L"auto" ) ) {

			auto_body_shapes ( mesh, bones, number ( 1, 1.0 ), shapes );

			continue;

		}

		if ( base::same_text ( kind, L"scale" ) || base::same_text ( kind, L"drop" ) ) {

			int32_t bone = body_bone_index ( bones, words [ 1 ] );
			float factor = number ( 2, 1.0 );
			bool drop = base::same_text ( kind, L"drop" );

			if ( bone < 0 ) {

				problem = base::text ( base::writer ( ).add ( L"line " ).number ( line_number ).add ( L": no bone named " ).add ( words [ 1 ] ).text ( ) );

				return false;

			}

			for ( int32_t s = shapes.count ( ) - 1; s >= 0; s-- ) {

				body_shape& shape = shapes [ static_cast < size_t > ( s ) ];

				if ( shape.bone != bone )
					continue;

				if ( drop ) {

					shapes.remove_at ( static_cast < size_t > ( s ) );

					continue;

				}

				shape.r0 *= factor;
				shape.r1 *= factor;

			}

			continue;

		}

		body_shape made;

		made.cut = cut;

		if ( base::same_text ( kind, L"capsule" ) && count >= first + 11 ) {

			made.kind = body_capsule;
			made.bone = bone_point ( first + 1, made.a );
			bone_point ( first + 5, made.b );
			made.r0 = number ( first + 9, 1.0 );
			made.r1 = number ( first + 10, made.r0 );
			made.blend = number ( first + 11, -1.0 );

		} else if ( base::same_text ( kind, L"sphere" ) && count >= first + 6 ) {

			made.kind = body_sphere;
			made.bone = bone_point ( first + 1, made.a );
			made.r0 = number ( first + 5, 1.0 );
			made.blend = number ( first + 6, -1.0 );

		} else if ( ( base::same_text ( kind, L"box" ) || base::same_text ( kind, L"ellipsoid" ) ) && count >= first + 8 ) {

			made.kind = base::same_text ( kind, L"box" ) ? body_box : body_ellipsoid;
			made.bone = bone_point ( first + 1, made.a );

			for ( int32_t k = 0; k < 3; k++ )
				made.size [ k ] = number ( first + 5 + k, 1.0 );

			made.round = number ( first + 8, 0.0 );
			made.blend = number ( first + 9, -1.0 );

			for ( int32_t w = first + 9; w + 6 < count; w++ ) {

				if ( !base::same_text ( words [ w ], L"frame" ) )
					continue;

				float x_axis [ 3 ] = { number ( w + 1, 1.0 ), number ( w + 2, 0.0 ), number ( w + 3, 0.0 ) };
				float y_axis [ 3 ] = { number ( w + 4, 0.0 ), number ( w + 5, 1.0 ), number ( w + 6, 0.0 ) };

				if ( !set_body_frame ( made, x_axis, y_axis ) ) {

					problem = base::text ( base::writer ( ).add ( L"line " ).number ( line_number ).add ( L": the frame axes are parallel or zero" ).text ( ) );

					return false;

				}

			}

		} else if ( base::same_text ( kind, L"ring" ) && count >= first + 11 ) {

			made.kind = body_ring;
			made.bone = bone_point ( first + 1, made.a );
			made.r0 = number ( first + 5, 1.0 );
			made.r1 = number ( first + 6, 0.5 );

			for ( int32_t k = 0; k < 3; k++ )
				made.axis [ k ] = number ( first + 7 + k, k == 2 ? 1.0 : 0.0 );

			made.size [ 2 ] = number ( first + 10, 1.0 );
			made.blend = number ( first + 11, -1.0 );

		} else {

			problem = base::text ( base::writer ( ).add ( L"line " ).number ( line_number ).add ( L": cannot read " ).add ( kind ).text ( ) );

			return false;

		}

		if ( made.bone < 0 ) {

			problem = base::text ( base::writer ( ).add ( L"line " ).number ( line_number ).add ( L": no bone named " ).add ( words [ first + 1 ] ).text ( ) );

			return false;

		}

		shapes.push ( made );

		if ( !mirror )
			continue;

		const wchar_t* name = bones [ static_cast < size_t > ( made.bone ) ].name.get ( );
		int32_t name_length = base::text_length ( name );

		wchar_t side = name_length >= 2 ? name [ name_length - 1 ] : 0;

		if ( name_length < 2 || name [ name_length - 2 ] != L'_' || ( side != L'l' && side != L'r' && side != L'L' && side != L'R' ) )
			continue;

		base::writer other;

		for ( int32_t i = 0; i + 1 < name_length; i++ )
			other.add ( name [ i ] );

		other.add ( side == L'l' ? L'r' : ( side == L'r' ? L'l' : ( side == L'L' ? L'R' : L'L' ) ) );

		int32_t twin = body_bone_index ( bones, other.text ( ) );

		if ( twin < 0 )
			continue;

		body_shape copy = made;

		copy.bone = twin;
		copy.a [ 1 ] = -copy.a [ 1 ];
		copy.b [ 1 ] = -copy.b [ 1 ];
		copy.axis [ 1 ] = -copy.axis [ 1 ];

		if ( made.framed ) {

			float x_axis [ 3 ] = { made.frame [ 0 ], -made.frame [ 1 ], made.frame [ 2 ] };
			float y_axis [ 3 ] = { made.frame [ 3 ], -made.frame [ 4 ], made.frame [ 5 ] };

			set_body_frame ( copy, x_axis, y_axis );

		}
		shapes.push ( copy );

	}

	if ( shapes.empty ( ) ) {

		problem = base::text ( L"the body description has no shapes" );

		return false;

	}

	if ( shapes.count ( ) > body_shape_limit ) {

		problem = base::text ( L"too many shapes" );

		return false;

	}

	return true;

}

bool assets::build_body_mesh ( const base::list < body_shape >& shapes, const base::list < body_bone >& bones, const body_options& options, import_mesh& out, body_report& report, base::text& problem ) {

	out = import_mesh ( );
	report = body_report ( );

	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	for ( const body_shape& shape : shapes ) {

		if ( shape.cut )
			continue;

		float shape_low [ 3 ];
		float shape_high [ 3 ];
		float reach = base::max ( base::max ( shape.r0, shape.r1 ), base::max ( shape.size [ 0 ], base::max ( shape.size [ 1 ], shape.size [ 2 ] ) ) );

		if ( shape.kind == body_ring )
			reach = shape.r0 + shape.r1 * base::max ( shape.size [ 2 ], 1.0f );

		body_shape_bounds ( shape, options.blend + options.cell * 2.0f, shape_low, shape_high );

		for ( int32_t k = 0; k < 3; k++ ) {

			low [ k ] = base::min ( low [ k ], shape.framed ? shape_low [ k ] : base::min ( shape.a [ k ], shape.kind == body_capsule ? shape.b [ k ] : shape.a [ k ] ) - reach - options.blend - options.cell * 2.0f );
			high [ k ] = base::max ( high [ k ], shape.framed ? shape_high [ k ] : base::max ( shape.a [ k ], shape.kind == body_capsule ? shape.b [ k ] : shape.a [ k ] ) + reach + options.blend + options.cell * 2.0f );

		}

	}

	if ( !( low [ 0 ] < high [ 0 ] ) ) {

		problem = base::text ( L"no shapes to build" );

		return false;

	}

	float cell = options.cell;
	int32_t n [ 3 ];

	for ( int32_t k = 0; k < 3; k++ )
		n [ k ] = base::max ( static_cast < int32_t > ( math::ceil ( ( high [ k ] - low [ k ] ) / cell ) ), 2 );

	int64_t total_cells = static_cast < int64_t > ( n [ 0 ] ) * n [ 1 ] * n [ 2 ];

	if ( total_cells > body_cell_limit ) {

		problem = base::text ( L"the grid is too fine; raise the cell size" );

		return false;

	}

	int32_t sx = n [ 0 ] + 1;
	int32_t sy = n [ 1 ] + 1;
	int32_t sz = n [ 2 ] + 1;
	base::list < float > field;

	field.resize ( static_cast < size_t > ( sx ) * static_cast < size_t > ( sy ) * static_cast < size_t > ( sz ) );

	auto corner_index = [ & ] ( int32_t x, int32_t y, int32_t z ) {

		return ( static_cast < size_t > ( z ) * static_cast < size_t > ( sy ) + static_cast < size_t > ( y ) ) * static_cast < size_t > ( sx ) + static_cast < size_t > ( x );

	};

	for ( float& value : field )
		value = body_far;

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( const body_shape& shape : shapes ) {

			if ( shape.cut != ( pass == 1 ) )
				continue;

			float k = shape.blend >= 0.0f ? shape.blend : ( pass ? options.blend * 0.5f : options.blend );
			float shape_low [ 3 ];
			float shape_high [ 3 ];
			int32_t from [ 3 ];
			int32_t to [ 3 ];

			body_shape_bounds ( shape, k + cell * 2.0f, shape_low, shape_high );

			for ( int32_t a = 0; a < 3; a++ ) {

				int32_t limit = a == 0 ? sx : a == 1 ? sy : sz;

				from [ a ] = base::clamp ( static_cast < int32_t > ( math::floor ( ( shape_low [ a ] - low [ a ] ) / cell ) ), 0, limit - 1 );
				to [ a ] = base::clamp ( static_cast < int32_t > ( math::ceil ( ( shape_high [ a ] - low [ a ] ) / cell ) ), 0, limit - 1 );

			}

			for ( int32_t z = from [ 2 ]; z <= to [ 2 ]; z++ ) {

				for ( int32_t y = from [ 1 ]; y <= to [ 1 ]; y++ ) {

					for ( int32_t x = from [ 0 ]; x <= to [ 0 ]; x++ ) {

						float p [ 3 ] = { low [ 0 ] + static_cast < float > ( x ) * cell, low [ 1 ] + static_cast < float > ( y ) * cell, low [ 2 ] + static_cast < float > ( z ) * cell };
						float& result = field [ corner_index ( x, y, z ) ];
						float d = body_shape_distance ( shape, p );

						if ( pass == 0 ) {

							if ( result >= body_far || k <= 0.0f )
								result = base::min ( result, d );
							else {

								float h = math::saturate ( 0.5f + 0.5f * ( d - result ) / k );

								result = d + ( result - d ) * h - k * h * ( 1.0f - h );

							}

						} else if ( k <= 0.0f )
							result = base::max ( result, -d );
						else {

							float h = math::saturate ( 0.5f - 0.5f * ( result + d ) / k );

							result = result + ( -d - result ) * h + k * h * ( 1.0f - h );

						}

					}

				}

			}

		}

	}

	base::list < int32_t > cell_vertex;
	base::list < float > positions;

	cell_vertex.fill ( static_cast < size_t > ( total_cells ), -1 );

	auto cell_index = [ & ] ( int32_t x, int32_t y, int32_t z ) {

		return ( static_cast < size_t > ( z ) * static_cast < size_t > ( n [ 1 ] ) + static_cast < size_t > ( y ) ) * static_cast < size_t > ( n [ 0 ] ) + static_cast < size_t > ( x );

	};

	const int32_t edges [ 12 ] [ 2 ] = { { 0, 1 }, { 2, 3 }, { 4, 5 }, { 6, 7 }, { 0, 2 }, { 1, 3 }, { 4, 6 }, { 5, 7 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };

	for ( int32_t z = 0; z < n [ 2 ]; z++ ) {

		for ( int32_t y = 0; y < n [ 1 ]; y++ ) {

			for ( int32_t x = 0; x < n [ 0 ]; x++ ) {

				float values [ 8 ];
				int32_t inside = 0;

				for ( int32_t c = 0; c < 8; c++ ) {

					values [ c ] = field [ corner_index ( x + ( c & 1 ), y + ( ( c >> 1 ) & 1 ), z + ( ( c >> 2 ) & 1 ) ) ];
					inside += values [ c ] < 0.0f ? 1 : 0;

				}

				if ( inside == 0 || inside == 8 )
					continue;

				float sum [ 3 ] = { };
				int32_t crossings = 0;

				for ( const int32_t* edge : edges ) {

					float d0 = values [ edge [ 0 ] ];
					float d1 = values [ edge [ 1 ] ];

					if ( ( d0 < 0.0f ) == ( d1 < 0.0f ) )
						continue;

					float t = d0 / ( d0 - d1 );

					for ( int32_t k = 0; k < 3; k++ ) {

						float c0 = static_cast < float > ( ( edge [ 0 ] >> k ) & 1 );
						float c1 = static_cast < float > ( ( edge [ 1 ] >> k ) & 1 );

						sum [ k ] += c0 + ( c1 - c0 ) * t;

					}

					crossings++;

				}

				cell_vertex [ cell_index ( x, y, z ) ] = positions.count ( ) / 3;
				positions.push ( low [ 0 ] + ( static_cast < float > ( x ) + sum [ 0 ] / static_cast < float > ( crossings ) ) * cell );
				positions.push ( low [ 1 ] + ( static_cast < float > ( y ) + sum [ 1 ] / static_cast < float > ( crossings ) ) * cell );
				positions.push ( low [ 2 ] + ( static_cast < float > ( z ) + sum [ 2 ] / static_cast < float > ( crossings ) ) * cell );

			}

		}

	}

	base::list < uint32_t > triangles;

	for ( int32_t axis = 0; axis < 3; axis++ ) {

		int32_t u_axis = ( axis + 1 ) % 3;
		int32_t v_axis = ( axis + 2 ) % 3;

		for ( int32_t z = 0; z < sz; z++ ) {

			for ( int32_t y = 0; y < sy; y++ ) {

				for ( int32_t x = 0; x < sx; x++ ) {

					int32_t at [ 3 ] = { x, y, z };

					if ( at [ axis ] >= n [ axis ] || at [ u_axis ] < 1 || at [ v_axis ] < 1 || at [ u_axis ] >= n [ u_axis ] || at [ v_axis ] >= n [ v_axis ] )
						continue;

					int32_t next [ 3 ] = { x, y, z };

					next [ axis ]++;

					float d0 = field [ corner_index ( x, y, z ) ];
					float d1 = field [ corner_index ( next [ 0 ], next [ 1 ], next [ 2 ] ) ];

					if ( ( d0 < 0.0f ) == ( d1 < 0.0f ) )
						continue;

					int32_t quad [ 4 ];
					bool complete = true;
					const int32_t offsets [ 4 ] [ 2 ] = { { -1, -1 }, { 0, -1 }, { 0, 0 }, { -1, 0 } };

					for ( int32_t q = 0; q < 4; q++ ) {

						int32_t c [ 3 ] = { x, y, z };

						c [ u_axis ] += offsets [ q ] [ 0 ];
						c [ v_axis ] += offsets [ q ] [ 1 ];
						quad [ q ] = cell_vertex [ cell_index ( c [ 0 ], c [ 1 ], c [ 2 ] ) ];
						complete = complete && quad [ q ] >= 0;

					}

					if ( !complete )
						continue;

					if ( d0 >= 0.0f ) {

						int32_t swap = quad [ 1 ];

						quad [ 1 ] = quad [ 3 ];
						quad [ 3 ] = swap;

					}

					auto gap = [ & ] ( int32_t i, int32_t j ) {

						float s = 0.0f;

						for ( int32_t k = 0; k < 3; k++ ) {

							float d = positions [ static_cast < size_t > ( i ) * 3 + static_cast < size_t > ( k ) ] - positions [ static_cast < size_t > ( j ) * 3 + static_cast < size_t > ( k ) ];

							s += d * d;

						}

						return s;

					};

					if ( gap ( quad [ 0 ], quad [ 2 ] ) <= gap ( quad [ 1 ], quad [ 3 ] ) ) {

						const int32_t order [ 6 ] = { quad [ 0 ], quad [ 1 ], quad [ 2 ], quad [ 0 ], quad [ 2 ], quad [ 3 ] };

						for ( int32_t value : order )
							triangles.push ( static_cast < uint32_t > ( value ) );

					} else {

						const int32_t order [ 6 ] = { quad [ 0 ], quad [ 1 ], quad [ 3 ], quad [ 1 ], quad [ 2 ], quad [ 3 ] };

						for ( int32_t value : order )
							triangles.push ( static_cast < uint32_t > ( value ) );

					}

				}

			}

		}

	}

	int32_t vertex_count = positions.count ( ) / 3;

	if ( !vertex_count || triangles.empty ( ) ) {

		problem = base::text ( L"the shapes enclose no surface" );

		return false;

	}

	auto gradient = [ & ] ( const float* p, float* g ) {

		float h = cell * 0.25f;

		for ( int32_t k = 0; k < 3; k++ ) {

			float plus [ 3 ] = { p [ 0 ], p [ 1 ], p [ 2 ] };
			float minus [ 3 ] = { p [ 0 ], p [ 1 ], p [ 2 ] };

			plus [ k ] += h;
			minus [ k ] -= h;
			g [ k ] = ( body_distance ( shapes, options, plus ) - body_distance ( shapes, options, minus ) ) / ( 2.0f * h );

		}

	};

	auto project = [ & ] ( float* p ) {

		for ( int32_t step = 0; step < 3; step++ ) {

			float d = body_distance ( shapes, options, p );
			float g [ 3 ];

			gradient ( p, g );

			float length_squared = g [ 0 ] * g [ 0 ] + g [ 1 ] * g [ 1 ] + g [ 2 ] * g [ 2 ];

			if ( length_squared < 1e-8f )
				break;

			for ( int32_t k = 0; k < 3; k++ )
				p [ k ] -= d * g [ k ] / length_squared;

		}

	};

	for ( int32_t v = 0; v < vertex_count; v++ )
		project ( positions.data ( ) + static_cast < size_t > ( v ) * 3 );

	if ( options.smooth > 0 ) {

		base::list < float > sums;
		base::list < int32_t > counts;

		for ( int32_t pass = 0; pass < options.smooth; pass++ ) {

			sums.fill ( static_cast < size_t > ( vertex_count ) * 3, 0.0f );
			counts.fill ( static_cast < size_t > ( vertex_count ), 0 );

			for ( int32_t t = 0; t + 2 < triangles.count ( ); t += 3 ) {

				for ( int32_t c = 0; c < 3; c++ ) {

					uint32_t self = triangles [ static_cast < size_t > ( t + c ) ];
					uint32_t other = triangles [ static_cast < size_t > ( t + ( c + 1 ) % 3 ) ];

					for ( int32_t k = 0; k < 3; k++ ) {

						sums [ static_cast < size_t > ( self ) * 3 + static_cast < size_t > ( k ) ] += positions [ static_cast < size_t > ( other ) * 3 + static_cast < size_t > ( k ) ];
						sums [ static_cast < size_t > ( other ) * 3 + static_cast < size_t > ( k ) ] += positions [ static_cast < size_t > ( self ) * 3 + static_cast < size_t > ( k ) ];

					}

					counts [ self ]++;
					counts [ other ]++;

				}

			}

			for ( int32_t v = 0; v < vertex_count; v++ ) {

				size_t at = static_cast < size_t > ( v );

				if ( !counts [ at ] )
					continue;

				for ( int32_t k = 0; k < 3; k++ )
					positions [ at * 3 + static_cast < size_t > ( k ) ] = positions [ at * 3 + static_cast < size_t > ( k ) ] * 0.5f + sums [ at * 3 + static_cast < size_t > ( k ) ] / static_cast < float > ( counts [ at ] ) * 0.5f;

				project ( positions.data ( ) + at * 3 );

			}

		}

	}

	out.positions.resize ( static_cast < size_t > ( vertex_count ) * 3 );
	out.normals.resize ( static_cast < size_t > ( vertex_count ) * 3 );
	out.uvs.fill ( static_cast < size_t > ( vertex_count ) * 2, 0.0f );
	out.joints.fill ( static_cast < size_t > ( vertex_count ) * 4, 0 );
	out.weights.fill ( static_cast < size_t > ( vertex_count ) * 4, 0.0f );

	int32_t bone_count = bones.count ( );
	base::list < float > bone_weight;

	bone_weight.resize ( static_cast < size_t > ( bone_count ) );

	for ( int32_t v = 0; v < vertex_count; v++ ) {

		size_t at = static_cast < size_t > ( v );
		const float* p = positions.data ( ) + at * 3;
		float g [ 3 ];

		gradient ( p, g );

		math::vec3 normal = math::normalize ( math::vec3 ( g [ 0 ], g [ 1 ], g [ 2 ] ) );

		for ( int32_t k = 0; k < 3; k++ )
			out.positions [ at * 3 + static_cast < size_t > ( k ) ] = p [ k ];

		out.normals [ at * 3 ] = normal.x;
		out.normals [ at * 3 + 1 ] = normal.y;
		out.normals [ at * 3 + 2 ] = normal.z;
		report.worst_surface = base::max ( report.worst_surface, math::abs ( body_distance ( shapes, options, p ) ) );

		float nearest = 1e30f;

		for ( const body_shape& shape : shapes )
			if ( !shape.cut && shape.bone >= 0 )
				nearest = base::min ( nearest, body_shape_distance ( shape, p ) );

		for ( int32_t b = 0; b < bone_count; b++ )
			bone_weight [ static_cast < size_t > ( b ) ] = 0.0f;

		for ( const body_shape& shape : shapes ) {

			if ( shape.cut || shape.bone < 0 || shape.bone >= bone_count )
				continue;

			float d = body_shape_distance ( shape, p ) - nearest;
			float w = math::exp ( -d / options.falloff );

			bone_weight [ static_cast < size_t > ( shape.bone ) ] = base::max ( bone_weight [ static_cast < size_t > ( shape.bone ) ], w );

		}

		int32_t picked [ 4 ] = { -1, -1, -1, -1 };
		float values [ 4 ] = { };

		for ( int32_t b = 0; b < bone_count; b++ ) {

			float w = bone_weight [ static_cast < size_t > ( b ) ];

			for ( int32_t slot = 0; slot < 4; slot++ ) {

				if ( w <= values [ slot ] )
					continue;

				for ( int32_t move = 3; move > slot; move-- ) {

					values [ move ] = values [ move - 1 ];
					picked [ move ] = picked [ move - 1 ];

				}

				values [ slot ] = w;
				picked [ slot ] = b;

				break;

			}

		}

		float total = 0.0f;

		for ( int32_t slot = 0; slot < 4; slot++ ) {

			if ( values [ slot ] < values [ 0 ] * 0.04f ) {

				values [ slot ] = 0.0f;
				picked [ slot ] = picked [ 0 ];

			}

			total += values [ slot ];

		}

		for ( int32_t slot = 0; slot < 4; slot++ ) {

			out.joints [ at * 4 + static_cast < size_t > ( slot ) ] = base::max ( picked [ slot ], 0 );
			out.weights [ at * 4 + static_cast < size_t > ( slot ) ] = total > 0.0f ? values [ slot ] / total : ( slot == 0 ? 1.0f : 0.0f );

		}

	}

	int32_t agree = 0;

	for ( int32_t t = 0; t + 2 < triangles.count ( ); t += 3 ) {

		const float* a = out.positions.data ( ) + static_cast < size_t > ( triangles [ static_cast < size_t > ( t ) ] ) * 3;
		const float* b = out.positions.data ( ) + static_cast < size_t > ( triangles [ static_cast < size_t > ( t + 1 ) ] ) * 3;
		const float* c = out.positions.data ( ) + static_cast < size_t > ( triangles [ static_cast < size_t > ( t + 2 ) ] ) * 3;
		const float* n = out.normals.data ( ) + static_cast < size_t > ( triangles [ static_cast < size_t > ( t ) ] ) * 3;
		math::vec3 face = math::cross ( math::vec3 ( b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] ), math::vec3 ( c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] ) );

		agree += math::dot ( face, math::vec3 ( n [ 0 ], n [ 1 ], n [ 2 ] ) ) >= 0.0f ? 1 : -1;

	}

	if ( agree < 0 ) {

		for ( int32_t t = 0; t + 2 < triangles.count ( ); t += 3 ) {

			uint32_t swap = triangles [ static_cast < size_t > ( t + 1 ) ];

			triangles [ static_cast < size_t > ( t + 1 ) ] = triangles [ static_cast < size_t > ( t + 2 ) ];
			triangles [ static_cast < size_t > ( t + 2 ) ] = swap;

		}

	}

	out.triangles = static_cast < base::list < uint32_t >&& > ( triangles );

	for ( const body_bone& bone : bones ) {

		out.bone_names.push ( base::text ( bone.name.get ( ) ) );
		out.bone_parents.push ( bone.parent );

		for ( int32_t k = 0; k < 3; k++ )
			out.bone_positions.push ( bone.position [ k ] );

	}

	report.shapes = shapes.count ( );
	report.cells = static_cast < int32_t > ( total_cells );
	report.vertices = vertex_count;
	report.triangles = out.triangles.count ( ) / 3;
	report.bones = bone_count;

	return true;

}