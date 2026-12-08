#include "assets/paint/paint.h"
#include "render/trace/bvh/bvh.h"
#include "render/trace/shade/shade.h"
#include "platform/threads/threads.h"
#include "base/math/math.h"
#include "base/utility/utility.h"
#include "base/strings/strings.h"
#include "base/random/random.h"
#include "base/writer/writer.h"

bool assets::build_paint_canvas ( const paint_surface& surface, int32_t size, paint_canvas& out ) {

	if ( size < 16 || size > paint_size_limit || surface.triangles.count ( ) < 3 )
		return false;

	size_t texels = static_cast < size_t > ( size ) * static_cast < size_t > ( size );

	out.size = size;
	out.color.fill ( texels * 3, 1.0f );
	out.position.fill ( texels * 3, 0.0f );
	out.normal.fill ( texels * 3, 0.0f );
	out.bone.fill ( texels, -1 );
	out.covered.fill ( texels, 0 );
	out.mask.fill ( texels, 1.0f );
	out.texels = 0;

	int32_t vertices = surface.positions.count ( ) / 3;
	float scale = static_cast < float > ( size );

	for ( int32_t t = 0; t + 2 < surface.triangles.count ( ); t += 3 ) {

		uint32_t corner [ 3 ] = { surface.triangles [ static_cast < size_t > ( t ) ], surface.triangles [ static_cast < size_t > ( t + 1 ) ], surface.triangles [ static_cast < size_t > ( t + 2 ) ] };

		if ( corner [ 0 ] >= static_cast < uint32_t > ( vertices ) || corner [ 1 ] >= static_cast < uint32_t > ( vertices ) || corner [ 2 ] >= static_cast < uint32_t > ( vertices ) )
			continue;

		float u [ 3 ];
		float v [ 3 ];

		for ( int32_t c = 0; c < 3; c++ ) {

			u [ c ] = surface.uvs [ static_cast < size_t > ( corner [ c ] ) * 2 ] * scale;
			v [ c ] = surface.uvs [ static_cast < size_t > ( corner [ c ] ) * 2 + 1 ] * scale;

		}

		float area = ( u [ 1 ] - u [ 0 ] ) * ( v [ 2 ] - v [ 0 ] ) - ( u [ 2 ] - u [ 0 ] ) * ( v [ 1 ] - v [ 0 ] );

		if ( math::abs ( area ) < 1e-9f )
			continue;

		int32_t x0 = base::max ( math::floor_int ( base::min ( u [ 0 ], base::min ( u [ 1 ], u [ 2 ] ) ) ), 0 );
		int32_t x1 = base::min ( math::floor_int ( base::max ( u [ 0 ], base::max ( u [ 1 ], u [ 2 ] ) ) ) + 1, size - 1 );
		int32_t y0 = base::max ( math::floor_int ( base::min ( v [ 0 ], base::min ( v [ 1 ], v [ 2 ] ) ) ), 0 );
		int32_t y1 = base::min ( math::floor_int ( base::max ( v [ 0 ], base::max ( v [ 1 ], v [ 2 ] ) ) ) + 1, size - 1 );

		for ( int32_t y = y0; y <= y1; y++ ) {

			for ( int32_t x = x0; x <= x1; x++ ) {

				float px = static_cast < float > ( x ) + 0.5f;
				float py = static_cast < float > ( y ) + 0.5f;
				float w0 = ( ( u [ 1 ] - px ) * ( v [ 2 ] - py ) - ( u [ 2 ] - px ) * ( v [ 1 ] - py ) ) / area;
				float w1 = ( ( u [ 2 ] - px ) * ( v [ 0 ] - py ) - ( u [ 0 ] - px ) * ( v [ 2 ] - py ) ) / area;
				float w2 = 1.0f - w0 - w1;

				if ( w0 < -1e-4f || w1 < -1e-4f || w2 < -1e-4f )
					continue;

				size_t at = static_cast < size_t > ( y ) * static_cast < size_t > ( size ) + static_cast < size_t > ( x );
				float weights [ 3 ] = { w0, w1, w2 };
				float nx = 0.0f;
				float ny = 0.0f;
				float nz = 0.0f;
				int32_t strongest = 0;

				for ( int32_t k = 0; k < 3; k++ ) {

					float p = 0.0f;

					for ( int32_t c = 0; c < 3; c++ )
						p += surface.positions [ static_cast < size_t > ( corner [ c ] ) * 3 + static_cast < size_t > ( k ) ] * weights [ c ];

					out.position [ at * 3 + static_cast < size_t > ( k ) ] = p;

				}

				for ( int32_t c = 0; c < 3; c++ ) {

					nx += surface.normals [ static_cast < size_t > ( corner [ c ] ) * 3 ] * weights [ c ];
					ny += surface.normals [ static_cast < size_t > ( corner [ c ] ) * 3 + 1 ] * weights [ c ];
					nz += surface.normals [ static_cast < size_t > ( corner [ c ] ) * 3 + 2 ] * weights [ c ];

					if ( weights [ c ] > weights [ strongest ] )
						strongest = c;

				}

				math::vec3 n = math::normalize ( math::vec3 ( nx, ny, nz ) );

				out.normal [ at * 3 ] = n.x;
				out.normal [ at * 3 + 1 ] = n.y;
				out.normal [ at * 3 + 2 ] = n.z;
				out.bone [ at ] = corner [ strongest ] < static_cast < uint32_t > ( surface.bones.count ( ) ) ? surface.bones [ corner [ strongest ] ] : -1;

				if ( !out.covered [ at ] )
					out.texels++;

				out.covered [ at ] = 1;

			}

		}

	}

	base::list < uint8_t > next;

	for ( int32_t pass = 0; pass < paint_dilate_passes; pass++ ) {

		next = out.covered;

		for ( int32_t y = 0; y < size; y++ ) {

			for ( int32_t x = 0; x < size; x++ ) {

				size_t at = static_cast < size_t > ( y ) * static_cast < size_t > ( size ) + static_cast < size_t > ( x );

				if ( out.covered [ at ] )
					continue;

				const int32_t steps [ 8 ] [ 2 ] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 }, { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 } };

				for ( const int32_t* step : steps ) {

					int32_t sx = x + step [ 0 ];
					int32_t sy = y + step [ 1 ];

					if ( sx < 0 || sy < 0 || sx >= size || sy >= size )
						continue;

					size_t from = static_cast < size_t > ( sy ) * static_cast < size_t > ( size ) + static_cast < size_t > ( sx );

					if ( !out.covered [ from ] )
						continue;

					for ( int32_t k = 0; k < 3; k++ ) {

						out.position [ at * 3 + static_cast < size_t > ( k ) ] = out.position [ from * 3 + static_cast < size_t > ( k ) ];
						out.normal [ at * 3 + static_cast < size_t > ( k ) ] = out.normal [ from * 3 + static_cast < size_t > ( k ) ];

					}

					out.bone [ at ] = out.bone [ from ];
					next [ at ] = 2;

					break;

				}

			}

		}

		out.covered.swap ( next );

	}

	return out.texels > 0;

}

