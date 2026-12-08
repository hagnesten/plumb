#include "render/trace/shade/shade.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

bool render::surface_at ( const trace_scene& scene, const trace_settings& settings, const trace_ray& ray, trace_surface& out ) {

	trace_ray walk = ray;

	for ( int32_t pass = 0; pass < 8; pass++ ) {

		trace_hit hit;
		bool found = trace_closest ( scene, walk, hit );
		float floor_distance = trace_far;

		if ( settings.ground && walk.direction [ 2 ] < -1e-6f ) {

			float t = ( settings.ground_height - walk.origin [ 2 ] ) / walk.direction [ 2 ];

			if ( t > 1e-4f && t < walk.limit )
				floor_distance = t;

		}

		if ( !found && floor_distance == trace_far )
			return false;

		out = trace_surface ( );

		if ( !found || floor_distance < hit.distance ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				out.point [ k ] = walk.origin [ k ] + walk.direction [ k ] * floor_distance;
				out.albedo [ k ] = settings.ground_color [ k ];

			}

			float dx = out.point [ 0 ] - settings.ground_center [ 0 ];
			float dy = out.point [ 1 ] - settings.ground_center [ 1 ];

			out.point [ 2 ] = settings.ground_height;
			out.normal [ 2 ] = 1.0f;
			out.geometric [ 2 ] = 1.0f;
			out.roughness = settings.ground_roughness;
			out.floor = true;
			out.fade = math::smoothstep ( settings.ground_radius * 0.2f, settings.ground_radius, math::sqrt ( dx * dx + dy * dy ) );

			return out.fade < 0.999f;

		}

		int32_t t = hit.triangle;
		uint32_t corner [ 3 ] = { scene.indices [ static_cast < size_t > ( t * 3 ) ], scene.indices [ static_cast < size_t > ( t * 3 + 1 ) ], scene.indices [ static_cast < size_t > ( t * 3 + 2 ) ] };
		float w [ 3 ] = { 1.0f - hit.u - hit.v, hit.u, hit.v };
		const float* p0 = scene.positions.data ( ) + static_cast < size_t > ( corner [ 0 ] ) * 3;
		const float* p1 = scene.positions.data ( ) + static_cast < size_t > ( corner [ 1 ] ) * 3;
		const float* p2 = scene.positions.data ( ) + static_cast < size_t > ( corner [ 2 ] ) * 3;
		math::vec3 geometric = math::normalize ( math::cross ( math::vec3 ( p1 [ 0 ] - p0 [ 0 ], p1 [ 1 ] - p0 [ 1 ], p1 [ 2 ] - p0 [ 2 ] ), math::vec3 ( p2 [ 0 ] - p0 [ 0 ], p2 [ 1 ] - p0 [ 1 ], p2 [ 2 ] - p0 [ 2 ] ) ) );
		math::vec3 direction ( walk.direction [ 0 ], walk.direction [ 1 ], walk.direction [ 2 ] );
		math::vec3 shading ( 0.0f, 0.0f, 0.0f );
		float uv [ 2 ] = { };

		for ( int32_t c = 0; c < 3; c++ ) {

			if ( !scene.normals.empty ( ) ) {

				const float* n = scene.normals.data ( ) + static_cast < size_t > ( corner [ c ] ) * 3;

				shading = shading + math::vec3 ( n [ 0 ], n [ 1 ], n [ 2 ] ) * w [ c ];

			}

			if ( !scene.uvs.empty ( ) ) {

				uv [ 0 ] += scene.uvs [ static_cast < size_t > ( corner [ c ] ) * 2 ] * w [ c ];
				uv [ 1 ] += scene.uvs [ static_cast < size_t > ( corner [ c ] ) * 2 + 1 ] * w [ c ];

			}

		}

		shading = math::normalize ( shading );

		if ( math::dot ( geometric, direction ) > 0.0f )
			geometric = geometric * -1.0f;

		if ( math::dot ( shading, shading ) < 0.5f )
			shading = geometric;
		else if ( math::dot ( shading, geometric ) < 0.0f )
			shading = shading * -1.0f;

		int32_t material_index = t < scene.triangle_materials.count ( ) ? scene.triangle_materials [ static_cast < size_t > ( t ) ] : -1;
		trace_material fallback;
		const trace_material& material = material_index >= 0 && material_index < scene.materials.count ( ) ? scene.materials [ static_cast < size_t > ( material_index ) ] : fallback;
		float texel [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

		if ( material.texture >= 0 && material.texture < scene.textures.count ( ) )
			sample_trace_texture ( scene.textures [ static_cast < size_t > ( material.texture ) ], uv [ 0 ], uv [ 1 ], texel );

		if ( material.cutout && texel [ 3 ] < 0.35f ) {

			for ( int32_t k = 0; k < 3; k++ )
				walk.origin [ k ] += walk.direction [ k ] * ( hit.distance + 1e-3f );

			walk.limit -= hit.distance + 1e-3f;

			continue;

		}

		if ( material.normal >= 0 && material.normal < scene.textures.count ( ) && !scene.uvs.empty ( ) ) {

			float encoded [ 4 ];
			float local [ 3 ];
			const float* uv0 = scene.uvs.data ( ) + static_cast < size_t > ( corner [ 0 ] ) * 2;
			const float* uv1 = scene.uvs.data ( ) + static_cast < size_t > ( corner [ 1 ] ) * 2;
			const float* uv2 = scene.uvs.data ( ) + static_cast < size_t > ( corner [ 2 ] ) * 2;
			math::vec3 dp1 ( p1 [ 0 ] - p0 [ 0 ], p1 [ 1 ] - p0 [ 1 ], p1 [ 2 ] - p0 [ 2 ] );
			math::vec3 dp2 ( p2 [ 0 ] - p0 [ 0 ], p2 [ 1 ] - p0 [ 1 ], p2 [ 2 ] - p0 [ 2 ] );
			float du1 = uv1 [ 0 ] - uv0 [ 0 ];
			float dv1 = uv1 [ 1 ] - uv0 [ 1 ];
			float du2 = uv2 [ 0 ] - uv0 [ 0 ];
			float dv2 = uv2 [ 1 ] - uv0 [ 1 ];
			math::vec3 dp2perp = math::cross ( dp2, shading );
			math::vec3 dp1perp = math::cross ( shading, dp1 );
			math::vec3 tangent = dp2perp * du1 + dp1perp * du2;
			math::vec3 bitangent = dp2perp * dv1 + dp1perp * dv2;
			float scale = math::dot ( tangent, tangent ) > math::dot ( bitangent, bitangent ) ? math::dot ( tangent, tangent ) : math::dot ( bitangent, bitangent );

			sample_trace_texture ( scene.textures [ static_cast < size_t > ( material.normal ) ], uv [ 0 ], uv [ 1 ], encoded );
			decode_trace_normal ( encoded, material.normal_mode, local );

			if ( scale > 1e-20f ) {

				float inverse = 1.0f / math::sqrt ( scale );
				math::vec3 bent = math::normalize ( tangent * ( inverse * local [ 0 ] ) - bitangent * ( inverse * local [ 1 ] ) + shading * local [ 2 ] );

				if ( math::dot ( bent, geometric ) > 0.05f )
					shading = bent;

			}

		}

		for ( int32_t k = 0; k < 3; k++ ) {

			out.point [ k ] = walk.origin [ k ] + walk.direction [ k ] * hit.distance;
			out.albedo [ k ] = material.color [ k ] * texel [ k ];
			out.emission [ k ] = material.emission [ k ];

		}

		out.normal [ 0 ] = shading.x;
		out.normal [ 1 ] = shading.y;
		out.normal [ 2 ] = shading.z;
		out.geometric [ 0 ] = geometric.x;
		out.geometric [ 1 ] = geometric.y;
		out.geometric [ 2 ] = geometric.z;
		out.roughness = material.roughness;
		out.metallic = material.metallic;
		out.sheen = material.sheen;

		return true;

	}

	return false;

}

