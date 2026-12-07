#include "ui/views/model/model.h"
#include "ui/views/assets/assets.h"
#include "ui/views/wire/wire.h"
#include "ui/style/icons/icons.h"
#include "base/math/math.h"

const wchar_t* const ui::model_view_names [ static_cast < int32_t > ( render::scene_view::COUNT ) ] = { L"Lit", L"Albedo", L"Normals", L"UV", L"Clay", L"Wireframe", L"Overdraw", L"Roughness", L"Metalness" };

void ui::app::draw_model_panel ( math::rect area ) {

	render::canvas& c = canvas;
	float chip_h = metric::field - 4.0f;
	float row_h = metric::list_row;
	float left = area.x + model_panel_gap;
	float right = area.right ( ) - model_panel_gap;
	uint64_t scroll_id = make_id ( "model_panel_scroll" );

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );
	scroll_region ( scroll_id, area );
	assets_panel_scroll.target = base::max ( assets_panel_scroll.target - take_wheel ( scroll_id ) * 40.0f, 0.0f );
	assets_panel_scroll.offset += ( assets_panel_scroll.target - assets_panel_scroll.offset ) * 0.35f;
	c.push_clip ( area );

	float y = area.y + 10.0f - assets_panel_scroll.offset;

	auto heading = [ & ] ( const wchar_t* label ) {

		c.text ( label, render::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );
		y += row_h + 2.0f;

	};

	auto chip_row = [ & ] ( float& x, float w ) {

		if ( x + w > right && x > left ) {

			x = left;
			y += chip_h + 4.0f;

		}

	};

	heading ( L"View" );

	{

		float x = left;

		for ( int32_t m = 0; m < static_cast < int32_t > ( render::scene_view::COUNT ); m++ ) {

			float w = wire_chip_width ( c, model_view_names [ m ] );

			chip_row ( x, w );

			if ( gauge_chip ( make_id ( "model_view_mode", m ), math::rect ( x, y, w, chip_h ), model_view_names [ m ], static_cast < int32_t > ( assets_render_mode ) == m, true ) ) {

				assets_render_mode = static_cast < render::scene_view > ( m );
				pending = base::max ( pending, 2 );

			}

			x += w + 2.0f;

		}

		y += chip_h + 10.0f;

		float cy = y + chip_h * 0.5f;

		x = left + assets_tool_button * 0.5f;

		if ( icon_button ( make_id ( "model_field_narrow" ), math::vec2 ( x, cy ), assets_tool_button, icons::REMOVE, 10.0f, L"Narrower field of view" ) )
			assets_camera.field = base::max ( assets_camera.field - model_field_step, model_field_min );

		x += assets_tool_button * 0.5f + 6.0f;
		x += c.text ( base::writer ( ).add ( L"Field of view " ).number ( static_cast < int64_t > ( assets_camera.field * math::radians_to_degrees + 0.5f ) ).add ( L"\x00B0" ).text ( ), render::font::SMALL, math::vec2 ( x, cy ), ink ( tone::INK ) ) + 6.0f + assets_tool_button * 0.5f;

		if ( icon_button ( make_id ( "model_field_wide" ), math::vec2 ( x, cy ), assets_tool_button, icons::ADD, 10.0f, L"Wider field of view" ) )
			assets_camera.field = base::min ( assets_camera.field + model_field_step, model_field_max );

		y += chip_h + 6.0f;
		cy = y + chip_h * 0.5f;
		x = left + assets_tool_button * 0.5f;

		if ( icon_button ( make_id ( "model_fly_slower" ), math::vec2 ( x, cy ), assets_tool_button, icons::REMOVE, 10.0f, L"Fly slower" ) )
			assets_fly_speed = base::max ( assets_fly_speed / model_fly_rate, 0.05f );

		x += assets_tool_button * 0.5f + 6.0f;
		x += c.text ( base::writer ( ).add ( L"Fly speed " ).fixed ( assets_fly_speed, 2 ).add ( L"\x00D7" ).text ( ), render::font::SMALL, math::vec2 ( x, cy ), ink ( tone::INK ) ) + 6.0f + assets_tool_button * 0.5f;

		if ( icon_button ( make_id ( "model_fly_faster" ), math::vec2 ( x, cy ), assets_tool_button, icons::ADD, 10.0f, L"Fly faster" ) )
			assets_fly_speed = base::min ( assets_fly_speed * model_fly_rate, 50.0f );

		y += chip_h + 8.0f;
		x = left;

		const wchar_t* shadow_label = L"Shadows";
		float shadow_w = wire_chip_width ( c, shadow_label );

		if ( gauge_chip ( make_id ( "model_shadows" ), math::rect ( x, y, shadow_w, chip_h ), shadow_label, assets_shadows, true ) ) {

			assets_shadows = !assets_shadows;
			pending = base::max ( pending, 2 );

		}

		y += chip_h + 14.0f;

		heading ( L"Saved views" );

		x = left;
		cy = y + chip_h * 0.5f;

		if ( icon_button ( make_id ( "model_view_save" ), math::vec2 ( x + assets_tool_button * 0.5f, cy ), assets_tool_button, icons::ADD, 10.0f, L"Save this view" ) && assets_views.count ( ) < model_view_limit )
			assets_views.push ( assets_camera );

		x += assets_tool_button + 2.0f;

		if ( !assets_views.empty ( ) && icon_button ( make_id ( "model_view_drop" ), math::vec2 ( x + assets_tool_button * 0.5f, cy ), assets_tool_button, icons::REMOVE, 10.0f, L"Forget the last saved view" ) )
			assets_views.resize ( assets_views.count ( ) - 1 );

		x += assets_tool_button + 6.0f;

		if ( assets_views.empty ( ) )
			c.text ( L"No saved views yet", render::font::SMALL, math::vec2 ( x, cy ), ink ( tone::INK_FAINT ), render::align::LEFT, right - x );

		for ( int32_t v = 0; v < assets_views.count ( ); v++ ) {

			base::writer label;

			label.add ( L"View " ).number ( v + 1 );

			float w = wire_chip_width ( c, label.text ( ) );

			chip_row ( x, w );

			if ( gauge_chip ( make_id ( "model_view_saved", v ), math::rect ( x, y, w, chip_h ), label.text ( ), false, true ) ) {

				assets_camera = assets_views [ static_cast < size_t > ( v ) ];
				pending = base::max ( pending, 2 );

			}

			x += w + 2.0f;

		}

		y += chip_h + 14.0f;

	}

	if ( assets_model.lod_count > 1 ) {

		heading ( L"Level of detail" );

		float x = left + assets_tool_button * 0.5f;
		float cy = y + chip_h * 0.5f;

		if ( icon_button ( make_id ( "model_lod_down" ), math::vec2 ( x, cy ), assets_tool_button, icons::CHEVRON_LEFT, 10.0f, L"More detail" ) && assets_model_lod > 0 )
			assets_model_lod--;

		x += assets_tool_button * 0.5f + 6.0f;
		x += c.text ( base::writer ( ).add ( L"LOD " ).number ( assets_model_lod ).add ( L" of " ).number ( assets_model.lod_count - 1 ).text ( ), render::font::SMALL, math::vec2 ( x, cy ), ink ( tone::INK ) ) + 6.0f + assets_tool_button * 0.5f;

		if ( icon_button ( make_id ( "model_lod_up" ), math::vec2 ( x, cy ), assets_tool_button, icons::CHEVRON_RIGHT, 10.0f, L"Less detail" ) && assets_model_lod + 1 < assets_model.lod_count )
			assets_model_lod++;

		y += chip_h + 14.0f;

	}

	if ( !assets_body_names.empty ( ) ) {

		heading ( L"Body groups" );

		for ( int32_t b = 0; b < assets_body_names.count ( ); b++ ) {

			bool shared = false;

			for ( int32_t g = 0; g < assets_group_body.count ( ); g++ )
				shared = shared || assets_group_body [ static_cast < size_t > ( g ) ] == b;

			c.text ( assets_body_names [ static_cast < size_t > ( b ) ].get ( ), render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left );
			y += row_h;

			float x = left;

			for ( int32_t g = 0; g < assets_group_body.count ( ) && g < 64; g++ ) {

				int32_t owner = assets_group_body [ static_cast < size_t > ( g ) ];

				if ( owner != b && owner != -1 - b )
					continue;

				const wchar_t* label = assets_group_choice [ static_cast < size_t > ( g ) ].get ( );
				float w = base::min ( wire_chip_width ( c, label ), right - left );
				uint64_t bit = 1ull << g;

				chip_row ( x, w );

				if ( gauge_chip ( make_id ( "model_group", g ), math::rect ( x, y, w, chip_h ), label, ( assets_model_groups & bit ) != 0, true ) ) {

					if ( shared ) {

						for ( int32_t k = 0; k < assets_group_body.count ( ) && k < 64; k++ ) {

							if ( assets_group_body [ static_cast < size_t > ( k ) ] == b )
								assets_model_groups &= ~( 1ull << k );

						}

						assets_model_groups |= bit;

					} else
						assets_model_groups ^= bit;

				}

				x += w + 2.0f;

			}

			y += chip_h + 8.0f;

		}

		y += 6.0f;

	}

	if ( !assets_anims.clips.empty ( ) && assets_model.skinned ) {

		heading ( L"Animation" );

		float x = left;
		const wchar_t* bind_label = L"Bind pose";
		float w = wire_chip_width ( c, bind_label );

		if ( gauge_chip ( make_id ( "model_anim_bind" ), math::rect ( x, y, w, chip_h ), bind_label, assets_anim < 0, true ) )
			assets_anim = -1;

		x += w + 2.0f;

		for ( int32_t i = 0; i < assets_anims.clips.count ( ); i++ ) {

			const wchar_t* label = assets_anims.clips [ static_cast < size_t > ( i ) ].name.get ( );

			w = base::min ( wire_chip_width ( c, label [ 0 ] ? label : L"clip" ), right - left );
			chip_row ( x, w );

			if ( gauge_chip ( make_id ( "model_anim", i ), math::rect ( x, y, w, chip_h ), label [ 0 ] ? label : L"clip", assets_anim == i, true ) && assets_anim != i ) {

				assets_anim = i;
				assets_anim_time = 0.0;
				assets_anim_frame = -2;
				assets_anim_playing = true;

			}

			x += w + 2.0f;

		}

		y += chip_h + 8.0f;

		if ( assets_anim >= 0 && assets_anim < assets_anims.clips.count ( ) ) {

			const assets::anim_clip& clip = assets_anims.clips [ static_cast < size_t > ( assets_anim ) ];
			float cy = y + chip_h * 0.5f;

			if ( icon_button ( make_id ( "model_anim_play" ), math::vec2 ( left + assets_tool_button * 0.5f, cy ), assets_tool_button, assets_anim_playing ? icons::PAUSE : icons::PLAY, 11.0f, assets_anim_playing ? L"Pause" : L"Play" ) )
				assets_anim_playing = !assets_anim_playing;

			math::rect track ( left + assets_tool_button + 8.0f, cy - 3.0f, right - left - assets_tool_button - 8.0f, 6.0f );
			uint64_t track_id = make_id ( "model_anim_track" );
			widget& scrub = state ( track_id );
			float shown = clip.frames > 1 ? static_cast < float > ( base::max ( assets_anim_frame, 0 ) ) / static_cast < float > ( clip.frames - 1 ) : 0.0f;

			interact ( track_id, math::rect ( track.x, track.y - 8.0f, track.w, track.h + 16.0f ), scrub );

			if ( active_id == track_id && mouse_down ) {

				float t = base::clamp ( ( mouse.x - track.x ) / base::max ( track.w, 1.0f ), 0.0f, 1.0f );

				assets_anim_time = static_cast < double > ( t * static_cast < float > ( clip.frames - 1 ) + 0.5f ) / static_cast < double > ( base::max ( clip.fps, 1.0f ) );
				assets_anim_playing = false;

			}

			c.fill ( track, 3.0f, ink ( tone::SUNKEN ) );
			c.fill ( math::rect ( track.x, track.y, track.w * shown, track.h ), 3.0f, ink ( tone::ACCENT ) );
			c.circle ( math::vec2 ( track.x + track.w * shown, track.center ( ).y ), 6.0f, ink ( tone::ACCENT ) );
			y += chip_h + 6.0f;

			c.text ( base::writer ( ).add ( L"Frame " ).number ( base::max ( assets_anim_frame, 0 ) ).add ( L" of " ).number ( clip.frames - 1 ).add ( L", " ).fixed ( clip.fps, 0 ).add ( L" fps" ).text ( ), render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ) );
			y += row_h + 4.0f;

			const float speeds [ 4 ] = { 0.25f, 0.5f, 1.0f, 2.0f };
			const wchar_t* speed_labels [ 4 ] = { L"0.25\x00D7", L"0.5\x00D7", L"1\x00D7", L"2\x00D7" };

			x = left;

			for ( int32_t i = 0; i < 4; i++ ) {

				w = wire_chip_width ( c, speed_labels [ i ] );

				if ( gauge_chip ( make_id ( "model_anim_speed", i ), math::rect ( x, y, w, chip_h ), speed_labels [ i ], assets_anim_speed == speeds [ i ], true ) )
					assets_anim_speed = speeds [ i ];

				x += w + 2.0f;

			}

			y += chip_h + 8.0f;

		}

		y += 6.0f;

	}

	if ( assets_model.material_groups.count ( ) > 1 ) {

		heading ( L"Material groups" );

		float x = left;

		for ( int32_t i = 0; i < assets_model.material_groups.count ( ); i++ ) {

			const wchar_t* label = assets_model.material_groups [ static_cast < size_t > ( i ) ].name.get ( );
			float w = base::min ( wire_chip_width ( c, label ), right - left );

			chip_row ( x, w );

			if ( gauge_chip ( make_id ( "model_material_group", i ), math::rect ( x, y, w, chip_h ), label, assets_material_group == i, true ) )
				assets_material_group = i;

			x += w + 2.0f;

		}

		y += chip_h + 14.0f;

	}

	heading ( L"Overlays" );

	float x = left;
	const wchar_t* bones_label = L"Skeleton";
	float w = wire_chip_width ( c, bones_label );

	if ( gauge_chip ( make_id ( "model_show_bones" ), math::rect ( x, y, w, chip_h ), bones_label, assets_show_bones, !assets_model.bones.empty ( ) ) ) {

		assets_show_bones = !assets_show_bones;
		assets_overlay_revision++;

	}

	y += chip_h + 14.0f;

	base::writer facts;

	facts.number ( assets_model.mesh_names.count ( ) ).add ( assets_model.mesh_names.count ( ) == 1 ? L" mesh, " : L" meshes, " ).number ( assets_model.bones.count ( ) ).add ( assets_model.bones.count ( ) == 1 ? L" bone" : L" bones" );

	if ( assets_model.skinned )
		facts.add ( L", skinned" );

	c.text ( facts.text ( ), render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left );
	y += row_h + 10.0f;
	c.pop_clip ( );

	float content = y + assets_panel_scroll.offset - area.y;

	assets_panel_scroll.target = base::min ( assets_panel_scroll.target, base::max ( content - area.h, 0.0f ) );

}