void assets::set_paint_base ( paint_canvas& canvas, const uint8_t* rgba, int32_t width, int32_t height ) {

	size_t texels = static_cast < size_t > ( canvas.size ) * static_cast < size_t > ( canvas.size );

	canvas.base.fill ( texels * 3, 1.0f );

	if ( !rgba || width < 1 || height < 1 )
		return;

	render::trace_scene holder;
	int32_t index = render::add_trace_texture ( holder, rgba, width, height );

	if ( index < 0 )
		return;

	const render::trace_texture& texture = holder.textures [ static_cast < size_t > ( index ) ];

	for ( int32_t y = 0; y < canvas.size; y++ ) {

		for ( int32_t x = 0; x < canvas.size; x++ ) {

			float sample [ 4 ];
			size_t at = static_cast < size_t > ( y ) * static_cast < size_t > ( canvas.size ) + static_cast < size_t > ( x );

			render::sample_trace_texture ( texture, ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( canvas.size ), ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( canvas.size ), sample );

			for ( int32_t k = 0; k < 3; k++ )
				canvas.base [ at * 3 + static_cast < size_t > ( k ) ] = sample [ k ];

		}

	}

}

int32_t assets::paint_bone_index ( const base::list < paint_bone >& bones, const wchar_t* name ) {

	for ( int32_t i = 0; name && i < bones.count ( ); i++ )
		if ( !base::compare_folded ( bones [ static_cast < size_t > ( i ) ].name.get ( ), name ) )
			return i;

	return -1;

}

bool assets::paint_bone_matches ( const base::list < paint_bone >& bones, int32_t bone, const wchar_t* pattern, bool descendants ) {

	if ( bone < 0 || bone >= bones.count ( ) || !pattern )
		return false;

	int32_t length = base::text_length ( pattern );
	bool prefix = length > 0 && pattern [ length - 1 ] == L'*';

	for ( int32_t walk = bone; walk >= 0; walk = bones [ static_cast < size_t > ( walk ) ].parent ) {

		const wchar_t* name = bones [ static_cast < size_t > ( walk ) ].name.get ( );
		bool same = true;

		if ( prefix ) {

			for ( int32_t i = 0; i < length - 1 && same; i++ ) {

				wchar_t a = name [ i ];
				wchar_t b = pattern [ i ];

				if ( !a )
					same = false;
				else
					same = ( a | 0x20 ) == ( b | 0x20 ) || a == b;

			}

		} else
			same = !base::compare_folded ( name, pattern );

		if ( same )
			return true;

		if ( !descendants )
			return false;

	}

	return false;

}

float assets::paint_noise ( float x, float y, float z ) {

	int32_t xi = math::floor_int ( x );
	int32_t yi = math::floor_int ( y );
	int32_t zi = math::floor_int ( z );
	float fx = x - static_cast < float > ( xi );
	float fy = y - static_cast < float > ( yi );
	float fz = z - static_cast < float > ( zi );

	auto hash = [ ] ( int32_t a, int32_t b, int32_t c ) {

		uint32_t h = static_cast < uint32_t > ( a ) * 73856093u ^ static_cast < uint32_t > ( b ) * 19349663u ^ static_cast < uint32_t > ( c ) * 83492791u;

		h ^= h >> 13;
		h *= 0x5bd1e995u;
		h ^= h >> 15;

		return static_cast < float > ( h & 0xFFFFFF ) / 16777215.0f;

	};

	float sx = fx * fx * ( 3.0f - 2.0f * fx );
	float sy = fy * fy * ( 3.0f - 2.0f * fy );
	float sz = fz * fz * ( 3.0f - 2.0f * fz );
	float c00 = math::lerp ( hash ( xi, yi, zi ), hash ( xi + 1, yi, zi ), sx );
	float c10 = math::lerp ( hash ( xi, yi + 1, zi ), hash ( xi + 1, yi + 1, zi ), sx );
	float c01 = math::lerp ( hash ( xi, yi, zi + 1 ), hash ( xi + 1, yi, zi + 1 ), sx );
	float c11 = math::lerp ( hash ( xi, yi + 1, zi + 1 ), hash ( xi + 1, yi + 1, zi + 1 ), sx );

	return math::lerp ( math::lerp ( c00, c10, sy ), math::lerp ( c01, c11, sy ), sz );

}

