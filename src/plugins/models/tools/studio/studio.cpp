#include "plugins/models/tools/studio/studio.h"
#include "plugins/models/tools/animation/animation.h"
#include "plugins/shared/disk/disk.h"
#include "assets/vmat/vmat.h"
#include "assets/texture/texture.h"
#include "assets/anim/anim.h"
#include "loader/images/images.h"
#include "render/png/png.h"
#include "render/video/video.h"
#include "base/strings/strings.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

void models::parse_studio_finishes ( const wchar_t* text, base::list < studio_finish >& out ) {

	out.clear ( );

	if ( !text )
		return;

	const wchar_t* at = text;

	while ( *at ) {

		wchar_t fields [ 7 ] [ 260 ] = { };
		int32_t field = 0;
		int32_t length = 0;

		while ( *at && *at != L';' ) {

			if ( *at == L'|' ) {

				if ( field < 6 )
					field++;

				length = 0;

			} else if ( length < 259 )
				fields [ field ] [ length++ ] = *at;

			at++;

		}

		if ( *at == L';' )
			at++;

		if ( !fields [ 0 ] [ 0 ] )
			continue;

		studio_finish& made = out.emplace ( );
		double value = 0.0;

		made.match = base::text ( fields [ 0 ] );

		if ( fields [ 1 ] [ 0 ] && base::parse_real ( fields [ 1 ], value ) )
			made.roughness = math::saturate ( static_cast < float > ( value ) );

		if ( fields [ 2 ] [ 0 ] && base::parse_real ( fields [ 2 ], value ) )
			made.metallic = math::saturate ( static_cast < float > ( value ) );

		if ( fields [ 3 ] [ 0 ] && base::parse_real ( fields [ 3 ], value ) )
			made.sheen = math::saturate ( static_cast < float > ( value ) );

		uint64_t hex = 0;

		if ( fields [ 4 ] [ 0 ] && base::parse_hex ( fields [ 4 ], hex ) )
			for ( int32_t k = 0; k < 3; k++ )
				made.tint [ k ] = render::srgb_to_linear ( static_cast < float > ( ( hex >> ( 16 - k * 8 ) ) & 0xFF ) / 255.0f );

		if ( fields [ 5 ] [ 0 ] )
			made.image = base::text ( fields [ 5 ] );

		if ( fields [ 6 ] [ 0 ] )
			made.normal = base::text ( fields [ 6 ] );

	}

}

bool models::load_studio_png ( const wchar_t* path, int32_t& width, int32_t& height, base::list < uint8_t >& rgba ) {

	base::list < uint8_t > bytes;
	loader::picture picture;

	if ( !disk::read_bytes_from_disk ( path, bytes ) || !loader::decode_png ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), picture ) )
		return false;

	rgba.resize ( picture.bgra.size ( ) );

	for ( size_t i = 0; i + 3 < picture.bgra.size ( ); i += 4 ) {

		rgba [ i ] = picture.bgra [ i + 2 ];
		rgba [ i + 1 ] = picture.bgra [ i + 1 ];
		rgba [ i + 2 ] = picture.bgra [ i ];
		rgba [ i + 3 ] = picture.bgra [ i + 3 ];

	}

	width = picture.width;
	height = picture.height;

	return true;

}

void models::studio_light ( render::trace_scene& scene, const float* center, const float* from, float width, float height, const float* color, float irradiance ) {

	math::vec3 target ( center [ 0 ], center [ 1 ], center [ 2 ] );
	math::vec3 origin ( from [ 0 ], from [ 1 ], from [ 2 ] );
	math::vec3 forward = math::normalize ( target - origin );
	math::vec3 right = math::cross ( forward, math::vec3 ( 0.0f, 0.0f, 1.0f ) );

	if ( math::dot ( right, right ) < 1e-6f )
		right = math::vec3 ( 1.0f, 0.0f, 0.0f );

	right = math::normalize ( right );

	math::vec3 up = math::cross ( right, forward );
	math::vec3 edge_u = up * height;
	math::vec3 edge_v = right * width;
	math::vec3 corner = origin - edge_u * 0.5f - edge_v * 0.5f;
	math::vec3 gap = target - origin;
	float distance_squared = math::dot ( gap, gap );
	float area = base::max ( width * height, 1e-4f );
	render::trace_light& light = scene.lights.emplace ( );

	light.corner [ 0 ] = corner.x;
	light.corner [ 1 ] = corner.y;
	light.corner [ 2 ] = corner.z;
	light.edge_u [ 0 ] = edge_u.x;
	light.edge_u [ 1 ] = edge_u.y;
	light.edge_u [ 2 ] = edge_u.z;
	light.edge_v [ 0 ] = edge_v.x;
	light.edge_v [ 1 ] = edge_v.y;
	light.edge_v [ 2 ] = edge_v.z;

	for ( int32_t k = 0; k < 3; k++ )
		light.radiance [ k ] = color [ k ] * irradiance * distance_squared / area;

}

