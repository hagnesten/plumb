#include "plugins/shared/stage/stage.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"
#include "base/clock/clock.h"

int32_t stage::particle_stage::texture ( const wchar_t* name, assets::texture_sheet& sheet, bool alpha_from_rgb ) {

	sheet = assets::texture_sheet ( );

	if ( !name || !*name )
		return -1;

	base::writer key;

	key.add ( name ).add ( alpha_from_rgb ? L"|rgb-alpha" : L"" );

	for ( int32_t i = 0; i < textures.count ( ); i++ ) {

		if ( !base::compare_folded ( textures [ static_cast < size_t > ( i ) ].get ( ), key.text ( ) ) ) {

			sheet = sheets [ static_cast < size_t > ( i ) ];

			return maps [ static_cast < size_t > ( i ) ].pixels.empty ( ) ? -1 : i;

		}

	}

	if ( textures.count ( ) >= particle_puff_slot )
		return -1;

	textures.push ( base::text ( key.text ( ) ) );
	maps.emplace ( );
	sheets.emplace ( );

	int32_t slot = textures.count ( ) - 1;
	base::list < uint8_t > bytes;
	assets::vtex_layout layout;

	if ( source && source->read_bytes ( base::writer ( ).add ( name ).add ( base::ends_with_folded ( name, L"_c" ) ? L"" : L"_c" ).text ( ), bytes ) && assets::read_vtex_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) )
		assets::read_vtex_sheet ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, sheets [ static_cast < size_t > ( slot ) ] );

	if ( source )
		source->read_map ( name, maps [ static_cast < size_t > ( slot ) ] );

	model_map& map = maps [ static_cast < size_t > ( slot ) ];

	if ( alpha_from_rgb && map.format != 9 && !bytes.empty ( ) ) {

		assets::texture_image image;
		base::text problem;
		int32_t mip = 0;

		while ( mip + 1 < layout.info.mips && assets::vtex_level_width ( layout, mip ) > particle_decode_limit )
			mip++;

		if ( assets::decode_vtex_image ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, mip, 0, image, problem ) ) {

			assets::texture_display ( image, assets::channel_red | assets::channel_green | assets::channel_blue | assets::channel_alpha, 0.0f, map.pixels );
			map.width = image.width;
			map.height = image.height;
			map.format = 9;

		}

	}

	if ( alpha_from_rgb && map.format == 9 )
		for ( int32_t at = 0; at + 3 < map.pixels.count ( ); at += 4 ) {

			uint8_t* pixel = &map.pixels [ static_cast < size_t > ( at ) ];
			int32_t bright = base::max ( base::max ( pixel [ 0 ], pixel [ 1 ] ), pixel [ 2 ] );

			pixel [ 3 ] = static_cast < uint8_t > ( bright * pixel [ 3 ] / 255 );

		}

	sheet = sheets [ static_cast < size_t > ( slot ) ];
	revision++;

	return maps [ static_cast < size_t > ( slot ) ].pixels.empty ( ) ? -1 : slot;

}

void stage::frame_particles ( const float* bounds, render::orbit_camera& camera ) {

	const float fallback [ 6 ] = { -64.0f, -64.0f, -64.0f, 64.0f, 64.0f, 64.0f };
	float reach = 0.0f;

	for ( int32_t i = 0; i < 3; i++ )
		bounds = bounds [ i + 3 ] <= bounds [ i ] ? fallback : bounds;

	for ( int32_t i = 0; i < 3; i++ )
		reach = base::max ( reach, bounds [ i + 3 ] - bounds [ i ] );

	camera = render::orbit_camera ( );
	camera.center [ 0 ] = ( bounds [ 0 ] + bounds [ 3 ] ) * 0.5f;
	camera.center [ 1 ] = ( bounds [ 2 ] + bounds [ 5 ] ) * 0.5f;
	camera.center [ 2 ] = -( bounds [ 1 ] + bounds [ 4 ] ) * 0.5f;
	camera.distance = base::clamp ( reach * 1.6f, 40.0f, 6000.0f );
	camera.pitch = 0.25f;

}