float assets::paint_fbm ( const float* p, float scale, int32_t octaves ) {

	float total = 0.0f;
	float amplitude = 0.5f;
	float frequency = 1.0f / base::max ( scale, 1e-3f );
	float norm = 0.0f;

	for ( int32_t o = 0; o < octaves; o++ ) {

		total += paint_noise ( p [ 0 ] * frequency + static_cast < float > ( o ) * 17.3f, p [ 1 ] * frequency, p [ 2 ] * frequency ) * amplitude;
		norm += amplitude;
		amplitude *= 0.5f;
		frequency *= 2.03f;

	}

	return norm > 0.0f ? total / norm : 0.0f;

}

float assets::paint_pattern ( const wchar_t* kind, const float* p, const float* n, float scale, float width ) {

	scale = base::max ( scale, 1e-3f );

	float ax = math::abs ( n [ 0 ] );
	float ay = math::abs ( n [ 1 ] );
	float az = math::abs ( n [ 2 ] );
	float u = 0.0f;
	float v = 0.0f;

	if ( ax >= ay && ax >= az ) {

		u = p [ 1 ];
		v = p [ 2 ];

	} else if ( ay >= az ) {

		u = p [ 0 ];
		v = p [ 2 ];

	} else {

		u = p [ 0 ];
		v = p [ 1 ];

	}

	u /= scale;
	v /= scale;

	auto line = [ & ] ( float distance ) {

		return 1.0f - math::smoothstep ( width * 0.5f, width * 0.5f + 0.04f, distance );

	};

	if ( base::same_text ( kind, L"stripes" ) ) {

		float t = p [ 2 ] / scale;

		return line ( math::abs ( t - math::round ( t ) ) );

	}

	if ( base::same_text ( kind, L"diagonal" ) ) {

		float t = ( p [ 0 ] + p [ 1 ] + p [ 2 ] ) / scale;

		return line ( math::abs ( t - math::round ( t ) ) );

	}

	if ( base::same_text ( kind, L"chevron" ) ) {

		float t = ( math::abs ( u - math::round ( u ) ) + v ) ;

		return line ( math::abs ( t - math::round ( t ) ) );

	}

	if ( base::same_text ( kind, L"dots" ) ) {

		float du = u - math::round ( u );
		float dv = v - math::round ( v );

		return 1.0f - math::smoothstep ( width * 0.5f, width * 0.5f + 0.04f, math::sqrt ( du * du + dv * dv ) );

	}

	if ( base::same_text ( kind, L"hex" ) ) {

		float qx = u * 1.1547005f;
		float qy = v + qx * 0.5f;
		float cx = math::floor ( qx );
		float cy = math::floor ( qy );
		float best = 1e9f;
		float second = 1e9f;

		for ( int32_t ox = -1; ox <= 2; ox++ ) {

			for ( int32_t oy = -1; oy <= 2; oy++ ) {

				float gx = cx + static_cast < float > ( ox );
				float gy = cy + static_cast < float > ( oy );
				float dx = u - gx * 0.8660254f;
				float dy = v - ( gy - gx * 0.5f );
				float d = math::sqrt ( dx * dx + dy * dy );

				if ( d < best ) {

					second = best;
					best = d;

				} else if ( d < second )
					second = d;

			}

		}

		return line ( ( second - best ) * 0.5f );

	}

	if ( base::same_text ( kind, L"carbon" ) ) {

		float a = u + v;
		float b = u - v;
		float weave = math::sin ( a * 6.2831853f ) * math::sin ( b * 6.2831853f );

		return math::saturate ( 0.5f + weave * 0.5f );

	}

	if ( base::same_text ( kind, L"camo" ) )
		return math::smoothstep ( 0.5f - width * 0.05f, 0.5f + width * 0.05f, paint_fbm ( p, scale, 4 ) );

	return paint_fbm ( p, scale, 5 );

}

uint32_t assets::paint_ao_worker ( void* argument ) {

	paint_ao_rows ( *static_cast < paint_job* > ( argument ) );

	return 0;

}