bool models::editor::model_material_image ( const wchar_t* material, bool normal, assets::texture_image& out, int32_t& mode ) {

	out = assets::texture_image ( );
	mode = 0;

	if ( !model_stage.source )
		model_stage.source = archive_service ( );

	if ( !model_stage.source || !material || !*material )
		return false;

	base::list < uint8_t > bytes;
	base::text texture;
	base::writer path;

	path.add ( material ).add ( base::ends_with_folded ( material, L"_c" ) ? L"" : L"_c" );

	if ( !model_stage.source->read_bytes ( path.text ( ), bytes ) )
		return false;

	if ( normal ) {

		assets::material_info info;

		if ( !assets::read_material ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), info ) )
			return false;

		for ( const assets::material_param& param : info.params )
			if ( texture.empty ( ) && ( base::same_text ( param.name.get ( ), L"g_tNormal" ) || base::same_text ( param.name.get ( ), L"g_tNormalRoughness" ) ) && param.value.get ( ) && *param.value.get ( ) )
				texture = base::text ( param.value.get ( ) );

		if ( texture.empty ( ) )
			return false;

	} else if ( !assets::material_texture ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), texture ) )
		return false;

	base::writer compiled;
	base::list < uint8_t > image_bytes;
	assets::vtex_layout layout;
	base::text problem;

	compiled.add ( texture.get ( ) ).add ( base::ends_with_folded ( texture.get ( ), L"_c" ) ? L"" : L"_c" );

	if ( !model_stage.source->read_bytes ( compiled.text ( ), image_bytes ) || !assets::read_vtex_layout ( image_bytes.data ( ), static_cast < uint64_t > ( image_bytes.count ( ) ), layout ) )
		return false;

	int32_t mip = 0;

	while ( mip + 1 < layout.info.mips && assets::vtex_level_width ( layout, mip ) > studio_texture_limit )
		mip++;

	if ( !assets::decode_vtex_image ( image_bytes.data ( ), static_cast < uint64_t > ( image_bytes.count ( ) ), layout, mip, 0, out, problem ) )
		return false;

	size_t total = static_cast < size_t > ( out.width ) * static_cast < size_t > ( out.height ) * 4;

	if ( out.hdr && out.rgbaf.size ( ) >= total ) {

		out.rgba.resize ( total );

		for ( size_t i = 0; i < total; i++ )
			out.rgba [ i ] = static_cast < uint8_t > ( base::clamp ( math::round_int ( ( normal ? math::saturate ( out.rgbaf [ i ] ) : render::linear_to_srgb ( out.rgbaf [ i ] ) ) * 255.0f ), 0, 255 ) );

	}

	mode = layout.hemi_normal ? 2 : ( layout.info.format == assets::vtex_ati2n ? 1 : 0 );

	return out.rgba.size ( ) >= total && total > 0;

}

bool models::editor::model_material_cutout ( const wchar_t* material ) {

	base::list < uint8_t > bytes;
	base::writer path;
	assets::material_info info;

	if ( !model_stage.source || !material || !*material )
		return false;

	path.add ( material ).add ( base::ends_with_folded ( material, L"_c" ) ? L"" : L"_c" );

	if ( !model_stage.source->read_bytes ( path.text ( ), bytes ) || !assets::read_material ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), info ) )
		return false;

	for ( const assets::material_param& param : info.params ) {

		bool flag = base::same_text ( param.name.get ( ), L"F_ALPHA_TEST" ) || base::same_text ( param.name.get ( ), L"F_TRANSLUCENT" );
		double value = 0.0;

		if ( flag && param.value.get ( ) && base::parse_real ( param.value.get ( ), value ) && value != 0.0 )
			return true;

	}

	return false;

}