int32_t stage::particle_stage::model ( const wchar_t* path ) {

	if ( !path || !*path )
		return -1;

	for ( int32_t i = 0; i < model_names.count ( ); i++ )
		if ( !base::compare_folded ( model_names [ static_cast < size_t > ( i ) ].get ( ), path ) )
			return models [ static_cast < size_t > ( i ) ].vertices.empty ( ) ? -1 : i;

	if ( model_names.count ( ) >= particle_model_limit )
		return -1;

	model_names.push ( base::text ( path ) );
	models.emplace ( );
	model_maps.emplace ( );

	int32_t index = model_names.count ( ) - 1;
	assets::model_mesh& mesh = models [ static_cast < size_t > ( index ) ];
	base::list < uint8_t > bytes;
	base::text problem;

	if ( source && source->read_bytes ( base::writer ( ).add ( path ).add ( base::ends_with_folded ( path, L"_c" ) ? L"" : L"_c" ).text ( ), bytes ) && !assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), mesh, problem ) )
		mesh = assets::model_mesh ( );

	for ( const assets::model_part& part : mesh.parts ) {

		base::list < uint8_t > material;
		base::text color;

		if ( part.material.empty ( ) || !source || !source->read_bytes ( base::writer ( ).add ( part.material.get ( ) ).add ( base::ends_with_folded ( part.material.get ( ), L"_c" ) ? L"" : L"_c" ).text ( ), material ) )
			continue;

		if ( assets::material_texture ( material.data ( ), static_cast < uint64_t > ( material.count ( ) ), color ) )
			source->read_map ( color.get ( ), model_maps [ static_cast < size_t > ( index ) ] );

		break;

	}

	model_revision++;

	return mesh.vertices.empty ( ) ? -1 : index;

}

bool stage::particle_stage::model_ready ( const wchar_t* path ) const {

	for ( int32_t i = 0; path && i < model_names.count ( ); i++ )
		if ( !base::compare_folded ( model_names [ static_cast < size_t > ( i ) ].get ( ), path ) )
			return !models [ static_cast < size_t > ( i ) ].vertices.empty ( );

	return false;

}

