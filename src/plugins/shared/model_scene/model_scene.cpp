#include "plugins/shared/model_scene/model_scene.h"
#include "assets/vmat/vmat.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool stage::read_material ( texture_source& source, const wchar_t* material, model_texture& out ) {

	out = model_texture ( );
	out.material.set ( material ? material : L"" );

	if ( !material || !*material )
		return false;

	base::list < uint8_t > bytes;
	base::text texture;

	if ( !source.read_bytes ( base::writer ( ).add ( material ).add ( base::ends_with_folded ( material, L"_c" ) ? L"" : L"_c" ).text ( ), bytes ) )
		return false;

	assets::material_info info;

	if ( assets::read_material ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), info ) ) {

		const wchar_t* names [ 3 ] [ 2 ] = { { L"g_tNormal", L"g_tNormalRoughness" }, { L"g_tMetalness", L"g_tRoughness" }, { L"g_tAmbientOcclusion", L"g_tAmbientOcclusion" } };
		const int32_t bits [ 3 ] = { plugin::scene_flag_normal, plugin::scene_flag_material, plugin::scene_flag_occlusion };

		for ( int32_t m = 0; m < 3; m++ ) {

			for ( const assets::material_param& param : info.params ) {

				bool first = base::same_text ( param.name.get ( ), names [ m ] [ 0 ] );
				bool second = base::same_text ( param.name.get ( ), names [ m ] [ 1 ] );

				if ( ( !first && !second ) || !source.read_map ( param.value.get ( ), out.maps [ m ] ) )
					continue;

				out.flags |= bits [ m ];

				if ( m == 0 && out.maps [ m ].hemi )
					out.flags |= plugin::scene_flag_hemi;

				if ( m == 0 && out.maps [ m ].format == 5 )
					out.flags |= plugin::scene_flag_two_channel;

				if ( m == 1 && ( second || out.maps [ m ].format == 4 ) )
					out.flags |= plugin::scene_flag_rough_only;

				break;

			}

		}

	}

	if ( !assets::material_texture ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), texture ) )
		return false;

	model_map color;

	if ( !source.read_map ( texture.get ( ), color ) )
		return false;

	out.pixels = base::move ( color.pixels );
	out.width = color.width;
	out.height = color.height;
	out.format = color.format;

	return true;

}

void stage::frame_model ( const assets::model_mesh& mesh, float aspect, render::orbit_camera& camera ) {

	float half [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		half [ i ] = ( mesh.high [ i ] - mesh.low [ i ] ) * 0.5f;
		camera.center [ i ] = ( mesh.high [ i ] + mesh.low [ i ] ) * 0.5f;

	}

	float sine = 0.0f;
	float cosine = 1.0f;

	math::sin_cos ( camera.field * 0.5f, sine, cosine );

	float vertical = cosine > 0.0f ? sine / cosine : 1.0f;
	float horizontal = vertical * base::max ( aspect, 0.2f );
	float across = math::sqrt ( half [ 0 ] * half [ 0 ] + half [ 2 ] * half [ 2 ] );

	camera.distance = base::max ( base::max ( across / horizontal, half [ 1 ] / vertical ), 1.0f ) * model_frame_margin;
	camera.yaw = 0.6f;
	camera.pitch = 0.3f;

}

void stage::prepare_frame ( const render::orbit_camera& camera, math::rect view, float dpi, scene_frame& out ) {

	float aspect = view.h > 1.0f ? view.w / view.h : 1.0f;
	float near_plane = base::max ( camera.distance * 0.01f, 0.05f );
	float far_plane = camera.distance * 20.0f + 100.0f;

	render::orbit_matrix ( camera, aspect, near_plane, far_plane, out.matrix, out.eye );

	float to_eye [ 3 ] = { out.eye [ 0 ] - camera.center [ 0 ], out.eye [ 1 ] - camera.center [ 1 ], out.eye [ 2 ] - camera.center [ 2 ] };

	out.light [ 0 ] = to_eye [ 0 ] + to_eye [ 2 ] * 0.6f;
	out.light [ 1 ] = camera.distance * 0.9f;
	out.light [ 2 ] = to_eye [ 2 ] - to_eye [ 0 ] * 0.6f;
	out.width = base::min ( static_cast < int32_t > ( view.w * dpi * 2.0f ), 4096 );
	out.height = base::min ( static_cast < int32_t > ( view.h * dpi * 2.0f ), 4096 );

}

bool stage::project_point ( const scene_frame& frame, math::rect view, const float* point, math::vec2& out ) {

	const float* m = frame.matrix;
	float x = point [ 0 ] * m [ 0 ] + point [ 1 ] * m [ 4 ] + point [ 2 ] * m [ 8 ] + m [ 12 ];
	float y = point [ 0 ] * m [ 1 ] + point [ 1 ] * m [ 5 ] + point [ 2 ] * m [ 9 ] + m [ 13 ];
	float w = point [ 0 ] * m [ 3 ] + point [ 1 ] * m [ 7 ] + point [ 2 ] * m [ 11 ] + m [ 15 ];

	if ( w <= 1e-4f )
		return false;

	out = math::vec2 ( view.x + ( x / w * 0.5f + 0.5f ) * view.w, view.y + ( 0.5f - y / w * 0.5f ) * view.h );

	return true;

}