void render::environment ( const trace_settings& settings, const float* direction, float* out ) {

	float t = math::saturate ( direction [ 2 ] * 0.5f + 0.5f );

	t = t * t;

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = settings.sky_horizon [ k ] + ( settings.sky_top [ k ] - settings.sky_horizon [ k ] ) * t;

}

float render::lobe_luminance ( const float* c ) {

	return c [ 0 ] * 0.2126f + c [ 1 ] * 0.7152f + c [ 2 ] * 0.0722f;

}

void render::evaluate_bsdf ( const trace_surface& surface, const float* wo, const float* wi, float* value, float& pdf ) {

	for ( int32_t k = 0; k < 3; k++ )
		value [ k ] = 0.0f;

	pdf = 0.0f;

	const float* n = surface.normal;
	float cos_i = n [ 0 ] * wi [ 0 ] + n [ 1 ] * wi [ 1 ] + n [ 2 ] * wi [ 2 ];
	float cos_o = base::max ( n [ 0 ] * wo [ 0 ] + n [ 1 ] * wo [ 1 ] + n [ 2 ] * wo [ 2 ], 1e-4f );
	float geometric_i = surface.geometric [ 0 ] * wi [ 0 ] + surface.geometric [ 1 ] * wi [ 1 ] + surface.geometric [ 2 ] * wi [ 2 ];

	if ( cos_i <= 0.0f || geometric_i <= 0.0f )
		return;

	math::vec3 h = math::normalize ( math::vec3 ( wo [ 0 ] + wi [ 0 ], wo [ 1 ] + wi [ 1 ], wo [ 2 ] + wi [ 2 ] ) );
	float cos_h = base::max ( h.x * n [ 0 ] + h.y * n [ 1 ] + h.z * n [ 2 ], 0.0f );
	float cos_d = math::saturate ( h.x * wi [ 0 ] + h.y * wi [ 1 ] + h.z * wi [ 2 ] );
	float alpha = base::max ( surface.roughness * surface.roughness, 0.002f );
	float alpha2 = alpha * alpha;
	float denominator = cos_h * cos_h * ( alpha2 - 1.0f ) + 1.0f;
	float d = alpha2 / ( 3.14159265f * denominator * denominator );
	float lambda_o = ( -1.0f + math::sqrt ( 1.0f + alpha2 * ( 1.0f - cos_o * cos_o ) / ( cos_o * cos_o ) ) ) * 0.5f;
	float lambda_i = ( -1.0f + math::sqrt ( 1.0f + alpha2 * ( 1.0f - cos_i * cos_i ) / ( cos_i * cos_i ) ) ) * 0.5f;
	float g = 1.0f / ( 1.0f + lambda_o + lambda_i );
	float g1 = 1.0f / ( 1.0f + lambda_o );
	float schlick = math::pow ( 1.0f - cos_d, 5.0f );
	float edge = math::pow ( 1.0f - cos_o, 5.0f );
	float f0 [ 3 ];
	float fresnel [ 3 ];
	float diffuse [ 3 ];
	float tint [ 3 ];
	float luminance = base::max ( lobe_luminance ( surface.albedo ), 1e-4f );

	for ( int32_t k = 0; k < 3; k++ ) {

		f0 [ k ] = 0.04f + ( surface.albedo [ k ] - 0.04f ) * surface.metallic;
		fresnel [ k ] = f0 [ k ] + ( 1.0f - f0 [ k ] ) * schlick;
		diffuse [ k ] = surface.albedo [ k ] * ( 1.0f - surface.metallic );
		tint [ k ] = 0.5f + 0.5f * surface.albedo [ k ] / luminance;

	}

	for ( int32_t k = 0; k < 3; k++ ) {

		float specular = d * g * fresnel [ k ] / ( 4.0f * cos_o * cos_i );
		float lambert = diffuse [ k ] * ( 1.0f - fresnel [ k ] ) / 3.14159265f;
		float sheen = surface.sheen * tint [ k ] * schlick * ( 1.0f - surface.metallic ) * 0.25f;

		value [ k ] = ( specular + lambert + sheen ) * cos_i;

	}

	float edge_fresnel [ 3 ];

	for ( int32_t k = 0; k < 3; k++ )
		edge_fresnel [ k ] = f0 [ k ] + ( 1.0f - f0 [ k ] ) * edge;

	float specular_weight = lobe_luminance ( edge_fresnel );
	float diffuse_weight = lobe_luminance ( diffuse );
	float chance = base::clamp ( specular_weight / base::max ( specular_weight + diffuse_weight, 1e-6f ), 0.1f, 0.9f );
	float pdf_specular = d * g1 / ( 4.0f * cos_o );
	float pdf_diffuse = cos_i / 3.14159265f;

	pdf = chance * pdf_specular + ( 1.0f - chance ) * pdf_diffuse;

}