void assets::paint_ao_rows ( paint_job& job ) {

	paint_canvas& canvas = *job.canvas;
	int32_t size = canvas.size;

	for ( ;; ) {

		long y = __atomic_fetch_add ( &job.next_row, 1, __ATOMIC_RELAXED );

		if ( y >= size )
			break;

		base::random random;

		random.seed ( static_cast < uint64_t > ( y ) * 0x9E3779B97F4A7C15ull + 7 );

		for ( int32_t x = 0; x < size; x++ ) {

			size_t at = static_cast < size_t > ( y ) * static_cast < size_t > ( size ) + static_cast < size_t > ( x );

			if ( !canvas.covered [ at ] ) {

				( *job.out ) [ at ] = 1.0f;

				continue;

			}

			math::vec3 n ( canvas.normal [ at * 3 ], canvas.normal [ at * 3 + 1 ], canvas.normal [ at * 3 + 2 ] );
			math::vec3 helper = math::abs ( n.z ) < 0.999f ? math::vec3 ( 0.0f, 0.0f, 1.0f ) : math::vec3 ( 1.0f, 0.0f, 0.0f );
			math::vec3 tangent = math::normalize ( math::cross ( helper, n ) );
			math::vec3 bitangent = math::cross ( n, tangent );
			int32_t hits = 0;

			for ( int32_t r = 0; r < job.rays; r++ ) {

				float u1 = ( static_cast < float > ( r ) + random.unit ( ) ) / static_cast < float > ( job.rays );
				float u2 = random.unit ( );
				float radius = math::sqrt ( u1 );
				float sine = 0.0f;
				float cosine = 1.0f;

				math::sin_cos ( 6.2831853f * u2, sine, cosine );

				math::vec3 d = tangent * ( radius * cosine ) + bitangent * ( radius * sine ) + n * math::sqrt ( base::max ( 1.0f - u1, 0.0f ) );
				render::trace_ray ray;

				for ( int32_t k = 0; k < 3; k++ )
					ray.origin [ k ] = canvas.position [ at * 3 + static_cast < size_t > ( k ) ] + canvas.normal [ at * 3 + static_cast < size_t > ( k ) ] * 0.03f;

				ray.direction [ 0 ] = d.x;
				ray.direction [ 1 ] = d.y;
				ray.direction [ 2 ] = d.z;
				ray.limit = job.reach;
				render::prepare_ray ( ray );
				hits += render::trace_any ( *job.scene, ray ) ? 1 : 0;

			}

			( *job.out ) [ at ] = 1.0f - static_cast < float > ( hits ) / static_cast < float > ( job.rays );

		}

	}

}

void assets::bake_paint_occlusion ( paint_canvas& canvas, const render::trace_scene& scene, int32_t rays, float reach, base::list < float >& out ) {

	size_t texels = static_cast < size_t > ( canvas.size ) * static_cast < size_t > ( canvas.size );
	paint_job job;

	out.fill ( texels, 1.0f );
	job.canvas = &canvas;
	job.scene = &scene;
	job.rays = base::clamp ( rays, 1, 256 );
	job.reach = reach;
	job.out = &out;

	int32_t count = base::clamp ( platform::processors ( ), 1, 64 );
	void* handles [ 64 ] = { };
	int32_t started = 0;

	for ( int32_t i = 1; i < count; i++ ) {

		void* handle = platform::start_thread ( paint_ao_worker, &job );

		if ( handle )
			handles [ started++ ] = handle;

	}

	paint_ao_rows ( job );
	platform::join_threads ( handles, started );

}