void models::editor::model_trace_materials ( const studio_request& request, render::trace_scene& scene, base::list < int32_t >& slots ) {

	base::list < studio_finish > finishes;
	base::list < base::text > names;

	parse_studio_finishes ( request.finishes.get ( ), finishes );
	scene.materials.clear ( );
	scene.textures.clear ( );
	slots.clear ( );

	for ( const assets::model_part& part : model_display.parts ) {

		if ( !( part.lod_mask & 1u ) || !( part.group_mask & model_mesh.default_groups ) || !part.index_count ) {

			slots.push ( -1 );

			continue;

		}

		int32_t found = -1;

		for ( int32_t i = 0; i < names.count ( ); i++ )
			if ( !base::compare_folded ( names [ static_cast < size_t > ( i ) ].get ( ), part.material.get ( ) ) )
				found = i;

		if ( found >= 0 ) {

			slots.push ( found );

			continue;

		}

		names.push ( base::text ( part.material.get ( ) ) );

		render::trace_material& material = scene.materials.emplace ( );
		const studio_finish* finish = nullptr;

		material.roughness = 0.55f;

		for ( const studio_finish& item : finishes )
			if ( !finish && base::contains_folded ( part.material.get ( ), item.match.get ( ) ) )
				finish = &item;

		if ( finish ) {

			material.roughness = finish->roughness;
			material.metallic = finish->metallic;
			material.sheen = finish->sheen;

		}

		for ( int32_t k = 0; k < 3; k++ )
			material.color [ k ] = finish ? finish->tint [ k ] : 1.0f;

		bool plain = finish && base::same_text ( finish->image.get ( ), L"-" );
		bool painted = false;

		for ( const assets::paint_canvas& canvas : model_canvases )
			painted = painted || !base::compare_folded ( canvas.material.get ( ), part.material.get ( ) );

		for ( const assets::paint_canvas& canvas : model_canvases ) {

			if ( plain || material.texture >= 0 || base::compare_folded ( canvas.material.get ( ), part.material.get ( ) ) )
				continue;

			base::list < uint8_t > rgba;

			assets::paint_canvas_rgba ( canvas, rgba );
			material.texture = render::add_trace_texture ( scene, rgba.data ( ), canvas.size, canvas.size );

			if ( assets::paint_canvas_normals ( canvas, rgba ) ) {

				material.normal = render::add_trace_texture ( scene, rgba.data ( ), canvas.size, canvas.size, true );
				material.normal_mode = 0;

			}

		}

		base::list < uint8_t > loaded;
		int32_t loaded_width = 0;
		int32_t loaded_height = 0;

		if ( finish && !finish->image.empty ( ) && !plain && material.texture < 0 && load_studio_png ( finish->image.get ( ), loaded_width, loaded_height, loaded ) )
			material.texture = render::add_trace_texture ( scene, loaded.data ( ), loaded_width, loaded_height );

		if ( finish && !finish->normal.empty ( ) && material.normal < 0 && load_studio_png ( finish->normal.get ( ), loaded_width, loaded_height, loaded ) ) {

			material.normal = render::add_trace_texture ( scene, loaded.data ( ), loaded_width, loaded_height, true );
			material.normal_mode = 0;

		}

		assets::texture_image image;
		int32_t mode = 0;

		if ( material.texture < 0 && !plain && model_material_image ( part.material.get ( ), false, image, mode ) ) {

			material.texture = render::add_trace_texture ( scene, image.rgba.data ( ), image.width, image.height );
			material.cutout = model_material_cutout ( part.material.get ( ) );

		}

		if ( !plain && !painted && material.normal < 0 && model_material_image ( part.material.get ( ), true, image, mode ) ) {

			material.normal = render::add_trace_texture ( scene, image.rgba.data ( ), image.width, image.height, true );
			material.normal_mode = mode;

		}

		slots.push ( scene.materials.count ( ) - 1 );

	}

}