bool render::sample_bsdf ( const trace_surface& surface, const float* wo, base::random& random, float* wi, float* weight ) {

	math::vec3 n ( surface.normal [ 0 ], surface.normal [ 1 ], surface.normal [ 2 ] );
	math::vec3 helper = math::abs ( n.z ) < 0.999f ? math::vec3 ( 0.0f, 0.0f, 1.0f ) : math::vec3 ( 1.0f, 0.0f, 0.0f );
	math::vec3 tangent = math::normalize ( math::cross ( helper, n ) );
	math::vec3 bitangent = math::cross ( n, tangent );
	math::vec3 out ( wo [ 0 ], wo [ 1 ], wo [ 2 ] );
	float cos_o = base::max ( math::dot ( n, out ), 1e-4f );
	float f0 [ 3 ];
	float diffuse [ 3 ];
	float edge = math::pow ( 1.0f - cos_o, 5.0f );

	for ( int32_t k = 0; k < 3; k++ ) {

		f0 [ k ] = 0.04f + ( surface.albedo [ k ] - 0.04f ) * surface.metallic;
		f0 [ k ] = f0 [ k ] + ( 1.0f - f0 [ k ] ) * edge;
		diffuse [ k ] = surface.albedo [ k ] * ( 1.0f - surface.metallic );

	}

	float specular_weight = lobe_luminance ( f0 );
	float diffuse_weight = lobe_luminance ( diffuse );
	float chance = base::clamp ( specular_weight / base::max ( specular_weight + diffuse_weight, 1e-6f ), 0.1f, 0.9f );
	float u1 = random.unit ( );
	float u2 = random.unit ( );
	math::vec3 direction;

	if ( random.unit ( ) < chance ) {

		float alpha = base::max ( surface.roughness * surface.roughness, 0.002f );
		math::vec3 local ( math::dot ( out, tangent ), math::dot ( out, bitangent ), cos_o );
		math::vec3 vh = math::normalize ( math::vec3 ( alpha * local.x, alpha * local.y, local.z ) );
		float length_squared = vh.x * vh.x + vh.y * vh.y;
		math::vec3 t1 = length_squared > 1e-12f ? math::vec3 ( -vh.y, vh.x, 0.0f ) * ( 1.0f / math::sqrt ( length_squared ) ) : math::vec3 ( 1.0f, 0.0f, 0.0f );
		math::vec3 t2 = math::cross ( vh, t1 );
		float r = math::sqrt ( u1 );
		float sine = 0.0f;
		float cosine = 1.0f;

		math::sin_cos ( 6.2831853f * u2, sine, cosine );

		float p1 = r * cosine;
		float p2 = r * sine;
		float s = 0.5f * ( 1.0f + vh.z );

		p2 = ( 1.0f - s ) * math::sqrt ( base::max ( 1.0f - p1 * p1, 0.0f ) ) + s * p2;

		math::vec3 nh = t1 * p1 + t2 * p2 + vh * math::sqrt ( base::max ( 1.0f - p1 * p1 - p2 * p2, 0.0f ) );
		math::vec3 ne = math::normalize ( math::vec3 ( alpha * nh.x, alpha * nh.y, base::max ( nh.z, 0.0f ) ) );
		math::vec3 m = tangent * ne.x + bitangent * ne.y + n * ne.z;
		float along = math::dot ( out, m );

		direction = m * ( 2.0f * along ) - out;

	} else {

		float r = math::sqrt ( u1 );
		float sine = 0.0f;
		float cosine = 1.0f;

		math::sin_cos ( 6.2831853f * u2, sine, cosine );
		direction = tangent * ( r * cosine ) + bitangent * ( r * sine ) + n * math::sqrt ( base::max ( 1.0f - u1, 0.0f ) );

	}

	direction = math::normalize ( direction );
	wi [ 0 ] = direction.x;
	wi [ 1 ] = direction.y;
	wi [ 2 ] = direction.z;

	float value [ 3 ];
	float pdf = 0.0f;

	evaluate_bsdf ( surface, wo, wi, value, pdf );

	if ( pdf <= 1e-8f )
		return false;

	for ( int32_t k = 0; k < 3; k++ )
		weight [ k ] = value [ k ] / pdf;

	return true;

}

