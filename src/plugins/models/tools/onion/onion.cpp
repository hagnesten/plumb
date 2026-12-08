#include "plugins/models/tools/onion/onion.h"
#include "plugins/models/views/viewport/viewport.h"
#include "base/strings/strings.h"

void models::onion_frames ( int32_t current, int32_t frames, int32_t step, int32_t count, bool loops, base::list < int32_t >& out ) {

	out.clear ( );

	if ( frames <= 1 || step <= 0 || count <= 0 )
		return;

	for ( int32_t k = 1; k <= count && k <= onion_count_limit; k++ )
		for ( int32_t side = -1; side <= 1; side += 2 ) {

			int32_t frame = current + side * k * step;

			if ( loops )
				frame = ( ( frame % frames ) + frames ) % frames;
			else if ( frame < 0 || frame >= frames )
				continue;

			if ( frame != current )
				out.push ( frame );

		}

}

void models::editor::build_onion_overlay ( ) {

	base::text name;
	int32_t frames = 0;
	float fps = 30.0f;
	bool loops = true;

	if ( model_onion_step <= 0 || !model_animating ( ) || !model_current_clip ( name, frames, fps, loops ) )
		return;

	base::list < int32_t > picked;
	base::list < float > world;

	onion_frames ( model_anim_frame < 0 ? 0 : model_anim_frame, frames, model_onion_step, model_onion_count, loops, picked );

	for ( int32_t k = 0; k < picked.count ( ); k++ ) {

		model_frame_pose ( picked [ static_cast < size_t > ( k ) ], world );

		if ( world.count ( ) != model_mesh.bones.count ( ) * 16 )
			continue;

		render::color tint = ink ( k % 2 == 0 ? tone::INK_SOFT : tone::ACCENT );

		for ( int32_t b = 0; b < model_mesh.bones.count ( ); b++ ) {

			int32_t parent = model_mesh.bones [ static_cast < size_t > ( b ) ].parent;

			if ( parent >= 0 && parent < model_mesh.bones.count ( ) )
				push_overlay_line ( model_lines, world.data ( ) + static_cast < size_t > ( parent ) * 16 + 12, world.data ( ) + static_cast < size_t > ( b ) * 16 + 12, tint );

		}

	}

}

bool models::editor::model_set_onion ( int32_t step, int32_t count, base::writer& note ) {

	model_onion_step = step < 0 ? 0 : step;
	model_onion_count = count < 1 ? 1 : count > onion_count_limit ? onion_count_limit : count;
	model_overlay_pick = -2;
	redraw ( 2 );

	if ( !model_onion_step )
		note.add ( L"Onion skin off" );
	else
		note.add ( L"Onion skin: " ).number ( model_onion_count ).add ( model_onion_count == 1 ? L" pose" : L" poses" ).add ( L" each way, " ).number ( model_onion_step ).add ( model_onion_step == 1 ? L" frame apart" : L" frames apart" );

	return true;

}