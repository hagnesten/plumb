#include "plugins/models/tools/effects/effects.h"
#include "plugins/shared/effect_load/effect_load.h"
#include "plugins/shared/disk/disk.h"
#include "base/strings/strings.h"

bool models::editor::model_play_effect ( int32_t row, const wchar_t* path ) {

	services::archive_access* archive = archive_service ( );

	if ( row < 0 || row >= model_outline.count ( ) || model_outline [ static_cast < size_t > ( row ) ].kind != assets::outline_kind::ATTACHMENT || !archive || !path || !*path )
		return false;

	assets::particle_scene loaded;
	base::list < uint8_t > bytes;
	bool ok = false;

	if ( disk::read_bytes_from_disk ( path, bytes ) )
		ok = stage::load_effect ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), path, *archive, loaded );
	else
		ok = stage::load_effect_path ( path, *archive, loaded );

	if ( !ok )
		return false;

	model_effect = static_cast < assets::particle_scene&& > ( loaded );
	model_effect_path = base::text ( path );
	model_effect_row = row;
	model_effect_companion = -1;
	model_effect_stage.kit = this;
	model_effect_stage.source = archive;
	model_effect_stage.forget ( );
	model_effect_stage.slots ( model_effect );
	model_effect_stage.restart ( model_effect, model_effect_player );
	model_effect_player.playing = true;
	model_effect_player.loop = true;
	redraw ( 2 );

	return true;

}

void models::editor::model_stop_effect ( ) {

	model_effect = assets::particle_scene ( );
	model_effect_row = -1;
	model_effect_companion = -1;
	model_effect_path = base::text ( );
	redraw ( 2 );

}

float models::editor::draw_attachment_effect ( float y, float left, float right ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	bool playing = model_effect_row == outline_pick && !model_effect.entries.empty ( );
	math::rect field ( left, y, right - left - 56.0f, effect_field_height );

	c.text ( L"Particle effect on this attachment", render::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, right - left );
	y += row_h + 2.0f;
	field.y = y;

	bool entered = text_field ( make_id ( "model_effect_path" ), model_effect_field, field, L"particles/....vpcf or a .vpcf_c file", icons::STAR, render::font::SMALL );

	if ( icon_button ( make_id ( "model_effect_play" ), math::vec2 ( right - 40.0f, y + effect_field_height * 0.5f ), 22.0f, icons::PLAY, 11.0f, L"Play the effect with control point 0 on this attachment" ) || entered )
		model_play_effect ( outline_pick, model_effect_field.text );

	if ( icon_button ( make_id ( "model_effect_stop" ), math::vec2 ( right - 12.0f, y + effect_field_height * 0.5f ), 22.0f, icons::STOP, 11.0f, L"Stop the effect" ) )
		model_stop_effect ( );

	y += effect_field_height + 4.0f;

	if ( playing ) {

		c.text ( model_effect_path.get ( ), render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::ACCENT ), render::align::LEFT, right - left );
		y += row_h;

	}

	return y + 8.0f;

}