#include "plugins/materials/views/preview/preview.h"
#include "base/math/math.h"

void materials::editor::draw_material_preview ( math::rect view ) {

	plugin::painter& c = paint ( );
	uint64_t id = make_id ( "material_preview" );
	plugin::widget& orbit = state ( id );

	if ( view.w < 8.0f || view.h < 8.0f )
		return;

	interact ( id, view, orbit );
	scroll_region ( id, view );

	if ( preview_frame_pending ) {

		stage::frame_model ( preview_mesh, view.w / view.h, preview_camera );
		preview_frame_pending = false;

	}

	if ( active_id ( ) == id && mouse_down && !press_event ) {

		preview_camera.yaw -= ( mouse.x - preview_drag_from.x ) * preview_drag_speed;
		preview_camera.pitch = base::clamp ( preview_camera.pitch + ( mouse.y - preview_drag_from.y ) * preview_drag_speed, -1.5f, 1.5f );
		redraw ( 2 );

	}

	preview_drag_from = mouse;

	float wheel = take_wheel ( id );

	if ( wheel != 0.0f ) {

		preview_camera.distance = base::clamp ( preview_camera.distance * math::exp ( -wheel * preview_zoom_step ), 0.5f, 100000.0f );
		redraw ( 2 );

	}

	stage::prepare_frame ( preview_camera, view, dpi, preview_frame );
	preview_wanted = true;

	if ( gpu ) {

		float middle [ 3 ] = { };

		gpu->scene_mode ( plugin::scene_view::LIT );
		gpu->scene_shadow_bounds ( middle, 60.0f, true );

	}

	c.scene ( view, 0.0f, 1.0f );

	if ( orbit.hover > 0.5f )
		cursor ( plugin::pointer::HAND );

}

bool materials::editor::wants_scene ( ) const {

	return preview_wanted;

}

void materials::editor::render_scene ( ) {

	if ( !preview_wanted || !gpu )
		return;

	preview_wanted = false;
	sync ( );
	preview_bytes.archive = archive_service ( );
	preview_stage.source = &preview_bytes;

	int32_t slot = preview_stage.material_slot ( material.path.get ( ) );

	if ( slot >= 0 && slot < preview_stage.textures.count ( ) && preview_stage.textures [ static_cast < size_t > ( slot ) ].pixels.empty ( ) ) {

		stage::model_texture& flat = preview_stage.textures [ static_cast < size_t > ( slot ) ];

		flat.pixels.clear ( );

		for ( int32_t k = 0; k < 4; k++ )
			flat.pixels.push ( 255 );

		preview_bytes.tint_pixels ( flat.pixels );
		flat.width = 1;
		flat.height = 1;
		flat.format = preview_bgra_format;
		preview_stage.textures_revision++;

	}

	preview_stage.render ( *gpu, this, preview_mesh, preview_mesh_revision, 1u, ~0ull, preview_frame, ink ( tone::SUNKEN ), preview_lines, 0 );

}

void materials::editor::lost_device ( ) {

	preview_stage.textures_uploaded = -1;
	preview_stage.mesh_uploaded = -1;
	preview_stage.lines_uploaded = -1;

}