int32_t stage::particle_stage::model_mesh ( const assets::particle_scene& scene, base::list < float >& packed, base::list < uint32_t >& indices, base::list < int32_t >& parts ) const {

	int32_t vertex_total = 0;
	int32_t stand_found = -1;

	for ( int32_t i = 0; !stand_in.empty ( ) && i < model_names.count ( ) && stand_found < 0; i++ )
		stand_found = !base::compare_folded ( model_names [ static_cast < size_t > ( i ) ].get ( ), stand_in.get ( ) ) && !models [ static_cast < size_t > ( i ) ].vertices.empty ( ) ? i : -1;

	if ( stand_found >= 0 && stand_in_control >= 0 && stand_in_control < assets::particle_control_limit ) {

		const assets::model_mesh& mesh = models [ static_cast < size_t > ( stand_found ) ];
		const float* at = scene.control [ stand_in_control ];
		int32_t first = indices.count ( );

		for ( const assets::model_vertex& vertex : mesh.vertices ) {

			packed.push ( at [ 0 ] + vertex.position [ 0 ] );
			packed.push ( at [ 2 ] + vertex.position [ 1 ] );
			packed.push ( -at [ 1 ] + vertex.position [ 2 ] );
			packed.push ( vertex.normal [ 0 ] );
			packed.push ( vertex.normal [ 1 ] );
			packed.push ( vertex.normal [ 2 ] );
			packed.push ( vertex.uv [ 0 ] );
			packed.push ( vertex.uv [ 1 ] );

		}

		for ( const assets::model_part& part : mesh.parts ) {

			if ( !( part.lod_mask & 1u ) || !( part.group_mask & mesh.default_groups ) )
				continue;

			for ( uint32_t k = 0; k < part.index_count && part.first_index + k < static_cast < uint32_t > ( mesh.indices.count ( ) ); k++ )
				indices.push ( mesh.indices [ static_cast < size_t > ( part.first_index + k ) ] );

		}

		vertex_total += mesh.vertices.count ( );

		if ( indices.count ( ) > first ) {

			parts.push ( first );
			parts.push ( indices.count ( ) - first );
			parts.push ( stand_found );

		}

	}

	for ( const assets::particle_instance& instance : scene.instances ) {

		if ( instance.entry < 0 || instance.entry >= scene.entries.count ( ) )
			continue;

		const assets::particle_entry& entry = scene.entries [ static_cast < size_t > ( instance.entry ) ];

		if ( entry.hidden )
			continue;

		for ( const assets::particle_renderer& renderer : entry.system.renderers ) {

			int32_t found = -1;

			if ( renderer.off )
				continue;

			for ( int32_t i = 0; renderer.draw == assets::particle_draw::MODELS && i < model_names.count ( ) && found < 0; i++ )
				found = !base::compare_folded ( model_names [ static_cast < size_t > ( i ) ].get ( ), renderer.model.get ( ) ) && !models [ static_cast < size_t > ( i ) ].vertices.empty ( ) ? i : -1;

			if ( found < 0 )
				continue;

			const assets::model_mesh& mesh = models [ static_cast < size_t > ( found ) ];

			for ( const assets::particle& item : instance.particles ) {

				if ( vertex_total + mesh.vertices.count ( ) > particle_model_vertex_limit )
					break;

				float scale = renderer.ignore_radius ? 1.0f : item.radius;
				float degrees [ 3 ] = { item.pitch / assets::particle_degrees, item.yaw / assets::particle_degrees, item.roll / assets::particle_degrees };
				float m [ 9 ] = { };
				uint32_t base_vertex = static_cast < uint32_t > ( vertex_total );

				assets::particle_angle_matrix ( degrees, m );

				for ( const assets::model_vertex& vertex : mesh.vertices ) {

					float local [ 3 ] = { vertex.position [ 0 ] * scale, -vertex.position [ 2 ] * scale, vertex.position [ 1 ] * scale };
					float turned [ 3 ] = { vertex.normal [ 0 ], -vertex.normal [ 2 ], vertex.normal [ 1 ] };
					float world [ 3 ] = { };
					float normal [ 3 ] = { };

					for ( int32_t r = 0; r < 3; r++ ) {

						world [ r ] = item.position [ r ] + m [ r * 3 ] * local [ 0 ] + m [ r * 3 + 1 ] * local [ 1 ] + m [ r * 3 + 2 ] * local [ 2 ];
						normal [ r ] = m [ r * 3 ] * turned [ 0 ] + m [ r * 3 + 1 ] * turned [ 1 ] + m [ r * 3 + 2 ] * turned [ 2 ];

					}

					packed.push ( world [ 0 ] );
					packed.push ( world [ 2 ] );
					packed.push ( -world [ 1 ] );
					packed.push ( normal [ 0 ] );
					packed.push ( normal [ 2 ] );
					packed.push ( -normal [ 1 ] );
					packed.push ( vertex.uv [ 0 ] );
					packed.push ( vertex.uv [ 1 ] );

				}

				vertex_total += mesh.vertices.count ( );

				int32_t first = indices.count ( );
				uint64_t groups = mesh.default_groups;

				if ( renderer.submodel_field >= 0 && mesh.mesh_groups.count ( ) > 1 ) {

					float value [ 3 ] = { };

					if ( assets::particle_field_read ( item, renderer.submodel_field, value ) > 0 )
						groups = 1ull << ( static_cast < uint32_t > ( base::max ( value [ 0 ], 0.0f ) ) % static_cast < uint32_t > ( base::min ( mesh.mesh_groups.count ( ), 64 ) ) );

				}

				for ( const assets::model_part& part : mesh.parts ) {

					if ( !( part.lod_mask & 1u ) || !( part.group_mask & groups ) )
						continue;

					for ( uint32_t k = 0; k < part.index_count && part.first_index + k < static_cast < uint32_t > ( mesh.indices.count ( ) ); k++ )
						indices.push ( mesh.indices [ static_cast < size_t > ( part.first_index + k ) ] + base_vertex );

				}

				if ( indices.count ( ) > first ) {

					parts.push ( first );
					parts.push ( indices.count ( ) - first );
					parts.push ( found );

				}

			}

		}

	}

	return vertex_total;

}