void models::editor::model_trace_geometry ( const base::list < float >* posed, const base::list < int32_t >& slots, render::trace_scene& scene ) {

	const assets::model_mesh& mesh = model_display;
	bool use_posed = posed && posed->count ( ) >= mesh.vertices.count ( ) * stage::mesh_vertex_floats;
	size_t count = static_cast < size_t > ( mesh.vertices.count ( ) );

	scene.positions.resize ( count * 3 );
	scene.normals.resize ( count * 3 );
	scene.uvs.resize ( count * 2 );
	scene.indices.clear ( );
	scene.triangle_materials.clear ( );

	for ( size_t v = 0; v < count; v++ ) {

		const assets::model_vertex& vertex = mesh.vertices [ v ];
		const float* position = use_posed ? posed->data ( ) + v * stage::mesh_vertex_floats : vertex.position;
		const float* normal = use_posed ? posed->data ( ) + v * stage::mesh_vertex_floats + 3 : vertex.normal;

		scene.positions [ v * 3 ] = position [ 0 ];
		scene.positions [ v * 3 + 1 ] = -position [ 2 ];
		scene.positions [ v * 3 + 2 ] = position [ 1 ];
		scene.normals [ v * 3 ] = normal [ 0 ];
		scene.normals [ v * 3 + 1 ] = -normal [ 2 ];
		scene.normals [ v * 3 + 2 ] = normal [ 1 ];
		scene.uvs [ v * 2 ] = vertex.uv [ 0 ];
		scene.uvs [ v * 2 + 1 ] = vertex.uv [ 1 ];

	}

	for ( int32_t p = 0; p < mesh.parts.count ( ) && p < slots.count ( ); p++ ) {

		int32_t slot = slots [ static_cast < size_t > ( p ) ];
		const assets::model_part& part = mesh.parts [ static_cast < size_t > ( p ) ];

		if ( slot < 0 )
			continue;

		for ( uint32_t i = 0; i + 2 < part.index_count; i += 3 ) {

			uint32_t a = mesh.indices [ static_cast < size_t > ( part.first_index + i ) ];
			uint32_t b = mesh.indices [ static_cast < size_t > ( part.first_index + i + 1 ) ];
			uint32_t c = mesh.indices [ static_cast < size_t > ( part.first_index + i + 2 ) ];

			if ( a == b || b == c || a == c || a >= count || b >= count || c >= count )
				continue;

			scene.indices.push ( a );
			scene.indices.push ( b );
			scene.indices.push ( c );
			scene.triangle_materials.push ( slot );

		}

	}

	render::build_trace_bvh ( scene );

}

