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

void stage::particle_stage::forget ( ) {

	textures.clear ( );
	maps.clear ( );
	sheets.clear ( );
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

	if ( gpu->scene_claim ( this ) )
		uploaded = -1;

	if ( uploaded != revision ) {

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

	step ( scene, player );

	float direction [ 3 ] = { };

	render::orbit_direction ( camera, direction );

	float forward [ 3 ] = { -direction [ 0 ], -direction [ 1 ], -direction [ 2 ] };
	float right [ 3 ] = { -math::cos ( camera.yaw ), 0.0f, math::sin ( camera.yaw ) };
	float up [ 3 ] = { right [ 1 ] * forward [ 2 ] - right [ 2 ] * forward [ 1 ], right [ 2 ] * forward [ 0 ] - right [ 0 ] * forward [ 2 ], right [ 0 ] * forward [ 1 ] - right [ 1 ] * forward [ 0 ] };
	base::list < float > vertices;
	base::list < int32_t > batches;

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
	gpu->scene_show_mesh ( false );
	gpu->scene_lines ( overlay.data ( ), overlay.count ( ) / stage::overlay_floats );
	gpu->particle_upload ( vertices.data ( ), vertices.count ( ) / assets::particle_vertex_floats, batches.data ( ), batches.count ( ) / assets::particle_batch_ints );
	gpu->scene_render ( frame.matrix, frame.light, frame.eye, frame.width, frame.height, background );
	kit->redraw ( 2 );

}