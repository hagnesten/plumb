#include "ui/views/model/model.h"
#include "ui/views/assets/assets.h"
#include "ui/views/wire/wire.h"
#include "ui/style/icons/icons.h"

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