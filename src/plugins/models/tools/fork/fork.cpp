#include "plugins/models/tools/fork/fork.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::valid_game_path ( const wchar_t* path ) {

	if ( !path || !*path || *path == L'/' || *path == L'\\' )
		return false;

	for ( const wchar_t* at = path; *at; at++ )
		if ( *at == L':' || *at == L'*' || *at == L'?' || *at == L'"' || *at == L'<' || *at == L'>' || *at == L'|' || ( *at == L'.' && at [ 1 ] == L'.' ) )
			return false;

	return base::ends_with_folded ( path, L".vmdl_c" ) || base::ends_with_folded ( path, L".vmdl" );

}

bool models::editor::model_fork ( const wchar_t* game_path, base::writer& note ) {

	if ( !model_open || !valid_game_path ( game_path ) ) {

		note.add ( L"Open a model and give a new game path ending in .vmdl, like models/mine/crate_red.vmdl." );

		return false;

	}

	base::writer path;

	path.add ( game_path );

	if ( !base::ends_with_folded ( game_path, L"_c" ) )
		path.add ( L"_c" );

	base::text before ( model.path.get ( ) );

	model.path = base::text ( path.text ( ) );
	note.add ( L"Forked " ).add ( before.get ( ) ).add ( L" as " ).add ( model.path.get ( ) ).add ( L"; saving now writes the new path and the game file is untouched" );

	return true;

}