bool assets::run_paint_spec ( const wchar_t* text, const base::list < paint_bone >& bones, const render::trace_scene* scene, paint_canvas& canvas, paint_report& report, base::list < base::text >& saves, base::text& problem ) {

	report = paint_report ( );
	saves.clear ( );

	if ( !text || canvas.size < 1 ) {

		problem = base::text ( L"nothing to paint on" );

		return false;

	}

	size_t texels = static_cast < size_t > ( canvas.size ) * static_cast < size_t > ( canvas.size );
	base::list < float > occlusion;
	bool mirror = false;
	int32_t project_axis = -1;
	float project_sign = 1.0f;
	const wchar_t* at = text;
	int32_t line_number = 0;

	canvas.mask.fill ( texels, 1.0f );

	while ( *at ) {

		wchar_t words [ 20 ] [ 260 ] = { };
		int32_t count = 0;
		int32_t length = 0;

		line_number++;

		while ( *at && *at != L'\n' && *at != L'\r' && *at != L'#' ) {

			if ( ( *at == L' ' || *at == L'\t' ) && !( count >= 1 && base::same_text ( words [ 0 ], L"save" ) ) ) {

				if ( length > 0 && count < 20 ) {

					count++;
					length = 0;

				}

			} else if ( count < 20 && length < 259 )
				words [ count ] [ length++ ] = *at;

			at++;

		}

		if ( length > 0 && count < 20 )
			count++;

		while ( *at && *at != L'\n' )
			at++;

		if ( *at == L'\n' )
			at++;

		if ( !count )
			continue;

		auto number = [ & ] ( int32_t index, double fallback ) {

			double value = fallback;

			if ( index >= count || !base::parse_real ( words [ index ], value ) )
				value = fallback;

			return static_cast < float > ( value );

		};

		auto fail = [ & ] ( const wchar_t* why ) {

			problem = base::text ( base::writer ( ).add ( L"line " ).number ( line_number ).add ( L": " ).add ( why ).text ( ) );

			return false;

		};

		const wchar_t* op = words [ 0 ];

		if ( base::same_text ( op, L"size" ) )
			continue;

		if ( base::same_text ( op, L"save" ) ) {

			if ( count > 1 )
				saves.push ( base::text ( words [ 1 ] ) );

			continue;

		}

		if ( base::same_text ( op, L"mirror" ) ) {

			mirror = count < 2 || !base::same_text ( words [ 1 ], L"off" );

			continue;

		}

		if ( base::same_text ( op, L"relief" ) && count >= 3 ) {

			if ( canvas.height.count ( ) != static_cast < int32_t > ( texels ) )
				canvas.height.fill ( texels, 0.0f );

			const wchar_t* how = words [ 1 ];
			bool patterned = base::same_text ( how, L"pattern" );
			bool noisy = base::same_text ( how, L"noise" );
			bool groove = base::same_text ( how, L"groove" );
			float depth = patterned ? number ( 5, 0.02 ) : ( noisy ? number ( 3, 0.02 ) : number ( 2, 0.05 ) );
			float scale = patterned || noisy ? number ( patterned ? 3 : 2, 1.0 ) : 1.0f;
			float width = patterned ? number ( 4, 0.1 ) : 0.1f;

			report.ops++;

			for ( size_t i = 0; i < texels; i++ ) {

				float m = canvas.mask [ i ];

				if ( !canvas.covered [ i ] || ( m <= 0.0f && !groove ) )
					continue;

				const float* p = canvas.position.data ( ) + i * 3;
				const float* n = canvas.normal.data ( ) + i * 3;
				float value = 0.0f;

				if ( patterned )
					value = paint_pattern ( words [ 2 ], p, n, scale, width ) * m;
				else if ( noisy )
					value = ( paint_fbm ( p, scale, 4 ) - 0.5f ) * 2.0f * m;
				else if ( groove )
					value = -4.0f * m * ( 1.0f - m );
				else
					value = m;

				canvas.height [ i ] += value * depth;

			}

			continue;

		}

		if ( base::same_text ( op, L"project" ) ) {

			const wchar_t* way = count > 1 ? words [ 1 ] : L"off";
			bool negative = way [ 0 ] == L'-';
			wchar_t letter = negative ? way [ 1 ] : way [ 0 ];

			project_axis = letter == L'x' ? 0 : ( letter == L'y' ? 1 : ( letter == L'z' ? 2 : -1 ) );
			project_sign = negative ? -1.0f : 1.0f;

			continue;

		}

		if ( base::same_text ( op, L"occlusion" ) || base::same_text ( op, L"grime" ) ) {

			if ( !scene )
				return fail ( L"no geometry to bake occlusion against" );

			if ( occlusion.empty ( ) )
				bake_paint_occlusion ( canvas, *scene, static_cast < int32_t > ( number ( base::same_text ( op, L"grime" ) ? 4 : 2, 24.0 ) ), number ( base::same_text ( op, L"grime" ) ? 5 : 3, 6.0 ), occlusion );

		}

		bool mask_op = base::same_text ( op, L"mask" );
		int32_t shift = mask_op ? 1 : 0;
		const wchar_t* kind = mask_op ? ( count > 1 ? words [ 1 ] : L"" ) : op;
		int32_t mode = 0;

		if ( mask_op && ( base::same_text ( kind, L"add" ) || base::same_text ( kind, L"cut" ) || base::same_text ( kind, L"and" ) ) ) {

			mode = base::same_text ( kind, L"add" ) ? 1 : ( base::same_text ( kind, L"cut" ) ? 2 : 3 );
			shift = 2;
			kind = count > 2 ? words [ 2 ] : L"";

		}

		if ( mask_op && base::same_text ( kind, L"none" ) ) {

			canvas.mask.fill ( texels, 1.0f );

			continue;

		}

		if ( mask_op && base::same_text ( kind, L"invert" ) ) {

			for ( float& value : canvas.mask )
				value = 1.0f - value;

			continue;

		}

		float color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		int32_t first = shift + 1;

		if ( !mask_op && !base::same_text ( op, L"occlusion" ) && !base::same_text ( op, L"base" ) ) {

			if ( base::same_text ( op, L"pattern" ) )
				first = 3;
			else
				first = 2;

			uint64_t hex = 0;
			const wchar_t* code = words [ first - 1 ];

			if ( !base::parse_hex ( code, hex ) )
				return fail ( L"expected a colour as rrggbb" );

			for ( int32_t k = 0; k < 3; k++ )
				color [ k ] = render::srgb_to_linear ( static_cast < float > ( ( hex >> ( 16 - k * 8 ) ) & 0xFF ) / 255.0f );

		}

		auto point = [ & ] ( int32_t index, float* out, bool flip ) {

			const wchar_t* name = words [ index ];
			int32_t bone = paint_bone_index ( bones, name );

			if ( flip && bone >= 0 ) {

				base::writer other;
				int32_t name_length = base::text_length ( name );
				wchar_t side = name_length >= 2 ? name [ name_length - 1 ] : 0;

				if ( name_length >= 2 && name [ name_length - 2 ] == L'_' && ( side == L'L' || side == L'R' || side == L'l' || side == L'r' ) ) {

					for ( int32_t i = 0; i + 1 < name_length; i++ )
						other.add ( name [ i ] );

					other.add ( side == L'l' ? L'r' : ( side == L'r' ? L'l' : ( side == L'L' ? L'R' : L'L' ) ) );

					int32_t twin = paint_bone_index ( bones, other.text ( ) );

					if ( twin >= 0 )
						bone = twin;

				}

			}

			for ( int32_t k = 0; k < 3; k++ )
				out [ k ] = ( bone >= 0 ? bones [ static_cast < size_t > ( bone ) ].position [ k ] : 0.0f ) + number ( index + 1 + k, 0.0 ) * ( flip && k == 1 ? -1.0f : 1.0f );

			if ( flip && bone < 0 )
				out [ 1 ] = -out [ 1 ];

			return bone >= 0 || base::same_text ( name, L"model" );

		};

		float opacity = 1.0f;
		int32_t shape_kind = 0;
		float a [ 2 ] [ 3 ] = { };
		float b [ 2 ] [ 3 ] = { };
		float half [ 3 ] = { };
		float radius = 0.0f;
		float soft = 0.12f;
		float low = 0.0f;
		float high = 0.0f;
		int32_t axis = 2;
		const wchar_t* pattern = L"";
		float scale = 1.0f;
		float width = 0.1f;
		float strength = 1.0f;

		if ( base::same_text ( kind, L"fill" ) ) {

			shape_kind = 0;
			opacity = number ( first, 1.0 );

		} else if ( base::same_text ( kind, L"bone" ) ) {

			shape_kind = 1;

			if ( count <= first )
				return fail ( L"name at least one bone" );

		} else if ( base::same_text ( kind, L"sphere" ) ) {

			shape_kind = 2;

			if ( !point ( first, a [ 0 ], false ) )
				return fail ( L"unknown bone" );

			point ( first, a [ 1 ], true );
			radius = number ( first + 4, 1.0 );
			soft = number ( first + 5, 0.12 );
			opacity = number ( first + 6, 1.0 );

		} else if ( base::same_text ( kind, L"box" ) ) {

			shape_kind = 3;

			if ( !point ( first, a [ 0 ], false ) )
				return fail ( L"unknown bone" );

			point ( first, a [ 1 ], true );

			for ( int32_t k = 0; k < 3; k++ )
				half [ k ] = number ( first + 4 + k, 1.0 );

			soft = number ( first + 7, 0.12 );
			opacity = number ( first + 8, 1.0 );

		} else if ( base::same_text ( kind, L"capsule" ) ) {

			shape_kind = 4;

			if ( !point ( first, a [ 0 ], false ) || !point ( first + 4, b [ 0 ], false ) )
				return fail ( L"unknown bone" );

			point ( first, a [ 1 ], true );
			point ( first + 4, b [ 1 ], true );
			radius = number ( first + 8, 0.5 );
			soft = number ( first + 9, 0.12 );
			opacity = number ( first + 10, 1.0 );

		} else if ( base::same_text ( kind, L"band" ) ) {

			shape_kind = 5;
			axis = words [ first ] [ 0 ] == L'x' ? 0 : ( words [ first ] [ 0 ] == L'y' ? 1 : 2 );
			low = number ( first + 1, 0.0 );
			high = number ( first + 2, 0.0 );
			soft = number ( first + 3, 0.12 );
			opacity = number ( first + 4, 1.0 );

		} else if ( base::same_text ( kind, L"plane" ) ) {

			shape_kind = 6;

			if ( !point ( first, a [ 0 ], false ) )
				return fail ( L"unknown bone" );

			point ( first, a [ 1 ], true );

			for ( int32_t k = 0; k < 3; k++ )
				half [ k ] = number ( first + 4 + k, k == 2 ? 1.0 : 0.0 );

			soft = number ( first + 7, 0.12 );
			opacity = number ( first + 8, 1.0 );

		} else if ( base::same_text ( kind, L"pattern" ) ) {

			shape_kind = 7;
			pattern = count > shift + 1 ? words [ shift + 1 ] : L"noise";
			scale = number ( first, 1.0 );
			width = number ( first + 1, 0.1 );
			opacity = number ( first + 2, 1.0 );

		} else if ( base::same_text ( kind, L"grime" ) ) {

			shape_kind = 8;
			strength = number ( first, 0.6 );
			scale = number ( first + 1, 2.0 );

		} else if ( base::same_text ( kind, L"occlusion" ) ) {

			shape_kind = 9;
			strength = number ( 1, 0.7 );

		} else if ( base::same_text ( kind, L"base" ) ) {

			shape_kind = 10;
			opacity = number ( 1, 1.0 );

		} else if ( base::same_text ( kind, L"tint" ) ) {

			shape_kind = 11;
			strength = number ( 2, 1.0 );
			opacity = number ( 3, 1.0 );

		} else
			return fail ( L"unknown operation" );

		report.ops++;

		if ( ( shape_kind == 10 || shape_kind == 11 ) && canvas.base.count ( ) != static_cast < int32_t > ( texels * 3 ) )
			canvas.base.fill ( texels * 3, 1.0f );

		float mean = 0.5f;

		if ( shape_kind == 11 ) {

			double sum = 0.0;
			double weight = 0.0;

			for ( size_t i = 0; i < texels; i++ ) {

				if ( !canvas.covered [ i ] || canvas.mask [ i ] <= 0.0f )
					continue;

				sum += static_cast < double > ( render::lobe_luminance ( canvas.base.data ( ) + i * 3 ) * canvas.mask [ i ] );
				weight += static_cast < double > ( canvas.mask [ i ] );

			}

			mean = weight > 0.0 ? base::max ( static_cast < float > ( sum / weight ), 1e-3f ) : 0.5f;

		}

		for ( size_t i = 0; i < texels; i++ ) {

			if ( !canvas.covered [ i ] )
				continue;

			const float* n = canvas.normal.data ( ) + i * 3;
			float coverage = 0.0f;
			bool projected = project_axis >= 0 && shape_kind >= 2 && shape_kind <= 4;
			float facing = 1.0f;

			if ( projected ) {

				facing = math::smoothstep ( 0.05f, 0.3f, n [ project_axis ] * project_sign );

				if ( facing <= 0.0f && !mask_op )
					continue;

			}

			for ( int32_t side = 0; side < ( mirror ? 2 : 1 ); side++ ) {

				float c = 0.0f;
				const float* sa = a [ side ];
				const float* sb = b [ side ];
				float flat [ 3 ] = { canvas.position [ i * 3 ], canvas.position [ i * 3 + 1 ], canvas.position [ i * 3 + 2 ] };
				float flat_b [ 3 ] = { sb [ 0 ], sb [ 1 ], sb [ 2 ] };

				if ( projected ) {

					flat [ project_axis ] = sa [ project_axis ];
					flat_b [ project_axis ] = sa [ project_axis ];
					sb = flat_b;

				}

				const float* p = flat;

				if ( shape_kind == 0 || shape_kind >= 7 )
					c = 1.0f;
				else if ( shape_kind == 1 ) {

					for ( int32_t w = first; w < count && c == 0.0f; w++ ) {

						wchar_t name [ 260 ] = { };
						int32_t name_length = base::text_length ( words [ w ] );
						bool descendants = name_length > 0 && words [ w ] [ name_length - 1 ] == L'+';

						for ( int32_t k = 0; k < name_length - ( descendants ? 1 : 0 ) && k < 259; k++ )
							name [ k ] = words [ w ] [ k ];

						int32_t used = base::text_length ( name );

						if ( side == 1 && used >= 2 && name [ used - 2 ] == L'_' ) {

							wchar_t& letter = name [ used - 1 ];

							letter = letter == L'L' ? L'R' : ( letter == L'R' ? L'L' : ( letter == L'l' ? L'r' : ( letter == L'r' ? L'l' : letter ) ) );

						}

						if ( paint_bone_matches ( bones, canvas.bone [ i ], name, descendants ) )
							c = 1.0f;

					}

				} else if ( shape_kind == 2 ) {

					float d = math::sqrt ( ( p [ 0 ] - sa [ 0 ] ) * ( p [ 0 ] - sa [ 0 ] ) + ( p [ 1 ] - sa [ 1 ] ) * ( p [ 1 ] - sa [ 1 ] ) + ( p [ 2 ] - sa [ 2 ] ) * ( p [ 2 ] - sa [ 2 ] ) ) - radius;

					c = 1.0f - math::smoothstep ( -soft, soft, d );

				} else if ( shape_kind == 3 ) {

					float outside = 0.0f;
					float inside = -1e30f;

					for ( int32_t k = 0; k < 3; k++ ) {

						float q = math::abs ( p [ k ] - sa [ k ] ) - half [ k ];

						outside += base::max ( q, 0.0f ) * base::max ( q, 0.0f );
						inside = base::max ( inside, q );

					}

					c = 1.0f - math::smoothstep ( -soft, soft, math::sqrt ( outside ) + base::min ( inside, 0.0f ) );

				} else if ( shape_kind == 4 ) {

					math::vec3 pa ( p [ 0 ] - sa [ 0 ], p [ 1 ] - sa [ 1 ], p [ 2 ] - sa [ 2 ] );
					math::vec3 ba ( sb [ 0 ] - sa [ 0 ], sb [ 1 ] - sa [ 1 ], sb [ 2 ] - sa [ 2 ] );
					float lengthsq = math::dot ( ba, ba );
					float t = lengthsq > 1e-9f ? math::saturate ( math::dot ( pa, ba ) / lengthsq ) : 0.0f;
					math::vec3 gap = pa - ba * t;

					c = 1.0f - math::smoothstep ( -soft, soft, math::sqrt ( math::dot ( gap, gap ) ) - radius );

				} else if ( shape_kind == 5 ) {

					float value = side == 1 && axis == 1 ? -p [ 1 ] : p [ axis ];

					c = math::smoothstep ( low - soft, low + soft, value ) * ( 1.0f - math::smoothstep ( high - soft, high + soft, value ) );

				} else if ( shape_kind == 6 ) {

					math::vec3 normal = math::normalize ( math::vec3 ( half [ 0 ], side == 1 ? -half [ 1 ] : half [ 1 ], half [ 2 ] ) );
					float d = ( p [ 0 ] - sa [ 0 ] ) * normal.x + ( p [ 1 ] - sa [ 1 ] ) * normal.y + ( p [ 2 ] - sa [ 2 ] ) * normal.z;

					c = math::smoothstep ( -soft, soft, d );

				}

				coverage = base::max ( coverage, c * facing );

			}

			const float* p = canvas.position.data ( ) + i * 3;

			if ( mask_op ) {

				float& m = canvas.mask [ i ];

				if ( mode == 0 )
					m = coverage;
				else if ( mode == 1 )
					m = base::max ( m, coverage );
				else if ( mode == 2 )
					m = m * ( 1.0f - coverage );
				else
					m = m * coverage;

				continue;

			}

			coverage *= canvas.mask [ i ] * opacity;

			if ( shape_kind == 7 )
				coverage *= paint_pattern ( pattern, p, n, scale, width );

			float* out = canvas.color.data ( ) + i * 3;

			if ( shape_kind == 8 ) {

				float ao = occlusion.empty ( ) ? 1.0f : occlusion [ i ];
				float dirt = math::saturate ( ( 1.0f - ao ) * 1.6f + ( paint_fbm ( p, scale, 4 ) - 0.5f ) * 0.9f ) * strength * canvas.mask [ i ];

				for ( int32_t k = 0; k < 3; k++ )
					out [ k ] = math::lerp ( out [ k ], color [ k ], dirt );

				continue;

			}

			if ( shape_kind == 9 ) {

				float ao = occlusion.empty ( ) ? 1.0f : occlusion [ i ];

				for ( int32_t k = 0; k < 3; k++ )
					out [ k ] *= math::lerp ( 1.0f, ao, strength * canvas.mask [ i ] );

				continue;

			}

			if ( coverage <= 0.0f )
				continue;

			if ( shape_kind == 10 || shape_kind == 11 ) {

				const float* original = canvas.base.data ( ) + i * 3;
				float factor = shape_kind == 11 ? math::pow ( base::max ( render::lobe_luminance ( original ), 1e-4f ) / mean, strength ) : 1.0f;

				for ( int32_t k = 0; k < 3; k++ )
					out [ k ] = math::lerp ( out [ k ], shape_kind == 10 ? original [ k ] : base::min ( color [ k ] * factor, 1.0f ), coverage );

				report.painted++;

				continue;

			}

			report.painted++;

			for ( int32_t k = 0; k < 3; k++ )
				out [ k ] = math::lerp ( out [ k ], color [ k ], coverage );

		}

	}

	report.texels = canvas.texels;

	return true;

}

