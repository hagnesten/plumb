#include "plugins/vpk/tools/particles/particles.h"
#include "base/clock/clock.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

bool vpk::browser::assets_load_particles ( int32_t index ) {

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

	for ( int32_t at = 0; at < assets_particles.entries.count ( ) && assets_particles.entries.count ( ) < stage::particle_entry_limit; at++ ) {

		base::list < base::text > wanted;

		for ( const assets::particle_child& child : assets_particles.entries [ static_cast < size_t > ( at ) ].system.children )
			wanted.push ( child.path );

		for ( const base::text& path : wanted ) {

			bool known = false;
			base::writer compiled;

			compiled.add ( path.get ( ) ).add ( base::ends_with_folded ( path.get ( ), L"_c" ) ? L"" : L"_c" );

			for ( const assets::particle_entry& entry : assets_particles.entries )
				known = known || !base::compare_folded ( entry.path.get ( ), compiled.text ( ) ) || !base::compare_folded ( entry.path.get ( ), path.get ( ) );

			if ( known || assets_particles.entries.count ( ) >= stage::particle_entry_limit )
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
	assets_stage.slots ( assets_particles );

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
	assets_stage.restart ( assets_particles, assets_player );

	return true;

}