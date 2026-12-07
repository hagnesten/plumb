#include "plugins/materials/tools/templates/templates.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const materials::material_template materials::material_templates [ material_template_count ] = {
	{ L"chams_xqz", L"Chams through walls", L"Solid colour from the game's glow material, drawn over everything with depth test off", L"materials/dev/glowproperty.vmat_c", icons::COLOR, { { L"g_vColorTint", L"1 0.2 0.6 1" }, { L"F_DISABLE_Z_BUFFERING", L"1" } } },
	{ L"chams_flat", L"Chams visible only", L"Solid colour from the game's glow material that respects depth, so walls hide it", L"materials/dev/glowproperty.vmat_c", icons::COLOR, { { L"g_vColorTint", L"0.2 0.8 1 1" } } },
	{ L"chams_glow", L"Chams glowing", L"Self-lit white surface tinted any colour, brightness from g_flSelfIllumBrightness", L"materials/effects/glows/solid_white_glow.vmat_c", icons::STAR, { { L"g_vColorTint", L"0.3 1 0.4 0" }, { L"g_vSelfIllumTint", L"0.3 1 0.4 0" } } },
	{ L"chams_lit", L"Chams lit", L"Shaded white surface tinted any colour, keeps lighting and shape", L"materials/effects/ui_white_model_translucent.vmat_c", icons::PERSON, { { L"g_vColorTint", L"1 0.7 0.2 0" } } },
	{ L"map_surface", L"Map surface", L"Lit csgo_simple surface with colour, normal and roughness textures", L"materials/ar_baggage/cart/airport_bag_cart_1.vmat_c", icons::LAYERS, { } },
	{ L"weapon_finish", L"Weapon finish", L"csgo_customweapon paint with four colours, pattern, wear and grunge", L"materials/models/weapons/customization/paints/vmats/aa_fade.vmat_c", icons::PENCIL, { } }
};

int32_t materials::find_template ( const wchar_t* key ) {

	for ( int32_t t = 0; key && t < material_template_count; t++ )
		if ( base::same_text ( material_templates [ t ].key, key ) )
			return t;

	return -1;

}

bool materials::editor::material_new ( int32_t index, const wchar_t* name ) {

	services::archive_access* archive = archive_service ( );

	if ( index < 0 || index >= material_template_count || !archive || !archive->archive ( ) ) {

		material_problem = base::text ( L"Open a game archive in the VPK Browser first; templates start from game materials." );

		return false;

	}

	const material_template& made = material_templates [ index ];
	int32_t entry = archive->find ( made.base );

	if ( entry < 0 || !open_material_entry ( entry ) ) {

		material_problem = base::text ( L"The template's base material is not in this archive." );

		return false;

	}

	for ( const template_setting& setting : made.settings ) {

		if ( !setting.name )
			break;

		material_add ( -1, setting.name, setting.value, setting.name );

	}

	base::writer path;

	path.add ( L"materials/custom/" ).add ( name && *name ? name : made.key ).add ( L".vmat" );

	if ( material_table.name_item >= 0 )
		material_set_item ( material_table.name_item, path.text ( ), L"Rename" );

	path.add ( L"_c" );
	material.path = base::text ( path.text ( ) );
	material_steps.clear ( );
	build_preview_sphere ( material.path.get ( ), preview_mesh );
	preview_mesh_revision++;
	material_rebuild ( );

	return true;

}