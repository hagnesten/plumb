#include "plugins/models/tools/turntable/turntable.h"
#include "plugins/shared/disk/disk.h"
#include "render/png/png.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::editor::model_turntable_begin ( const wchar_t* target, int32_t frames, bool video, base::writer& note ) {

	if ( model_turning || model_mesh.vertices.empty ( ) || !target || !*target || frames < 1 || frames > turntable_frame_limit ) {

		note.add ( L"Open a model and give a folder (PNG) or an .mp4 path, with 1 to 720 frames." );

		return false;

	}

	if ( video && !render::video_begin ( model_video, turntable_width, turntable_height, turntable_fps ) ) {

		note.add ( L"The video could not be started." );

		return false;

	}

	model_turn_video = video;
	model_turn_target = base::text ( target );
	model_turn_total = frames;
	model_turn_frame = 0;
	model_turn_yaw = model_camera.yaw;
	model_turning = true;
	model_save_note = base::text ( L"Turning\x2026" );
	redraw ( 2 );
	note.add ( L"Turntable started: " ).number ( frames ).add ( L" frames to " ).add ( target );

	return true;

}

void models::editor::model_turntable_capture ( ) {

	if ( !model_turning || !gpu )
		return;

	int32_t width = 0;
	int32_t height = 0;

	model_turn_pixels.resize ( static_cast < size_t > ( turntable_width ) * static_cast < size_t > ( turntable_height ) * 4 );

	if ( !gpu->scene_read ( model_turn_pixels.data ( ), model_turn_pixels.count ( ), width, height ) || width != turntable_width || height != turntable_height ) {

		redraw ( 2 );

		return;

	}

	if ( model_turn_video )
		render::video_frame ( model_video, model_turn_pixels.data ( ) );
	else {

		base::writer path;
		base::writer number;
		base::writer native;

		number.number ( model_turn_frame + 1 );
		path.add ( model_turn_target.get ( ) ).add ( L"\\turn_" );

		for ( int32_t pad = number.size ( ); pad < 4; pad++ )
			path.add ( L'0' );

		path.add ( number.text ( ) ).add ( L".png" );
		disk::native_path ( path.text ( ), native );
		disk::make_folders ( native.text ( ) );
		render::write_png ( native.text ( ), model_turn_pixels.data ( ), width, height );

	}

	model_turn_frame++;

	if ( model_turn_frame < model_turn_total ) {

		model_save_note = base::text ( base::writer ( ).add ( L"Turntable frame " ).number ( model_turn_frame ).add ( L" of " ).number ( model_turn_total ).text ( ) );
		redraw ( 2 );

		return;

	}

	bool written = true;

	if ( model_turn_video ) {

		base::list < uint8_t > file;

		render::video_finish ( model_video, file );
		written = disk::write_bytes ( model_turn_target.get ( ), file );
		model_video = render::video_writer ( );

	}

	model_turning = false;
	model_camera.yaw = model_turn_yaw;
	model_save_note = base::text ( base::writer ( ).add ( written ? L"Turntable written: " : L"Could not write " ).number ( model_turn_total ).add ( L" frames at " ).number ( turntable_width ).add ( L"\x00D7" ).number ( turntable_height ).add ( L" to " ).add ( model_turn_target.get ( ) ).text ( ) );
	redraw ( 2 );

}