#include "ui/tools/assets/particles/particles.h"
#include "base/clock/clock.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

int32_t ui::app::assets_particle_texture ( const wchar_t* texture, assets::texture_sheet& sheet ) {

	sheet = assets::texture_sheet ( );

	if ( !texture || !*texture )
		return -1;

	for ( int32_t i = 0; i < assets_particle_textures.count ( ); i++ ) {

		if ( !base::compare_folded ( assets_particle_textures [ static_cast < size_t > ( i ) ].get ( ), texture ) ) {

			sheet = assets_particle_sheets [ static_cast < size_t > ( i ) ];

			return assets_particle_maps [ static_cast < size_t > ( i ) ].pixels.empty ( ) ? -1 : i;

		}

	}

	if ( assets_particle_textures.count ( ) >= particle_puff_slot )
		return -1;

	assets_particle_textures.push ( base::text ( texture ) );
	assets_particle_maps.emplace ( );
	assets_particle_sheets.emplace ( );

	int32_t slot = assets_particle_textures.count ( ) - 1;
	int32_t entry = assets_find_entry ( base::writer ( ).add ( texture ).add ( base::ends_with_folded ( texture, L"_c" ) ? L"" : L"_c" ).text ( ) );
	base::list < uint8_t > bytes;
	assets::vtex_layout layout;

	if ( entry >= 0 && assets::extract_asset ( assets_archive, entry, bytes ) && assets::read_vtex_layout ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout ) )
		assets::read_vtex_sheet ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), layout, assets_particle_sheets [ static_cast < size_t > ( slot ) ] );

	assets_read_map ( texture, assets_particle_maps [ static_cast < size_t > ( slot ) ] );
	sheet = assets_particle_sheets [ static_cast < size_t > ( slot ) ];
	assets_particle_revision++;

	return assets_particle_maps [ static_cast < size_t > ( slot ) ].pixels.empty ( ) ? -1 : slot;

}

bool ui::app::assets_load_particles ( int32_t index ) {

	assets_has_particles = false;
	assets_particles = assets::particle_scene ( );
	assets_particle_scroll = scroller ( );

	if ( index < 0 || index >= assets_archive.entries.count ( ) )
		return false;

	assets::particle_entry& root = assets_particles.entries.emplace ( );

	root.path.set ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ) );

	if ( !assets::load_particle_system ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), root.system ) ) {

		assets_particles.entries.clear ( );

		return false;

	}

	for ( int32_t at = 0; at < assets_particles.entries.count ( ) && assets_particles.entries.count ( ) < particle_entry_limit; at++ ) {

		base::list < base::text > wanted;

		for ( const assets::particle_child& child : assets_particles.entries [ static_cast < size_t > ( at ) ].system.children )
			wanted.push ( child.path );

		for ( const base::text& path : wanted ) {

			bool known = false;
			base::writer compiled;

			compiled.add ( path.get ( ) ).add ( base::ends_with_folded ( path.get ( ), L"_c" ) ? L"" : L"_c" );

			for ( const assets::particle_entry& entry : assets_particles.entries )
				known = known || !base::compare_folded ( entry.path.get ( ), compiled.text ( ) ) || !base::compare_folded ( entry.path.get ( ), path.get ( ) );

			if ( known || assets_particles.entries.count ( ) >= particle_entry_limit )
				continue;

			int32_t child_entry = assets_find_entry ( compiled.text ( ) );
			base::list < uint8_t > bytes;
			assets::particle_entry loaded;

			if ( child_entry < 0 || !assets::extract_asset ( assets_archive, child_entry, bytes ) || !assets::load_particle_system ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), loaded.system ) )
				continue;

			loaded.path.set ( path.get ( ) );
			assets_particles.entries.push ( static_cast < assets::particle_entry&& > ( loaded ) );

		}

	}

	assets_particles.entries [ 0 ].path.set ( L"" );
	particle_slots ( assets_particles );

	const float* bounds = assets_particles.entries [ 0 ].system.bounds;
	float reach = 0.0f;

	for ( int32_t i = 0; i < 3; i++ )
		reach = base::max ( reach, bounds [ i + 3 ] - bounds [ i ] );

	assets_camera = render::orbit_camera ( );
	assets_camera.center [ 0 ] = ( bounds [ 0 ] + bounds [ 3 ] ) * 0.5f;
	assets_camera.center [ 1 ] = ( bounds [ 2 ] + bounds [ 5 ] ) * 0.5f;
	assets_camera.center [ 2 ] = -( bounds [ 1 ] + bounds [ 4 ] ) * 0.5f;
	assets_camera.distance = base::clamp ( reach * 1.6f, 40.0f, 6000.0f );
	assets_camera.pitch = 0.25f;
	assets_has_particles = true;
	particle_restart ( assets_particles, assets_player );

	return true;

}