void stage::transform_point ( const float* matrix, const float* point, float* out ) {

	for ( int32_t i = 0; i < 3; i++ )
		out [ i ] = point [ 0 ] * matrix [ i ] + point [ 1 ] * matrix [ 4 + i ] + point [ 2 ] * matrix [ 8 + i ] + matrix [ 12 + i ];

}

int32_t stage::model_scene::material_slot ( const wchar_t* material ) {

	for ( int32_t i = 0; i < textures.count ( ); i++ )
		if ( !base::compare_folded ( textures [ static_cast < size_t > ( i ) ].material.get ( ), material ) )
			return i;

	if ( textures.count ( ) >= model_slot_limit )
		return -1;

	model_texture& made = textures.emplace ( );

	if ( source )
		read_material ( *source, material, made );
	else
		made.material.set ( material ? material : L"" );

	textures_revision++;

	return textures.count ( ) - 1;

}

void stage::model_scene::parts ( const assets::model_mesh& mesh, uint32_t lod_bit, uint64_t groups, base::list < int32_t >& triples ) {

	triples.clear ( );

	for ( const assets::model_part& part : mesh.parts ) {

		if ( !( part.lod_mask & lod_bit ) || !( part.group_mask & groups ) || !part.index_count )
			continue;

		triples.push ( static_cast < int32_t > ( part.first_index ) );
		triples.push ( static_cast < int32_t > ( part.index_count ) );
		triples.push ( material_slot ( part.material.get ( ) ) );

	}

}

void stage::model_scene::forget ( ) {

	textures.clear ( );
	textures_revision++;
	textures_uploaded = -1;
	mesh_uploaded = -1;
	lines_uploaded = -1;

}

void stage::model_scene::render ( plugin::host& gpu, const void* owner, const assets::model_mesh& mesh, int32_t mesh_revision, uint32_t lod_bit, uint64_t groups, const scene_frame& frame, render::color background, const base::list < float >& lines, int32_t lines_revision, particle_stage* effects, const base::list < float >* quads, const base::list < int32_t >* batches ) {

	if ( gpu.scene_claim ( owner ) ) {

		textures_uploaded = -1;
		mesh_uploaded = -1;
		lines_uploaded = -1;

		if ( effects )
			effects->uploaded = -1;

	}

	gpu.scene_show_mesh ( true );

	if ( effects )
		effects->upload_textures ( );

	if ( quads && batches && !quads->empty ( ) )
		gpu.particle_upload ( quads->data ( ), quads->count ( ) / assets::particle_vertex_floats, batches->data ( ), batches->count ( ) / assets::particle_batch_ints );
	else
		gpu.particle_upload ( nullptr, 0, nullptr, 0 );

	if ( mesh_uploaded != mesh_revision ) {

		base::list < float > packed;

		packed.reserve ( static_cast < size_t > ( mesh.vertices.count ( ) ) * mesh_vertex_floats );

		for ( const assets::model_vertex& vertex : mesh.vertices ) {

			for ( int32_t i = 0; i < 3; i++ )
				packed.push ( vertex.position [ i ] );

			for ( int32_t i = 0; i < 3; i++ )
				packed.push ( vertex.normal [ i ] );

			packed.push ( vertex.uv [ 0 ] );
			packed.push ( vertex.uv [ 1 ] );

		}

		gpu.scene_mesh ( packed.data ( ), mesh.vertices.count ( ), mesh.indices.data ( ), mesh.indices.count ( ) );
		mesh_uploaded = mesh_revision;
		mesh_uploads++;

	}

	base::list < int32_t > triples;

	parts ( mesh, lod_bit, groups, triples );

	if ( textures_uploaded != textures_revision ) {

		for ( int32_t slot = 0; slot < plugin::scene_material_slots - 1; slot++ ) {

			int32_t base_slot = slot * plugin::scene_map_count;
			const model_texture* item = slot < textures.count ( ) ? &textures [ static_cast < size_t > ( slot ) ] : nullptr;

			if ( item && !item->pixels.empty ( ) )
				gpu.scene_texture ( base_slot, item->pixels.data ( ), item->width, item->height, item->format );
			else
				gpu.scene_texture ( base_slot, nullptr, 0, 0, 0 );

			for ( int32_t m = 0; m < 3; m++ ) {

				const model_map* map = item ? &item->maps [ m ] : nullptr;

				if ( map && !map->pixels.empty ( ) )
					gpu.scene_texture ( base_slot + 1 + m, map->pixels.data ( ), map->width, map->height, map->format );
				else
					gpu.scene_texture ( base_slot + 1 + m, nullptr, 0, 0, 0 );

			}

			gpu.scene_material_flags ( slot, item ? item->flags : 0 );

		}

		textures_uploaded = textures_revision;

	}

	if ( lines_uploaded != lines_revision ) {

		gpu.scene_lines ( lines.data ( ), lines.count ( ) / overlay_floats );
		lines_uploaded = lines_revision;

	}

	gpu.scene_parts ( triples.data ( ), triples.count ( ) / 3 );
	gpu.scene_render ( frame.matrix, frame.light, frame.eye, frame.width, frame.height, background );

}