void render::direct_light ( const trace_scene& scene, const trace_surface& surface, const float* wo, base::random& random, float* out ) {

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = 0.0f;

	for ( const trace_light& light : scene.lights ) {

		float a = random.unit ( );
		float b = random.unit ( );
		float target [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			target [ k ] = light.corner [ k ] + light.edge_u [ k ] * a + light.edge_v [ k ] * b;

		math::vec3 across = math::cross ( math::vec3 ( light.edge_u [ 0 ], light.edge_u [ 1 ], light.edge_u [ 2 ] ), math::vec3 ( light.edge_v [ 0 ], light.edge_v [ 1 ], light.edge_v [ 2 ] ) );
		float area = math::sqrt ( math::dot ( across, across ) );

		if ( area <= 0.0f )
			continue;

		math::vec3 facing = across * ( 1.0f / area );
		math::vec3 toward ( target [ 0 ] - surface.point [ 0 ], target [ 1 ] - surface.point [ 1 ], target [ 2 ] - surface.point [ 2 ] );
		float distance_squared = math::dot ( toward, toward );
		float distance = math::sqrt ( distance_squared );

		if ( distance < 1e-4f )
			continue;

		toward = toward * ( 1.0f / distance );

		float cos_light = -math::dot ( facing, toward );

		if ( cos_light <= 0.0f )
			continue;

		float wi [ 3 ] = { toward.x, toward.y, toward.z };
		float value [ 3 ];
		float pdf = 0.0f;

		evaluate_bsdf ( surface, wo, wi, value, pdf );

		if ( value [ 0 ] + value [ 1 ] + value [ 2 ] <= 0.0f )
			continue;

		trace_ray shadow;

		for ( int32_t k = 0; k < 3; k++ ) {

			shadow.origin [ k ] = surface.point [ k ] + surface.geometric [ k ] * trace_offset;
			shadow.direction [ k ] = wi [ k ];

		}

		shadow.limit = distance - trace_offset * 2.0f;
		prepare_ray ( shadow );

		if ( trace_any ( scene, shadow ) )
			continue;

		float scale = cos_light * area / distance_squared;

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] += light.radiance [ k ] * value [ k ] * scale;

	}

}