void models::editor::model_trace_frame ( const studio_request& request, float turn, render::trace_scene& scene, float* bounds, bool fixed, render::trace_settings& settings, render::trace_camera& camera ) {

	float low [ 3 ];
	float high [ 3 ];

	if ( fixed ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			low [ k ] = bounds [ k ];
			high [ k ] = bounds [ 3 + k ];

		}

	} else {

		render::trace_bounds ( scene, low, high );

		if ( !( low [ 0 ] <= high [ 0 ] ) ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				low [ k ] = -1.0f;
				high [ k ] = 1.0f;

			}

		}

		for ( int32_t k = 0; k < 3; k++ ) {

			bounds [ k ] = low [ k ];
			bounds [ 3 + k ] = high [ k ];

		}

	}

	float center [ 3 ] = { ( low [ 0 ] + high [ 0 ] ) * 0.5f, ( low [ 1 ] + high [ 1 ] ) * 0.5f, request.focus >= 0.0f ? low [ 2 ] + ( high [ 2 ] - low [ 2 ] ) * request.focus : ( low [ 2 ] + high [ 2 ] ) * 0.5f };
	float size [ 3 ] = { high [ 0 ] - low [ 0 ], high [ 1 ] - low [ 1 ], high [ 2 ] - low [ 2 ] };
	float tall = base::max ( size [ 2 ], 1.0f );
	float wide = base::max ( math::sqrt ( size [ 0 ] * size [ 0 ] + size [ 1 ] * size [ 1 ] ), 1.0f );
	float reach = base::max ( tall, wide );
	float field = math::radians ( base::clamp ( request.field, 5.0f, 120.0f ) );
	float sine = 0.0f;
	float cosine = 1.0f;

	math::sin_cos ( field * 0.5f, sine, cosine );

	float half = sine / base::max ( cosine, 1e-4f );
	float aspect = static_cast < float > ( request.width ) / static_cast < float > ( base::max ( request.height, 1 ) );
	float distance = base::max ( tall * 0.5f / half, wide * 0.5f / ( half * aspect ) ) * 1.18f * base::max ( request.zoom, 0.05f ) + wide * 0.5f;
	float yaw = math::radians ( request.yaw + turn );
	float pitch = math::radians ( request.pitch );
	float yaw_sine = 0.0f;
	float yaw_cosine = 1.0f;
	float pitch_sine = 0.0f;
	float pitch_cosine = 1.0f;

	math::sin_cos ( yaw, yaw_sine, yaw_cosine );
	math::sin_cos ( pitch, pitch_sine, pitch_cosine );

	camera = render::trace_camera ( );
	camera.field = field;

	for ( int32_t k = 0; k < 3; k++ )
		camera.target [ k ] = center [ k ];

	camera.eye [ 0 ] = center [ 0 ] + yaw_cosine * pitch_cosine * distance;
	camera.eye [ 1 ] = center [ 1 ] + yaw_sine * pitch_cosine * distance;
	camera.eye [ 2 ] = center [ 2 ] + pitch_sine * distance;

	settings = render::trace_settings ( );
	settings.width = request.width;
	settings.height = request.height;
	settings.samples = request.samples;
	settings.bounces = request.bounces;
	settings.exposure = request.exposure;
	settings.denoise = request.denoise;
	settings.ground = true;
	settings.ground_height = model_mesh.skinned && model_mesh.high [ 1 ] > model_mesh.low [ 1 ] ? model_mesh.low [ 1 ] : low [ 2 ];
	settings.ground_center [ 0 ] = center [ 0 ];
	settings.ground_center [ 1 ] = center [ 1 ];
	settings.ground_radius = reach * 1.5f + distance * 0.12f;

	const float dark_ground [ 3 ] = { 0.045f, 0.045f, 0.05f };
	const float dark_background [ 3 ] = { 0.028f, 0.028f, 0.032f };
	const float dark_top [ 3 ] = { 0.02f, 0.02f, 0.024f };
	const float dark_horizon [ 3 ] = { 0.05f, 0.05f, 0.056f };
	const float light_ground [ 3 ] = { 0.55f, 0.55f, 0.56f };
	const float light_background [ 3 ] = { 0.62f, 0.62f, 0.63f };
	const float light_top [ 3 ] = { 0.55f, 0.56f, 0.6f };
	const float light_horizon [ 3 ] = { 0.75f, 0.75f, 0.76f };

	for ( int32_t k = 0; k < 3; k++ ) {

		settings.ground_color [ k ] = request.light ? light_ground [ k ] : dark_ground [ k ];
		settings.background [ k ] = request.light ? light_background [ k ] : dark_background [ k ];
		settings.sky_top [ k ] = request.light ? light_top [ k ] : dark_top [ k ];
		settings.sky_horizon [ k ] = request.light ? light_horizon [ k ] : dark_horizon [ k ];

	}

	settings.ground_roughness = 0.82f;
	scene.lights.clear ( );

	const float angles [ 3 ] [ 2 ] = { { -50.0f, 38.0f }, { 62.0f, 12.0f }, { 158.0f, 32.0f } };
	const float colors [ 3 ] [ 3 ] = { { 1.0f, 0.94f, 0.86f }, { 0.92f, 0.95f, 1.0f }, { 0.78f, 0.87f, 1.0f } };
	const float sizes [ 3 ] [ 2 ] = { { 1.1f, 1.1f }, { 1.5f, 1.2f }, { 0.35f, 1.5f } };
	const float strengths [ 3 ] = { 3.4f, request.light ? 1.1f : 0.55f, 4.2f };
	const float reaches [ 3 ] = { 2.4f, 2.8f, 2.2f };

	for ( int32_t l = 0; l < 3; l++ ) {

		float light_yaw = yaw + math::radians ( angles [ l ] [ 0 ] );
		float light_pitch = math::radians ( angles [ l ] [ 1 ] );
		float ls = 0.0f;
		float lc = 1.0f;
		float ps = 0.0f;
		float pc = 1.0f;

		math::sin_cos ( light_yaw, ls, lc );
		math::sin_cos ( light_pitch, ps, pc );

		float from [ 3 ] = { center [ 0 ] + lc * pc * reach * reaches [ l ], center [ 1 ] + ls * pc * reach * reaches [ l ], center [ 2 ] + ps * reach * reaches [ l ] };

		studio_light ( scene, center, from, sizes [ l ] [ 0 ] * reach, sizes [ l ] [ 1 ] * reach, colors [ l ], strengths [ l ] );

	}

}

