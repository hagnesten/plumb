#include "plugins/models/tools/templates/templates.h"
#include "assets/model/model.h"
#include "base/strings/strings.h"

const models::model_template models::model_templates [ model_template_count ] = {
	{ L"prop", L"models/props/", L"crate", L"a static prop with a hull and LODs" },
	{ L"character", L"agents/models/", L"ctm_", L"a skinned agent with hitboxes, ragdoll joints and body groups" },
	{ L"weapon", L"weapons/models/", L"weapon_rif_ak47.vmdl_c", L"a world weapon with attachments" },
	{ L"knife", L"weapons/models/knife/", L"knife_default_ct", L"a knife with its attachments" },
	{ L"chicken", L"models/chicken/", L"chicken.vmdl_c", L"a small skinned animal with embedded animations" },
	{ L"hostage", L"models/hostage/", L".vmdl_c", L"a skinned civilian character" }
};

int32_t models::find_template_entry ( const assets::asset_archive& archive, const model_template& wanted ) {

	for ( int32_t e = 0; e < archive.entries.count ( ); e++ ) {

		const wchar_t* path = archive.entries [ static_cast < size_t > ( e ) ].path.get ( );

		if ( path && base::ends_with_folded ( path, L".vmdl_c" ) && base::contains_folded ( path, wanted.first ) && base::contains_folded ( path, wanted.second ) && !assets::entry_missing ( archive, archive.entries [ static_cast < size_t > ( e ) ] ) )
			return e;

	}

	return -1;

}

bool models::editor::model_new_from_template ( const wchar_t* kind, const wchar_t* game_path, base::writer& note ) {

	services::archive_access* access = archive_service ( );
	const model_template* wanted = nullptr;

	for ( const model_template& item : model_templates )
		if ( kind && base::same_text ( item.kind, kind ) )
			wanted = &item;

	if ( !wanted ) {

		note.add ( L"Templates:" );

		for ( const model_template& item : model_templates )
			note.add ( L" " ).add ( item.kind );

		return false;

	}

	if ( !access || !access->archive ( ) ) {

		note.add ( L"Open the game archive in the VPK Browser first." );

		return false;

	}

	int32_t entry = find_template_entry ( *access->archive ( ), *wanted );

	if ( entry < 0 || !open_model_entry ( entry ) ) {

		note.add ( L"The archive has no model for the " ).add ( wanted->kind ).add ( L" template." );

		return false;

	}

	base::writer forked;

	if ( game_path && *game_path && !model_fork ( game_path, forked ) ) {

		note.add ( forked.text ( ) );

		return false;

	}

	note.add ( L"New " ).add ( wanted->kind ).add ( L" from " ).add ( access->archive ( )->entries [ static_cast < size_t > ( entry ) ].path.get ( ) ).add ( L", " ).add ( wanted->about );

	if ( game_path && *game_path )
		note.add ( L", saving as " ).add ( model.path.get ( ) );

	return true;

}