void render::camera_ray ( const trace_camera& camera, const trace_settings& settings, float x, float y, trace_ray& ray ) {

	math::vec3 eye ( camera.eye [ 0 ], camera.eye [ 1 ], camera.eye [ 2 ] );
	math::vec3 forward = math::normalize ( math::vec3 ( camera.target [ 0 ], camera.target [ 1 ], camera.target [ 2 ] ) - eye );
	math::vec3 right = math::normalize ( math::cross ( forward, math::vec3 ( camera.up [ 0 ], camera.up [ 1 ], camera.up [ 2 ] ) ) );
	math::vec3 up = math::cross ( right, forward );
	float sine = 0.0f;
	float cosine = 1.0f;

	math::sin_cos ( camera.field * 0.5f, sine, cosine );

	float half = sine / base::max ( cosine, 1e-4f );
	float aspect = static_cast < float > ( settings.width ) / static_cast < float > ( base::max ( settings.height, 1 ) );
	float px = ( 2.0f * x / static_cast < float > ( settings.width ) - 1.0f ) * half * aspect;
	float py = ( 1.0f - 2.0f * y / static_cast < float > ( settings.height ) ) * half;
	math::vec3 direction = math::normalize ( forward + right * px + up * py );

	ray = trace_ray ( );

	for ( int32_t k = 0; k < 3; k++ )
		ray.origin [ k ] = camera.eye [ k ];

	ray.direction [ 0 ] = direction.x;
	ray.direction [ 1 ] = direction.y;
	ray.direction [ 2 ] = direction.z;
	prepare_ray ( ray );

}