void stage::particle_stage::forget ( ) {

	textures.clear ( );
	maps.clear ( );
	sheets.clear ( );
	model_names.clear ( );
	models.clear ( );
	model_maps.clear ( );
	model_revision++;
	revision++;

}

void stage::particle_stage::restart ( assets::particle_scene& scene, particle_player& player ) {

	assets::reset_particle_scene ( scene );
	player.clock = 0.0;
	player.carry = 0.0f;

}

void stage::particle_stage::step ( assets::particle_scene& scene, particle_player& player ) {

	double now = kit ? kit->clock : 0.0;
	double elapsed = player.clock > 0.0 ? base::min ( now - player.clock, 0.25 ) : 0.0;

	player.clock = now;

	if ( !player.playing )
		return;

	player.carry += static_cast < float > ( elapsed ) * player.speed;

	int32_t steps = 0;
	double started = base::seconds ( );

	while ( player.carry >= assets::particle_step && steps < 30 ) {

		assets::step_particle_scene ( scene, assets::particle_step );
		player.carry -= assets::particle_step;
		steps++;

	}

	if ( steps > 0 ) {

		step_seconds = ( base::seconds ( ) - started ) / static_cast < double > ( steps );
		steps_taken += steps;

	}

	if ( player.loop && assets::live_particles ( scene ) == 0 && scene.time > 0.5f ) {

		bool waiting = false;

		for ( const assets::particle_instance& instance : scene.instances )
			waiting = waiting || !instance.started || scene.time < instance.delay;

		if ( !waiting )
			restart ( scene, player );

	}

}

void stage::particle_stage::slots ( assets::particle_scene& scene ) {

	for ( assets::particle_entry& entry : scene.entries ) {

		if ( entry.slots.count ( ) == entry.system.renderers.count ( ) )
			continue;

		entry.sheets.resize ( static_cast < size_t > ( entry.system.renderers.count ( ) ) );
		entry.slots.resize ( static_cast < size_t > ( entry.system.renderers.count ( ) ) );

		for ( int32_t r = 0; r < entry.system.renderers.count ( ); r++ ) {

			assets::particle_renderer& renderer = entry.system.renderers [ static_cast < size_t > ( r ) ];
			if ( renderer.draw == assets::particle_draw::MODELS )
				model ( renderer.model.get ( ) );

			int32_t slot = texture ( renderer.texture.get ( ), entry.sheets [ static_cast < size_t > ( r ) ], renderer.alpha_from_rgb );

			if ( slot < 0 ) {

				slot = particle_puff_slot;
				renderer.overbright = base::min ( renderer.overbright, particle_puff_brightness );

			}

			entry.slots [ static_cast < size_t > ( r ) ] = slot;

		}

	}

}

void stage::particle_stage::render ( assets::particle_scene& scene, particle_player& player, const render::orbit_camera& camera, const scene_frame& frame, render::color background ) {

	if ( !kit || !kit->gpu )
		return;

	plugin::host* gpu = kit->gpu;

	if ( gpu->scene_claim ( this ) ) {

		uploaded = -1;
		model_uploaded = -1;

	}

	if ( model_uploaded != model_revision ) {

		for ( int32_t slot = 0; slot < plugin::scene_material_slots; slot++ ) {

			const model_map* map = slot < model_maps.count ( ) ? &model_maps [ static_cast < size_t > ( slot ) ] : nullptr;

			if ( map && !map->pixels.empty ( ) )
				gpu->scene_texture ( slot * plugin::scene_map_count, map->pixels.data ( ), map->width, map->height, map->format );
			else
				gpu->scene_texture ( slot * plugin::scene_map_count, nullptr, 0, 0, 0 );

			for ( int32_t m = 1; m < plugin::scene_map_count; m++ )
				gpu->scene_texture ( slot * plugin::scene_map_count + m, nullptr, 0, 0, 0 );

			gpu->scene_material_flags ( slot, 0 );

		}

		model_uploaded = model_revision;

	}

	upload_textures ( );

	base::list < float > vertices;
	base::list < int32_t > batches;

	build_quads ( scene, player, camera, vertices, batches );

	base::list < float > mesh_vertices;
	base::list < uint32_t > mesh_indices;
	base::list < int32_t > mesh_parts;
	int32_t mesh_count = model_mesh ( scene, mesh_vertices, mesh_indices, mesh_parts );

	if ( mesh_count > 0 && !mesh_indices.empty ( ) && gpu->scene_mesh ( mesh_vertices.data ( ), mesh_count, mesh_indices.data ( ), mesh_indices.count ( ) ) ) {

		gpu->scene_parts ( mesh_parts.data ( ), mesh_parts.count ( ) / 3 );
		gpu->scene_show_mesh ( true );

	} else
		gpu->scene_show_mesh ( false );
	gpu->scene_lines ( overlay.data ( ), overlay.count ( ) / stage::overlay_floats );
	gpu->particle_upload ( vertices.data ( ), vertices.count ( ) / assets::particle_vertex_floats, batches.data ( ), batches.count ( ) / assets::particle_batch_ints );
	gpu->scene_render ( frame.matrix, frame.light, frame.eye, frame.width, frame.height, background );
	kit->redraw ( 2 );

}