bool models::studio_self_test ( base::writer& report ) {

	base::list < studio_finish > parsed;

	parse_studio_finishes ( L"suit|0.6|0|0.5|ff0000|suit.png|suit_normal.png;knife|0.3", parsed );

	if ( parsed.count ( ) != 2 || !base::same_text ( parsed [ 0 ].image.get ( ), L"suit.png" ) || !base::same_text ( parsed [ 0 ].normal.get ( ), L"suit_normal.png" ) || !parsed [ 1 ].normal.empty ( ) || math::abs ( parsed [ 0 ].sheen - 0.5f ) > 1e-6f || math::abs ( parsed [ 0 ].tint [ 0 ] - 1.0f ) > 1e-6f || parsed [ 0 ].tint [ 1 ] != 0.0f || math::abs ( parsed [ 1 ].roughness - 0.3f ) > 1e-6f ) {

		report.add ( L"finishes do not parse into material, texture and normal map fields" );

		return false;

	}

	render::trace_scene soup;
	base::random random;

	random.seed ( 77 );

	for ( int32_t t = 0; t < 1500; t++ ) {

		float base_point [ 3 ] = { random.unit ( ) * 40.0f - 20.0f, random.unit ( ) * 40.0f - 20.0f, random.unit ( ) * 40.0f - 20.0f };

		for ( int32_t c = 0; c < 3; c++ ) {

			for ( int32_t k = 0; k < 3; k++ )
				soup.positions.push ( base_point [ k ] + random.unit ( ) * 3.0f - 1.5f );

			soup.indices.push ( static_cast < uint32_t > ( t * 3 + c ) );

		}

		soup.triangle_materials.push ( 0 );

	}

	render::build_trace_bvh ( soup );

	if ( !render::check_trace_bvh ( soup ) ) {

		report.add ( L"the trace tree does not hold every triangle exactly once inside its boxes" );

		return false;

	}

	for ( int32_t r = 0; r < 600; r++ ) {

		render::trace_ray ray;
		math::vec3 direction = math::normalize ( math::vec3 ( random.unit ( ) - 0.5f, random.unit ( ) - 0.5f, random.unit ( ) - 0.5f ) );

		for ( int32_t k = 0; k < 3; k++ )
			ray.origin [ k ] = random.unit ( ) * 60.0f - 30.0f;

		ray.direction [ 0 ] = direction.x;
		ray.direction [ 1 ] = direction.y;
		ray.direction [ 2 ] = direction.z;
		render::prepare_ray ( ray );

		float brute = render::trace_far;

		for ( int32_t t = 0; t < render::trace_triangle_count ( soup ); t++ ) {

			const float* p0 = soup.positions.data ( ) + static_cast < size_t > ( soup.indices [ static_cast < size_t > ( t * 3 ) ] ) * 3;
			const float* p1 = soup.positions.data ( ) + static_cast < size_t > ( soup.indices [ static_cast < size_t > ( t * 3 + 1 ) ] ) * 3;
			const float* p2 = soup.positions.data ( ) + static_cast < size_t > ( soup.indices [ static_cast < size_t > ( t * 3 + 2 ) ] ) * 3;
			math::vec3 e1 ( p1 [ 0 ] - p0 [ 0 ], p1 [ 1 ] - p0 [ 1 ], p1 [ 2 ] - p0 [ 2 ] );
			math::vec3 e2 ( p2 [ 0 ] - p0 [ 0 ], p2 [ 1 ] - p0 [ 1 ], p2 [ 2 ] - p0 [ 2 ] );
			math::vec3 p = math::cross ( direction, e2 );
			float det = math::dot ( e1, p );

			if ( math::abs ( det ) < 1e-14f )
				continue;

			math::vec3 s ( ray.origin [ 0 ] - p0 [ 0 ], ray.origin [ 1 ] - p0 [ 1 ], ray.origin [ 2 ] - p0 [ 2 ] );
			float u = math::dot ( s, p ) / det;
			math::vec3 q = math::cross ( s, e1 );
			float v = math::dot ( direction, q ) / det;
			float t_hit = math::dot ( e2, q ) / det;

			if ( u >= 0.0f && v >= 0.0f && u + v <= 1.0f && t_hit > 1e-5f && t_hit < 1000.0f )
				brute = base::min ( brute, t_hit );

		}

		render::trace_hit hit;

		ray.limit = 1000.0f;

		bool found = render::trace_closest ( soup, ray, hit );

		if ( found != ( brute < render::trace_far ) || ( found && math::abs ( hit.distance - brute ) > 1e-3f * ( 1.0f + brute ) ) || found != render::trace_any ( soup, ray ) ) {

			report.add ( L"the trace tree and a brute-force search disagree on a ray" );

			return false;

		}

	}

	render::trace_scene plane;
	const float quad [ 12 ] = { -50.0f, -50.0f, 0.0f, 50.0f, -50.0f, 0.0f, 50.0f, 50.0f, 0.0f, -50.0f, 50.0f, 0.0f };
	const uint32_t quad_indices [ 6 ] = { 0, 1, 2, 0, 2, 3 };

	for ( float value : quad )
		plane.positions.push ( value );

	for ( int32_t v = 0; v < 4; v++ ) {

		plane.normals.push ( 0.0f );
		plane.normals.push ( 0.0f );
		plane.normals.push ( 1.0f );

	}

	for ( uint32_t index : quad_indices )
		plane.indices.push ( index );

	plane.triangle_materials.push ( 0 );
	plane.triangle_materials.push ( 0 );

	render::trace_material& grey = plane.materials.emplace ( );

	for ( int32_t k = 0; k < 3; k++ )
		grey.color [ k ] = 0.5f;

	grey.roughness = 1.0f;
	render::build_trace_bvh ( plane );

	const float origin [ 3 ] = { 0.0f, 0.0f, 0.0f };
	const float above [ 3 ] = { 0.0f, 0.0f, 400.0f };
	const float white [ 3 ] = { 1.0f, 1.0f, 1.0f };

	studio_light ( plane, origin, above, 8.0f, 8.0f, white, 1.0f );

	render::trace_surface surface;

	for ( int32_t k = 0; k < 3; k++ )
		surface.albedo [ k ] = 0.5f;

	surface.normal [ 2 ] = 1.0f;
	surface.geometric [ 2 ] = 1.0f;
	surface.roughness = 1.0f;

	const float wo [ 3 ] = { 0.0f, 0.0f, 1.0f };
	double sum = 0.0;

	for ( int32_t s = 0; s < 4096; s++ ) {

		float out [ 3 ];

		render::direct_light ( plane, surface, wo, random, out );
		sum += static_cast < double > ( out [ 1 ] );

	}

	float measured = static_cast < float > ( sum / 4096.0 );
	float diffuse = 0.5f * 0.96f / 3.14159265f;

	if ( measured < diffuse * 0.97f || measured > diffuse * 1.25f ) {

		report.add ( L"a grey plane under a unit light does not reflect albedo over pi" );

		return false;

	}

	render::trace_scene stage;
	const float box [ 8 ] [ 3 ] = { { -5, -5, 0 }, { 5, -5, 0 }, { 5, 5, 0 }, { -5, 5, 0 }, { -5, -5, 10 }, { 5, -5, 10 }, { 5, 5, 10 }, { -5, 5, 10 } };
	const uint32_t faces [ 36 ] = { 0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7, 0, 1, 5, 0, 5, 4, 1, 2, 6, 1, 6, 5, 2, 3, 7, 2, 7, 6, 3, 0, 4, 3, 4, 7 };

	for ( int32_t v = 0; v < 8; v++ )
		for ( int32_t k = 0; k < 3; k++ )
			stage.positions.push ( box [ v ] [ k ] );

	for ( uint32_t index : faces )
		stage.indices.push ( index );

	for ( int32_t t = 0; t < 12; t++ )
		stage.triangle_materials.push ( 0 );

	stage.materials.emplace ( );
	render::build_trace_bvh ( stage );

	const float center [ 3 ] = { 0.0f, 0.0f, 5.0f };
	const float key [ 3 ] = { 0.0f, 30.0f, 30.0f };

	studio_light ( stage, center, key, 6.0f, 6.0f, white, 3.0f );

	render::trace_settings settings;
	render::trace_camera camera;

	settings.width = 64;
	settings.height = 48;
	settings.samples = 16;
	settings.threads = 4;
	settings.denoise = false;
	settings.ground_radius = 400.0f;
	camera.eye [ 0 ] = 60.0f;
	camera.eye [ 2 ] = 40.0f;
	camera.target [ 2 ] = 3.0f;
	camera.field = 0.9f;

	base::list < uint8_t > first;
	base::list < uint8_t > second;

	render::render_trace ( stage, settings, camera, first );
	render::render_trace ( stage, settings, camera, second );

	if ( first.count ( ) != 64 * 48 * 4 || first.count ( ) != second.count ( ) ) {

		report.add ( L"the path tracer did not fill the image" );

		return false;

	}

	for ( int32_t i = 0; i < first.count ( ); i++ ) {

		if ( first [ static_cast < size_t > ( i ) ] != second [ static_cast < size_t > ( i ) ] ) {

			report.add ( L"two renders with the same seed differ" );

			return false;

		}

	}

	auto floor_light = [ & ] ( float x, float y ) {

		render::trace_ray ray;
		render::trace_surface hit;

		ray.origin [ 0 ] = x;
		ray.origin [ 1 ] = y;
		ray.origin [ 2 ] = 50.0f;
		ray.direction [ 2 ] = -1.0f;
		render::prepare_ray ( ray );

		if ( !render::surface_at ( stage, settings, ray, hit ) || !hit.floor )
			return -1.0f;

		const float up [ 3 ] = { 0.0f, 0.0f, 1.0f };
		float total = 0.0f;

		for ( int32_t s = 0; s < 512; s++ ) {

			float out [ 3 ];

			render::direct_light ( stage, hit, up, random, out );
			total += out [ 1 ];

		}

		return total / 512.0f;

	};

	float shaded = floor_light ( 0.0f, -9.0f );
	float lit = floor_light ( 0.0f, 9.0f );

	if ( shaded < 0.0f || lit <= 0.0f || shaded > lit * 0.2f ) {

		report.add ( L"the floor behind a box is not in its shadow" );

		return false;

	}

	return true;

}

