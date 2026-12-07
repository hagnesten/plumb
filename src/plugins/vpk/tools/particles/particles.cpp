#include "plugins/vpk/tools/particles/particles.h"
#include "plugins/shared/effect_load/effect_load.h"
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

	if ( !stage::load_effect ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ), *this, assets_particles ) )
		return false;

	assets_stage.slots ( assets_particles );

	stage::frame_particles ( assets_particles.entries [ 0 ].system.bounds, assets_camera );
	assets_has_particles = true;
	assets_stage.restart ( assets_particles, assets_player );

	return true;

}