void stage::particle_stage::upload_textures ( ) {

	if ( !kit || !kit->gpu || uploaded == revision )
		return;

	plugin::host* gpu = kit->gpu;

	for ( int32_t slot = 0; slot < particle_puff_slot; slot++ ) {

		const model_map* map = slot < maps.count ( ) ? &maps [ static_cast < size_t > ( slot ) ] : nullptr;

		if ( map && !map->pixels.empty ( ) )
			gpu->particle_texture ( slot, map->pixels.data ( ), map->width, map->height, map->format );
		else
			gpu->particle_texture ( slot, nullptr, 0, 0, 0 );

	}

	base::list < uint8_t > puff;

	assets::particle_puff_texture ( particle_puff_size, puff );
	gpu->particle_texture ( particle_puff_slot, puff.data ( ), particle_puff_size, particle_puff_size, 9 );
	uploaded = revision;

}

void stage::particle_stage::build_quads ( assets::particle_scene& scene, particle_player& player, const render::orbit_camera& camera, base::list < float >& vertices, base::list < int32_t >& batches ) {

	step ( scene, player );

	float direction [ 3 ] = { };

	render::orbit_direction ( camera, direction );

	float forward [ 3 ] = { -direction [ 0 ], -direction [ 1 ], -direction [ 2 ] };
	float right [ 3 ] = { -math::cos ( camera.yaw ), 0.0f, math::sin ( camera.yaw ) };
	float up [ 3 ] = { right [ 1 ] * forward [ 2 ] - right [ 2 ] * forward [ 1 ], right [ 2 ] * forward [ 0 ] - right [ 0 ] * forward [ 2 ], right [ 0 ] * forward [ 1 ] - right [ 1 ] * forward [ 0 ] };

	if ( up [ 1 ] < 0.0f )
		for ( int32_t i = 0; i < 3; i++ )
			up [ i ] = -up [ i ];

	assets::particle_quads ( scene, right, up, forward, vertices, batches );

	float fade = ghost_fade;

	for ( base::list < assets::particle_instance >& ghost : ghosts ) {

		base::list < float > ghost_vertices;
		base::list < int32_t > ghost_batches;
		int32_t offset = vertices.count ( ) / assets::particle_vertex_floats;

		scene.instances.swap ( ghost );
		assets::particle_quads ( scene, right, up, forward, ghost_vertices, ghost_batches );
		scene.instances.swap ( ghost );

		for ( int32_t i = 8; i < ghost_vertices.count ( ); i += assets::particle_vertex_floats )
			ghost_vertices [ static_cast < size_t > ( i ) ] *= fade;

		for ( float value : ghost_vertices )
			vertices.push ( value );

		for ( int32_t i = 0; i < ghost_batches.count ( ); i++ )
			batches.push ( ghost_batches [ static_cast < size_t > ( i ) ] + ( i % assets::particle_batch_ints == 0 ? offset : 0 ) );

		fade *= 0.6f;

	}

	quads = vertices.count ( ) / assets::particle_vertex_floats / 6;

}