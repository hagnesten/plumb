#include "plugins/vpk/views/sound/sound.h"
#include "plugins/vpk/tools/sound/sound.h"
#include "plugins/vpk/views/browser/browser.h"
#include "ui/style/icons/icons.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

void vpk::sound_time_text ( base::writer& out, double seconds ) {

	int64_t hundredths = static_cast < int64_t > ( seconds * 100.0 + 0.5 );
	int64_t minutes = hundredths / 6000;
	int64_t rest = hundredths % 6000;

	out.number ( minutes ).add ( L":" );

	if ( rest < 1000 )
		out.add ( L"0" );

	out.number ( rest / 100 ).add ( L"." );

	if ( rest % 100 < 10 )
		out.add ( L"0" );

	out.number ( rest % 100 );

}

void vpk::browser::draw_sound_view ( math::rect body ) {

	plugin::painter& c = paint ( );
	math::rect bar ( body.x, body.y, body.w, metric::field + 8.0f );
	math::rect foot ( body.x, body.bottom ( ) - metric::list_row - 6.0f, body.w, metric::list_row + 6.0f );
	math::rect view ( body.x, bar.bottom ( ), body.w, foot.y - bar.bottom ( ) );
	float cy = bar.center ( ).y;
	int64_t frames = assets::sound_frames ( assets_pcm );
	double rate = static_cast < double > ( base::max ( assets_pcm.rate, 1 ) );
	bool playing = assets_audio.device != 0;
	int64_t position = assets_sound_position ( );

	playing = assets_audio.device != 0;

	if ( playing )
		redraw ( 2 );

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( foot, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( foot.x, foot.y, foot.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.fill ( view, 0.0f, ink ( tone::SUNKEN ) );

	base::writer info;

	info.add ( assets::vsnd_format_name ( assets_vsnd.format ) );

	if ( assets_vsnd.format != assets::vsnd_format::GRAPH ) {

		info.add ( L", " ).number ( assets_vsnd.rate ).add ( L" Hz, " ).number ( assets_vsnd.channels ).add ( assets_vsnd.channels == 1 ? L" channel, " : L" channels, " ).number ( assets_vsnd.sample_count ).add ( L" samples, " ).fixed ( assets_vsnd.duration, 2 ).add ( L" s" );

		if ( assets_vsnd.loop_start >= 0 )
			info.add ( L", loops from " ).number ( assets_vsnd.loop_start );

		info.add ( L", " ).number ( static_cast < int64_t > ( assets_vsnd.payload_size ) ).add ( L" bytes of audio" );

	}

	if ( !assets_vsnd.container.empty ( ) )
		info.add ( L", " ).add ( assets_vsnd.container.get ( ) );

	c.text ( info.text ( ), render::font::SMALL, math::vec2 ( foot.x + 12.0f, foot.center ( ).y ), ink ( tone::INK_FAINT ), render::align::LEFT, foot.w - 24.0f );

	if ( !assets_has_pcm ) {

		const wchar_t* why = assets_vsnd.format == assets::vsnd_format::GRAPH ? L"This is a sound graph with no audio of its own. Its nodes are listed under Data." : L"This sound could not be decoded.";

		c.text ( why, render::font::SMALL, math::vec2 ( view.x + 14.0f, view.y + 16.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, view.w - 28.0f );

		return;

	}

	float x = bar.x + 10.0f + assets_tool_button * 0.5f;

	if ( icon_button ( make_id ( "sound_play" ), math::vec2 ( x, cy ), assets_tool_button, playing ? icons::PAUSE : icons::PLAY, 11.0f, playing ? L"Pause" : L"Play" ) ) {

		if ( playing )
			assets_sound_stop ( );
		else
			assets_sound_play ( assets_play_at );

		playing = assets_audio.device != 0;
		position = assets_sound_position ( );

	}

	x += assets_tool_button;

	if ( icon_button ( make_id ( "sound_rewind" ), math::vec2 ( x, cy ), assets_tool_button, icons::BACK, 11.0f, L"Back to the start" ) ) {

		if ( playing )
			assets_sound_play ( 0 );
		else
			assets_play_at = 0;

		position = 0;

	}

	x += assets_tool_button;

	if ( assets_play_loop )
		c.fill ( math::rect ( x - assets_tool_button * 0.5f, cy - assets_tool_button * 0.5f, assets_tool_button, assets_tool_button ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "sound_loop" ), math::vec2 ( x, cy ), assets_tool_button, icons::REFRESH, 11.0f, assets_play_loop ? L"Looping on" : L"Loop playback" ) )
		assets_play_loop = !assets_play_loop;

	x += assets_tool_button * 0.5f + 10.0f;

	base::writer clock;

	sound_time_text ( clock, static_cast < double > ( position ) / rate );
	clock.add ( L" / " );
	sound_time_text ( clock, static_cast < double > ( frames ) / rate );
	c.text ( clock.text ( ), render::font::SMALL, math::vec2 ( x, cy ), ink ( tone::INK_SOFT ) );

	float right = bar.right ( ) - 6.0f - assets_tool_button * 0.5f;

	if ( icon_button ( make_id ( "sound_export" ), math::vec2 ( right, cy ), assets_tool_button, icons::EXPORT, 12.0f, L"Export as WAV to the export folder" ) )
		assets_export_sound ( );

	int32_t channels = base::max ( assets_pcm.channels, 1 );
	math::rect lanes ( view.x + 12.0f, view.y + 12.0f, view.w - 24.0f, view.h - 24.0f );
	float lane_h = ( lanes.h - sound_lane_gap * static_cast < float > ( channels - 1 ) ) / static_cast < float > ( channels );
	uint64_t seek_id = make_id ( "sound_seek" );
	widget& seek = state ( seek_id );

	interact ( seek_id, lanes, seek );

	if ( active_id ( ) == seek_id && mouse_down ) {

		float t = base::clamp ( ( mouse.x - lanes.x ) / base::max ( lanes.w, 1.0f ), 0.0f, 1.0f );

		if ( playing ) {

			assets_sound_stop ( );
			assets_seek_resume = true;
			playing = false;

		}

		assets_play_at = static_cast < int64_t > ( static_cast < double > ( t ) * static_cast < double > ( frames ) );
		position = assets_play_at;

	} else if ( assets_seek_resume ) {

		assets_seek_resume = false;
		assets_sound_play ( assets_play_at );

	}

	int32_t columns = base::max ( static_cast < int32_t > ( lanes.w ), 1 );

	for ( int32_t ch = 0; ch < channels; ch++ ) {

		math::rect lane ( lanes.x, lanes.y + static_cast < float > ( ch ) * ( lane_h + sound_lane_gap ), lanes.w, lane_h );
		float middle = lane.center ( ).y;
		float half = lane.h * 0.5f - 2.0f;

		c.fill ( lane, metric::radius, ink ( tone::PANEL ) );
		c.fill ( math::rect ( lane.x, middle, lane.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

		for ( int32_t col = 0; col < columns; col++ ) {

			int32_t from = static_cast < int32_t > ( static_cast < int64_t > ( col ) * sound_wave_buckets / columns );
			int32_t to = base::max ( static_cast < int32_t > ( static_cast < int64_t > ( col + 1 ) * sound_wave_buckets / columns ), from + 1 );
			int32_t low = 0;
			int32_t high = 0;

			for ( int32_t b = from; b < to && b < sound_wave_buckets; b++ ) {

				size_t at = static_cast < size_t > ( ( ch * sound_wave_buckets + b ) * 2 );

				low = base::min ( low, static_cast < int32_t > ( assets_wave [ at ] ) );
				high = base::max ( high, static_cast < int32_t > ( assets_wave [ at + 1 ] ) );

			}

			float top = middle - static_cast < float > ( high ) / 32768.0f * half;
			float bottom = middle - static_cast < float > ( low ) / 32768.0f * half;
			bool played = frames > 0 && static_cast < int64_t > ( col ) * frames / columns < position;

			c.fill ( math::rect ( lane.x + static_cast < float > ( col ), top, 1.0f, base::max ( bottom - top, 1.0f ) ), 0.0f, played ? ink ( tone::ACCENT ) : ink ( tone::INK_FAINT ) );

		}

		if ( channels > 1 )
			c.text ( ch == 0 ? L"L" : L"R", render::font::SMALL, math::vec2 ( lane.x + 6.0f, lane.y + 10.0f ), ink ( tone::INK_FAINT ) );

	}

	if ( frames > 0 ) {

		float head = lanes.x + static_cast < float > ( static_cast < double > ( position ) / static_cast < double > ( frames ) ) * lanes.w;

		c.fill ( math::rect ( math::floor ( head ), lanes.y, 1.0f, lanes.h ), 0.0f, ink ( tone::INK ) );

	}

}