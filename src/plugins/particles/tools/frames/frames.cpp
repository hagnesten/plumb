#include "plugins/particles/tools/frames/frames.h"
#include "plugins/particles/tools/save/save.h"
#include "render/png/png.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/utility/utility.h"

void particles::export_halve ( const uint8_t* bgra, int32_t width, int32_t height, base::list < uint8_t >& out ) {

	int32_t half_w = width / export_clip_scale;
	int32_t half_h = height / export_clip_scale;

	out.resize ( static_cast < size_t > ( half_w ) * static_cast < size_t > ( half_h ) * 4 );

	for ( int32_t y = 0; y < half_h; y++ ) {

		for ( int32_t x = 0; x < half_w; x++ ) {

			for ( int32_t k = 0; k < 4; k++ ) {

				int32_t sum = 0;

				for ( int32_t dy = 0; dy < export_clip_scale; dy++ )
					for ( int32_t dx = 0; dx < export_clip_scale; dx++ )
						sum += bgra [ ( static_cast < size_t > ( y * export_clip_scale + dy ) * static_cast < size_t > ( width ) + static_cast < size_t > ( x * export_clip_scale + dx ) ) * 4 + static_cast < size_t > ( k ) ];

				out [ ( static_cast < size_t > ( y ) * static_cast < size_t > ( half_w ) + static_cast < size_t > ( x ) ) * 4 + static_cast < size_t > ( k ) ] = static_cast < uint8_t > ( sum / ( export_clip_scale * export_clip_scale ) );

			}

		}

	}

}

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

		base::writer native;

		native_path ( path.text ( ), native );
		make_folders ( native.text ( ) );
		render::write_png ( native.text ( ), editor_export_pixels.data ( ), width, height );

	} else if ( editor_export_kind == static_cast < int32_t > ( export_kind::APNG ) )
		export_halve ( editor_export_pixels.data ( ), width, height, editor_clip_frames.emplace ( ) );
	else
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

	} else if ( editor_export_kind == static_cast < int32_t > ( export_kind::APNG ) ) {

		base::list < uint8_t > file;

		render::encode_apng ( editor_clip_frames, export_width / export_clip_scale, export_height / export_clip_scale, 1000 / export_fps, file );
		written = write_bytes ( editor_export_target.get ( ), file );
		editor_clip_frames.clear ( );

	}

	editor_exporting = false;
	editor_player.playing = editor_export_playing;
	editor_save_note = base::text ( base::writer ( ).add ( written ? L"Exported " : L"Could not write " ).number ( editor_export_total ).add ( L" frames at " ).number ( export_width ).add ( L"\x00D7" ).number ( export_height ).add ( L" to " ).add ( editor_export_target.get ( ) ).text ( ) );
	log ( written ? plugin::note::GOOD : plugin::note::FAIL, editor_save_note.get ( ) );

}