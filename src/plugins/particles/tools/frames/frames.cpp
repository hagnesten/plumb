#include "plugins/particles/tools/frames/frames.h"
#include "plugins/particles/tools/save/save.h"
#include "render/png/png.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

bool particles::editor::editor_export_begin ( int32_t kind, const wchar_t* target ) {

	if ( editor_exporting || !target || !*target )
		return false;

	if ( kind == static_cast < int32_t > ( export_kind::MP4 ) && !render::video_begin ( editor_video, export_width, export_height, export_fps ) )
		return false;

	float seconds = editor_loop_out > editor_loop_in && editor_loop_in >= 0.0f ? editor_loop_out : editor_timeline_end ( );

	editor_export_kind = kind;
	editor_export_target.set ( target );
	editor_export_total = base::clamp ( static_cast < int32_t > ( seconds * static_cast < float > ( export_fps ) + 0.999f ), 1, export_frame_limit );
	editor_export_frame = 0;
	editor_export_playing = editor_player.playing;
	editor_player.playing = false;
	editor_exporting = true;
	editor_seek ( 0.0f );
	editor_save_note = base::text ( L"Exporting\x2026" );
	redraw ( 2 );

	return true;

}

void particles::editor::editor_export_capture ( ) {

	if ( !editor_exporting || !gpu )
		return;

	int32_t width = 0;
	int32_t height = 0;

	editor_export_pixels.resize ( static_cast < size_t > ( export_width ) * static_cast < size_t > ( export_height ) * 4 );

	if ( !gpu->scene_read ( editor_export_pixels.data ( ), editor_export_pixels.count ( ), width, height ) || width != export_width || height != export_height ) {

		redraw ( 2 );

		return;

	}

	if ( editor_export_kind == static_cast < int32_t > ( export_kind::PNG ) ) {

		base::writer path;
		base::writer number;

		number.number ( editor_export_frame + 1 );
		path.add ( editor_export_target.get ( ) ).add ( L"\\frame_" );

		for ( int32_t pad = number.size ( ); pad < 4; pad++ )
			path.add ( L'0' );

		path.add ( number.text ( ) ).add ( L".png" );
		make_folders ( path.text ( ) );
		render::write_png ( path.text ( ), editor_export_pixels.data ( ), width, height );

	} else
		render::video_frame ( editor_video, editor_export_pixels.data ( ) );

	editor_export_frame++;

	if ( editor_export_frame < editor_export_total ) {

		editor_seek ( static_cast < float > ( editor_export_frame ) / static_cast < float > ( export_fps ) );
		editor_save_note = base::text ( base::writer ( ).add ( L"Exporting frame " ).number ( editor_export_frame ).add ( L" of " ).number ( editor_export_total ).text ( ) );
		redraw ( 2 );

		return;

	}

	bool written = true;

	if ( editor_export_kind == static_cast < int32_t > ( export_kind::MP4 ) ) {

		base::list < uint8_t > file;

		render::video_finish ( editor_video, file );
		written = write_bytes ( editor_export_target.get ( ), file );
		editor_video = render::video_writer ( );

	}

	editor_exporting = false;
	editor_player.playing = editor_export_playing;
	editor_save_note = base::text ( base::writer ( ).add ( written ? L"Exported " : L"Could not write " ).number ( editor_export_total ).add ( L" frames at " ).number ( export_width ).add ( L"\x00D7" ).number ( export_height ).add ( L" to " ).add ( editor_export_target.get ( ) ).text ( ) );
	log ( written ? plugin::note::GOOD : plugin::note::FAIL, editor_save_note.get ( ) );

}