void ui::app::particle_restart ( assets::particle_scene& scene, particle_player& player ) {

	assets::reset_particle_scene ( scene );
	player.clock = 0.0;
	player.carry = 0.0f;

}

void ui::app::particle_step ( assets::particle_scene& scene, particle_player& player ) {

	double now = clock;
	double elapsed = player.clock > 0.0 ? base::min ( now - player.clock, 0.25 ) : 0.0;

	player.clock = now;

	if ( !player.playing )
		return;

	player.carry += static_cast < float > ( elapsed ) * player.speed;

	int32_t steps = 0;

	while ( player.carry >= assets::particle_step && steps < 30 ) {

		assets::step_particle_scene ( scene, assets::particle_step );
		player.carry -= assets::particle_step;
		steps++;

	}

	if ( player.loop && assets::live_particles ( scene ) == 0 && scene.time > 0.5f ) {

		bool waiting = false;

		for ( const assets::particle_instance& instance : scene.instances )
			waiting = waiting || !instance.started || scene.time < instance.delay;

		if ( !waiting )
			particle_restart ( scene, player );

	}

}

void ui::app::particle_slots ( assets::particle_scene& scene ) {

	for ( assets::particle_entry& entry : scene.entries ) {

		if ( entry.slots.count ( ) == entry.system.renderers.count ( ) )
			continue;

		entry.sheets.resize ( static_cast < size_t > ( entry.system.renderers.count ( ) ) );
		entry.slots.resize ( static_cast < size_t > ( entry.system.renderers.count ( ) ) );

		for ( int32_t r = 0; r < entry.system.renderers.count ( ); r++ ) {

			assets::particle_renderer& renderer = entry.system.renderers [ static_cast < size_t > ( r ) ];
			int32_t slot = assets_particle_texture ( renderer.texture.get ( ), entry.sheets [ static_cast < size_t > ( r ) ] );

			if ( slot < 0 ) {

				slot = particle_puff_slot;
				renderer.overbright = base::min ( renderer.overbright, particle_puff_brightness );

			}

			entry.slots [ static_cast < size_t > ( r ) ] = slot;

		}

	}

}

void ui::app::particle_render ( assets::particle_scene& scene, particle_player& player, const render::orbit_camera& camera, bool dark ) {

	if ( assets_particle_uploaded != assets_particle_revision ) {

		for ( int32_t slot = 0; slot < particle_puff_slot; slot++ ) {

			const model_map* map = slot < assets_particle_maps.count ( ) ? &assets_particle_maps [ static_cast < size_t > ( slot ) ] : nullptr;

			if ( map && !map->pixels.empty ( ) )
				gpu->particle_texture ( slot, map->pixels.data ( ), map->width, map->height, map->format );
			else
				gpu->particle_texture ( slot, nullptr, 0, 0, 0 );

		}

		base::list < uint8_t > puff;

		assets::particle_puff_texture ( particle_puff_size, puff );
		gpu->particle_texture ( particle_puff_slot, puff.data ( ), particle_puff_size, particle_puff_size, 9 );

		assets_particle_uploaded = assets_particle_revision;

	}

	particle_step ( scene, player );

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
	gpu->scene_show_mesh ( false );
	gpu->particle_upload ( vertices.data ( ), vertices.count ( ) / assets::particle_vertex_floats, batches.data ( ), batches.count ( ) / assets::particle_batch_ints );
	gpu->scene_render ( scene_matrix, scene_light, scene_eye, scene_width, scene_height, dark ? render::color ( 0.085f, 0.09f, 0.1f ) : ink ( tone::SUNKEN ) );
	pending = base::max ( pending, 2 );

}