void render::trace_path ( const trace_scene& scene, const trace_settings& settings, trace_ray ray, base::random& random, trace_sample_out& out ) {

	out = trace_sample_out ( );

	float throughput [ 3 ] = { 1.0f, 1.0f, 1.0f };
	float fade = 0.0f;

	for ( int32_t bounce = 0; bounce <= settings.bounces; bounce++ ) {

		trace_surface surface;

		if ( !surface_at ( scene, settings, ray, surface ) ) {

			float sky [ 3 ];

			if ( bounce == 0 ) {

				for ( int32_t k = 0; k < 3; k++ ) {

					out.radiance [ k ] = settings.background [ k ];
					out.albedo [ k ] = settings.background [ k ];

				}

				return;

			}

			environment ( settings, ray.direction, sky );

			for ( int32_t k = 0; k < 3; k++ )
				out.radiance [ k ] += throughput [ k ] * sky [ k ];

			break;

		}

		float wo [ 3 ] = { -ray.direction [ 0 ], -ray.direction [ 1 ], -ray.direction [ 2 ] };

		if ( bounce == 0 ) {

			out.background = false;
			fade = surface.floor ? surface.fade : 0.0f;

			for ( int32_t k = 0; k < 3; k++ ) {

				out.albedo [ k ] = surface.albedo [ k ];
				out.normal [ k ] = surface.normal [ k ];

			}

			out.depth = math::sqrt ( ( surface.point [ 0 ] - ray.origin [ 0 ] ) * ( surface.point [ 0 ] - ray.origin [ 0 ] ) + ( surface.point [ 1 ] - ray.origin [ 1 ] ) * ( surface.point [ 1 ] - ray.origin [ 1 ] ) + ( surface.point [ 2 ] - ray.origin [ 2 ] ) * ( surface.point [ 2 ] - ray.origin [ 2 ] ) );

		}

		float direct [ 3 ];

		direct_light ( scene, surface, wo, random, direct );

		float added [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			added [ k ] = throughput [ k ] * ( direct [ k ] + surface.emission [ k ] );

		if ( bounce > 0 ) {

			float peak = base::max ( added [ 0 ], base::max ( added [ 1 ], added [ 2 ] ) );

			if ( peak > trace_firefly )
				for ( int32_t k = 0; k < 3; k++ )
					added [ k ] *= trace_firefly / peak;

		}

		for ( int32_t k = 0; k < 3; k++ )
			out.radiance [ k ] += added [ k ];

		if ( bounce == settings.bounces )
			break;

		float wi [ 3 ];
		float weight [ 3 ];

		if ( !sample_bsdf ( surface, wo, random, wi, weight ) )
			break;

		for ( int32_t k = 0; k < 3; k++ )
			throughput [ k ] *= weight [ k ];

		if ( bounce >= 2 ) {

			float keep = base::clamp ( base::max ( throughput [ 0 ], base::max ( throughput [ 1 ], throughput [ 2 ] ) ), 0.05f, 0.95f );

			if ( random.unit ( ) > keep )
				break;

			for ( int32_t k = 0; k < 3; k++ )
				throughput [ k ] /= keep;

		}

		for ( int32_t k = 0; k < 3; k++ ) {

			ray.origin [ k ] = surface.point [ k ] + surface.geometric [ k ] * trace_offset;
			ray.direction [ k ] = wi [ k ];

		}

		ray.limit = 1e30f;
		prepare_ray ( ray );

	}

	if ( fade > 0.0f ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			out.radiance [ k ] = out.radiance [ k ] * ( 1.0f - fade ) + settings.background [ k ] * fade;
			out.albedo [ k ] = out.albedo [ k ] * ( 1.0f - fade ) + settings.background [ k ] * fade;

		}

	}

}