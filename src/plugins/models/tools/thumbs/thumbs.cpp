#include "plugins/models/tools/thumbs/thumbs.h"
#include "base/strings/strings.h"

void models::shrink_into_atlas ( const uint8_t* bgra, int32_t width, int32_t height, int32_t slot, base::list < uint8_t >& atlas ) {

	if ( atlas.count ( ) != thumb_atlas * thumb_atlas * 4 ) {

		atlas.resize_raw ( static_cast < size_t > ( thumb_atlas ) * thumb_atlas * 4 );

		for ( int32_t i = 0; i < atlas.count ( ); i++ )
			atlas [ static_cast < size_t > ( i ) ] = 0;

	}

	int32_t origin_x = ( slot % thumb_columns ) * thumb_cell;
	int32_t origin_y = ( slot / thumb_columns ) * thumb_cell;
	int32_t step_x = base::max ( 1, width / thumb_cell );
	int32_t step_y = base::max ( 1, height / thumb_cell );

	for ( int32_t y = 0; y < thumb_cell; y++ )
		for ( int32_t x = 0; x < thumb_cell; x++ ) {

			uint32_t sum [ 4 ] = { };
			int32_t samples = 0;

			for ( int32_t dy = 0; dy < step_y; dy++ )
				for ( int32_t dx = 0; dx < step_x; dx++ ) {

					int32_t sx = x * step_x + dx;
					int32_t sy = y * step_y + dy;

					if ( sx >= width || sy >= height )
						continue;

					const uint8_t* at = bgra + ( static_cast < size_t > ( sy ) * width + sx ) * 4;

					for ( int32_t k = 0; k < 4; k++ )
						sum [ k ] += at [ k ];

					samples++;

				}

			uint8_t* target = atlas.data ( ) + ( static_cast < size_t > ( origin_y + y ) * thumb_atlas + origin_x + x ) * 4;

			for ( int32_t k = 0; k < 4; k++ )
				target [ k ] = static_cast < uint8_t > ( samples ? sum [ k ] / static_cast < uint32_t > ( samples ) : 0 );

			target [ 3 ] = 255;

		}

}

int32_t models::editor::model_thumb_slot ( int32_t entry ) const {

	for ( int32_t s = 0; s < model_thumb_entries.count ( ); s++ )
		if ( model_thumb_entries [ static_cast < size_t > ( s ) ] == entry )
			return s;

	return -1;

}

void models::editor::model_thumb_render ( ) {

	services::archive_access* archive = archive_service ( );

	if ( !gpu || !archive || model_thumb_wanted < 0 )
		return;

	base::list < uint8_t > bytes;
	base::text problem;

	if ( !archive->extract ( model_thumb_wanted, bytes ) || !assets::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), model_thumb_mesh, problem ) || model_thumb_mesh.vertices.empty ( ) ) {

		model_thumb_failed.push ( model_thumb_wanted );
		model_thumb_wanted = -1;
		redraw ( 2 );

		return;

	}

	render::orbit_camera camera;
	stage::scene_frame frame;
	base::list < float > no_lines;

	stage::frame_model ( model_thumb_mesh, 1.0f, camera );
	stage::prepare_frame ( camera, math::rect ( 0.0f, 0.0f, static_cast < float > ( thumb_cell ), static_cast < float > ( thumb_cell ) ), 1.0f, frame );
	model_thumb_stage.source = archive;
	model_thumb_revision++;
	gpu->scene_mode ( plugin::scene_view::LIT );
	model_thumb_stage.render ( *gpu, this, model_thumb_mesh, model_thumb_revision, 1u, model_thumb_mesh.default_groups, frame, ink ( tone::SUNKEN ), no_lines, -1 - model_thumb_revision, nullptr, nullptr, nullptr );

	int32_t width = 0;
	int32_t height = 0;

	model_turn_pixels.resize ( static_cast < size_t > ( frame.width ) * static_cast < size_t > ( frame.height ) * 4 );

	if ( gpu->scene_read ( model_turn_pixels.data ( ), model_turn_pixels.count ( ), width, height ) && width == frame.width && height == frame.height ) {

		int32_t slot = model_thumb_next % thumb_slots;

		model_thumb_next++;

		while ( model_thumb_entries.count ( ) <= slot )
			model_thumb_entries.push ( -1 );

		model_thumb_entries [ static_cast < size_t > ( slot ) ] = model_thumb_wanted;
		shrink_into_atlas ( model_turn_pixels.data ( ), width, height, slot, model_thumb_atlas );
		gpu->picture_upload ( model_thumb_atlas.data ( ), thumb_atlas, thumb_atlas );

	} else
		model_thumb_failed.push ( model_thumb_wanted );

	model_thumb_wanted = -1;
	model_stage.mesh_uploaded = -1;
	model_stage.textures_uploaded = -1;
	model_stage.lines_uploaded = -1;
	redraw ( 2 );

}