void assets::paint_canvas_rgba ( const paint_canvas& canvas, base::list < uint8_t >& rgba ) {

	size_t texels = static_cast < size_t > ( canvas.size ) * static_cast < size_t > ( canvas.size );

	rgba.resize ( texels * 4 );

	for ( size_t i = 0; i < texels; i++ ) {

		for ( int32_t k = 0; k < 3; k++ )
			rgba [ i * 4 + static_cast < size_t > ( k ) ] = static_cast < uint8_t > ( base::clamp ( math::round_int ( render::linear_to_srgb ( canvas.color [ i * 3 + static_cast < size_t > ( k ) ] ) * 255.0f ), 0, 255 ) );

		rgba [ i * 4 + 3 ] = 255;

	}

}

bool assets::paint_canvas_normals ( const paint_canvas& canvas, base::list < uint8_t >& rgba ) {

	int32_t size = canvas.size;
	size_t texels = static_cast < size_t > ( size ) * static_cast < size_t > ( size );

	if ( canvas.height.count ( ) != static_cast < int32_t > ( texels ) )
		return false;

	rgba.resize ( texels * 4 );

	auto slope = [ & ] ( size_t at, int32_t dx, int32_t dy, int32_t x, int32_t y ) {

		int32_t ax = base::clamp ( x - dx, 0, size - 1 );
		int32_t ay = base::clamp ( y - dy, 0, size - 1 );
		int32_t bx = base::clamp ( x + dx, 0, size - 1 );
		int32_t by = base::clamp ( y + dy, 0, size - 1 );
		size_t a = static_cast < size_t > ( ay ) * static_cast < size_t > ( size ) + static_cast < size_t > ( ax );
		size_t b = static_cast < size_t > ( by ) * static_cast < size_t > ( size ) + static_cast < size_t > ( bx );

		if ( !canvas.covered [ a ] )
			a = at;

		if ( !canvas.covered [ b ] )
			b = at;

		if ( a == b )
			return 0.0f;

		const float* pa = canvas.position.data ( ) + a * 3;
		const float* pb = canvas.position.data ( ) + b * 3;
		float distance = math::sqrt ( ( pb [ 0 ] - pa [ 0 ] ) * ( pb [ 0 ] - pa [ 0 ] ) + ( pb [ 1 ] - pa [ 1 ] ) * ( pb [ 1 ] - pa [ 1 ] ) + ( pb [ 2 ] - pa [ 2 ] ) * ( pb [ 2 ] - pa [ 2 ] ) );

		return distance > 1e-5f ? ( canvas.height [ b ] - canvas.height [ a ] ) / distance : 0.0f;

	};

	for ( int32_t y = 0; y < size; y++ ) {

		for ( int32_t x = 0; x < size; x++ ) {

			size_t at = static_cast < size_t > ( y ) * static_cast < size_t > ( size ) + static_cast < size_t > ( x );
			float su = canvas.covered [ at ] ? slope ( at, 1, 0, x, y ) : 0.0f;
			float sv = canvas.covered [ at ] ? slope ( at, 0, 1, x, y ) : 0.0f;
			math::vec3 local = math::normalize ( math::vec3 ( -su, sv, 1.0f ) );
			const float values [ 3 ] = { local.x, local.y, local.z };

			for ( int32_t k = 0; k < 3; k++ )
				rgba [ at * 4 + static_cast < size_t > ( k ) ] = static_cast < uint8_t > ( base::clamp ( math::round_int ( ( values [ k ] * 0.5f + 0.5f ) * 255.0f ), 0, 255 ) );

			rgba [ at * 4 + 3 ] = 255;

		}

	}

	return true;

}

void assets::paint_canvas_bgra ( const paint_canvas& canvas, base::list < uint8_t >& bgra ) {

	paint_canvas_rgba ( canvas, bgra );

	for ( size_t i = 0; i + 3 < bgra.size ( ); i += 4 ) {

		uint8_t red = bgra [ i ];

		bgra [ i ] = bgra [ i + 2 ];
		bgra [ i + 2 ] = red;

	}

}