bool models::editor::model_render ( const wchar_t* path, const studio_request& request, base::writer& note ) {

	model_refresh_display ( );

	if ( model_display.vertices.empty ( ) || !path || !*path ) {

		note.add ( L"Open a model and give a .png, .mp4 or folder path." );

		return false;

	}

	if ( request.width < 16 || request.height < 16 || request.width > studio_size_limit || request.height > studio_size_limit || request.samples < 1 || request.samples > studio_sample_limit || request.frames < 1 || request.frames > studio_frame_limit ) {

		note.add ( L"Size must be 16 to 4096 pixels, samples 1 to 4096 and frames 1 to 1800." );

		return false;

	}

	bool video = base::ends_with_folded ( path, L".mp4" );
	bool still = request.frames == 1 && base::ends_with_folded ( path, L".png" );

	if ( video && ( ( request.width & 1 ) || ( request.height & 1 ) ) ) {

		note.add ( L"Video sizes must be even." );

		return false;

	}

	base::text name;
	int32_t clip_frames = 0;
	float fps = 30.0f;
	bool loops = true;
	bool clip = request.animate && model_current_clip ( name, clip_frames, fps, loops ) && clip_frames > 0;
	render::trace_scene scene;
	base::list < int32_t > slots;
	base::list < float > world;
	base::list < float > posed;
	base::list < uint8_t > pixels;
	render::video_writer writer;
	int32_t triangles = 0;
	float bounds [ 6 ] = { };

	if ( video && !render::video_begin ( writer, request.width, request.height, studio_fps ) ) {

		note.add ( L"The video could not be started." );

		return false;

	}

	for ( int32_t f = 0; f < request.frames; f++ ) {

		const base::list < float >* source = nullptr;

		if ( clip ) {

			int32_t frame = request.first_frame + f * base::max ( request.frame_step, 1 );

			frame = loops ? frame % clip_frames : base::min ( frame, clip_frames - 1 );
			model_frame_pose ( frame, world );
			model_refresh_display ( );
			assets::skin_vertices ( model_display, world, posed );
			source = &posed;

		} else if ( ( model_animating ( ) || model_ik_active ) && model_skinned.count ( ) == model_display.vertices.count ( ) * stage::mesh_vertex_floats )
			source = &model_skinned;

		if ( f == 0 )
			model_trace_materials ( request, scene, slots );

		model_trace_geometry ( source, slots, scene );
		triangles = render::trace_triangle_count ( scene );

		render::trace_settings settings;
		render::trace_camera camera;
		float turn = request.frames > 1 ? request.turn * static_cast < float > ( f ) / static_cast < float > ( request.frames ) : 0.0f;

		model_trace_frame ( request, turn, scene, bounds, f > 0, settings, camera );
		settings.seed = static_cast < uint64_t > ( f + 1 );

		if ( !render::render_trace ( scene, settings, camera, pixels ) ) {

			note.add ( L"The render failed." );

			return false;

		}

		if ( video )
			render::video_frame ( writer, pixels.data ( ) );
		else {

			base::writer target;
			base::writer native;

			if ( still )
				target.add ( path );
			else {

				base::writer number;

				number.number ( f + 1 );
				target.add ( path ).add ( L"\\frame_" );

				for ( int32_t pad = number.size ( ); pad < 4; pad++ )
					target.add ( L'0' );

				target.add ( number.text ( ) ).add ( L".png" );

			}

			disk::native_path ( target.text ( ), native );
			disk::make_folders ( native.text ( ) );

			if ( !render::write_png ( native.text ( ), pixels.data ( ), request.width, request.height ) ) {

				note.add ( L"Could not write " ).add ( native.text ( ) );

				return false;

			}

		}

	}

	if ( video ) {

		base::list < uint8_t > file;
		base::writer native;

		render::video_finish ( writer, file );
		disk::native_path ( path, native );
		disk::make_folders ( native.text ( ) );

		if ( !disk::write_bytes ( native.text ( ), file ) ) {

			note.add ( L"Could not write " ).add ( native.text ( ) );

			return false;

		}

	}

	if ( clip ) {

		model_anim_frame = -1;
		model_skin_pending = true;

	}

	note.add ( L"Rendered " ).number ( request.frames ).add ( request.frames == 1 ? L" frame" : L" frames" ).add ( L" at " ).number ( request.width ).add ( L"\x00D7" ).number ( request.height ).add ( L", " ).number ( request.samples ).add ( L" samples, " ).number ( triangles ).add ( L" triangles, " ).number ( scene.materials.count ( ) ).add ( L" materials to " ).add ( path );
	redraw ( 2 );

	return true;

}